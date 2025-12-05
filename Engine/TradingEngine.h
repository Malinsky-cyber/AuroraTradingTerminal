#ifndef TRADING_ENGINE_H
#define TRADING_ENGINE_H

#include <string>
#include <vector>
#include <map>
#include <mutex>
#include <atomic>
#include <thread>
#include <functional>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <cmath>

#include "../Core/Order.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"
#include "../Core/Portfolio.h"
#include "../Utils/Logger.h"
#include "OrderBook.h"
#include "Exchange.h"
#include "DataFeed.h"

namespace Trading
{

    // ============================================================================
    //                     TradingEngineConfig
    // ============================================================================

    class TradingEngineConfig
    {
    private:
        double maxOrderNotional;
        double maxSymbolPosition;
        bool enableAutoTrading;

    public:
        TradingEngineConfig(double maxOrd = 10000.0,
                            double maxPos = 2.0,
                            bool autoTrading = false)
            : maxOrderNotional(maxOrd),
              maxSymbolPosition(maxPos),
              enableAutoTrading(autoTrading)
        {
        }

        double GetMaxOrderNotional() const { return maxOrderNotional; }
        double GetMaxSymbolPosition() const { return maxSymbolPosition; }
        bool AutoTradingEnabled() const { return enableAutoTrading; }
    };

    // ============================================================================
    //                           TradingEngine
    // ============================================================================

    class TradingEngine
    {
    private:
        Exchange exchange;
        DataFeed dataFeed;
        Portfolio portfolio;
        Logger logger;
        TradingEngineConfig config;

        std::map<std::string, MarketDataPoint> lastMarket;
        std::mutex marketMutex;

        std::atomic<bool> running;
        std::optional<std::thread> engineThread;

    public:
        TradingEngine(const Exchange &ex,
                      const DataFeedConfig &feedCfg,
                      const TradingEngineConfig &cfg = TradingEngineConfig())
            : exchange(ex),
              dataFeed(feedCfg),
              portfolio(),
              logger(),
              config(cfg),
              running(false)
        {

            dataFeed.SetTickCallback(
                [this](const MarketTick &tick)
                {
                    OnTick(tick);
                });
        }

        ~TradingEngine()
        {
            Stop();
        }

        // ------------------------------------------------------------------------
        //                         Maintaining of a live cicle
        // ------------------------------------------------------------------------

        void Start()
        {
            if (running.load())
                return;

            running.store(true);
            logger.Info("TradingEngine starting...");

            exchange.Connect();
            dataFeed.Start();

            engineThread = std::thread([this]()
                                       { MainLoop(); });
        }

        void Stop()
        {
            if (!running.load())
                return;

            running.store(false);
            dataFeed.Stop();
            exchange.Disconnect();

            if (engineThread && engineThread->joinable())
                engineThread->join();

            logger.Info("TradingEngine stopped.");
        }

        bool IsRunning() const
        {
            return running.load();
        }

        // ------------------------------------------------------------------------
        //                               SYMBOLS
        // ------------------------------------------------------------------------

        void AddSymbol(const std::string &symbol, double initialPrice = 100.0)
        {
            dataFeed.Subscribe(symbol, initialPrice);
            {
                std::lock_guard<std::mutex> lock(marketMutex);
                lastMarket[symbol] = MarketDataPoint(
                    symbol, initialPrice, 0.0,
                    initialPrice - 0.5,
                    initialPrice + 0.5,
                    "INIT");
            }
            logger.Info("Symbol subscribed: " + symbol);
        }

        // ⚠ РАНІШЕ БУЛО const, ТЕПЕР БЕЗ const
        bool HasSymbol(const std::string &symbol)
        {
            std::lock_guard<std::mutex> lock(marketMutex);
            return lastMarket.find(symbol) != lastMarket.end();
        }

        void OnTick(const MarketTick &tick)
        {
            {
                std::lock_guard<std::mutex> lock(marketMutex);
                lastMarket[tick.symbol] = MarketDataPoint(
                    tick.symbol,
                    tick.lastPrice,
                    tick.volume,
                    tick.bid,
                    tick.ask,
                    tick.timestamp);
            }

            logger.Debug("Tick: " + tick.symbol + " px=" +
                         ToStringFixed(tick.lastPrice, 2));

            if (config.AutoTradingEnabled())
            {
                AutoTradingLogic(tick);
            }
        }

        // ------------------------------------------------------------------------
        //                         Main cicle of engine
        // ------------------------------------------------------------------------

        void MainLoop()
        {
            logger.Info("TradingEngine main loop started.");

            while (running.load())
            {

                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }

            logger.Info("TradingEngine main loop finished.");
        }

        // ------------------------------------------------------------------------
        //                               ORDER API
        // ------------------------------------------------------------------------

        std::vector<Trade> PlaceOrder(int id,
                                      const std::string &symbol,
                                      double qty,
                                      double price,
                                      OrderSide side)
        {
            if (!HasSymbol(symbol))
            {
                logger.Error("PlaceOrder failed: unknown symbol " + symbol);
                return {};
            }

            if (!CheckRisk(symbol, qty, price))
            {
                logger.Error("PlaceOrder failed: risk check failed.");
                return {};
            }

            Order o(id, symbol, qty, price, side);
            o.MarkAccepted();

            logger.Info("Placing order: #" + std::to_string(id) +
                        " " + std::string(Order::SideToString(side)) +
                        " " + symbol +
                        " qty=" + ToStringFixed(qty, 4) +
                        " px=" + ToStringFixed(price, 2));

            std::vector<Trade> trades = exchange.SubmitOrder(o);

            for (auto &t : trades)
            {
                portfolio.ApplyTrade(t);
                logger.Debug("Trade applied to portfolio: " + t.GetSymbol() +
                             " qty=" + ToStringFixed(t.GetQuantity(), 4) +
                             " px=" + ToStringFixed(t.GetPrice(), 2));
            }

            return trades;
        }

        // ------------------------------------------------------------------------
        //                            BAG / PNL
        // ------------------------------------------------------------------------

        double GetPortfolioMarketValue()
        {
            std::vector<MarketDataPoint> snapshot = GetMarketSnapshotVector();
            return portfolio.MarketValue(snapshot);
        }

        double GetPortfolioNetPnL()
        {
            std::vector<MarketDataPoint> snapshot = GetMarketSnapshotVector();
            return portfolio.NetPnL(snapshot);
        }

        void PrintPortfolio() const
        {
            portfolio.Print();
        }

        std::optional<MarketDataPoint> GetLastMarket(const std::string &symbol)
        {
            std::lock_guard<std::mutex> lock(marketMutex);
            auto it = lastMarket.find(symbol);
            if (it == lastMarket.end())
                return std::nullopt;
            return it->second;
        }

        std::vector<MarketDataPoint> GetMarketSnapshotVector()
        {
            std::vector<MarketDataPoint> out;
            std::lock_guard<std::mutex> lock(marketMutex);
            for (const auto &kv : lastMarket)
            {
                out.push_back(kv.second);
            }
            return out;
        }

        // ------------------------------------------------------------------------
        //                                 risk
        // ------------------------------------------------------------------------

        bool CheckRisk(const std::string &symbol,
                       double qty,
                       double price) const
        {
            double notional = std::fabs(qty * price);
            if (notional > config.GetMaxOrderNotional())
            {
                return false;
            }

            double currentPos = 0.0;
            auto allPos = portfolio.GetAll();
            auto it = allPos.find(symbol);
            if (it != allPos.end())
            {
                currentPos = it->second.GetQuantity();
            }
            double newPos = currentPos + qty;
            if (std::fabs(newPos) > config.GetMaxSymbolPosition())
            {
                return false;
            }
            return true;
        }

    private:
        // ------------------------------------------------------------------------
        //                         helpful methods
        // ------------------------------------------------------------------------

        static std::string ToStringFixed(double value, int digits)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(digits) << value;
            return oss.str();
        }

        void AutoTradingLogic(const MarketTick &tick)
        {
            auto mdOpt = GetLastMarket(tick.symbol);
            if (!mdOpt.has_value())
                return;

            const MarketDataPoint &md = mdOpt.value();
            double lastPx = md.GetPrice();
            double currPx = tick.lastPrice;

            if (lastPx <= 0.0)
                return;

            double change = (currPx - lastPx) / lastPx * 100.0;

            if (change > 1.0)
            {
                PlaceOrder(static_cast<int>(std::rand()),
                           tick.symbol,
                           -0.01, // sell
                           currPx,
                           OrderSide::Sell);
            }
            else if (change < -1.0)
            {
                PlaceOrder(static_cast<int>(std::rand()),
                           tick.symbol,
                           0.01, // buy
                           currPx,
                           OrderSide::Buy);
            }
        }
    };

} // namespace Trading

#endif // TRADING_ENGINE_H
