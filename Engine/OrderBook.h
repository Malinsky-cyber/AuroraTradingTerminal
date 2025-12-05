#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <cmath>

#include "../Core/Order.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"

namespace Trading
{

    // ============================================================================
    //                             OrderBookEntry
    // ============================================================================

    class OrderBookEntry
    {
    public:
        double price;
        double quantity;

        OrderBookEntry() : price(0.0), quantity(0.0) {}
        OrderBookEntry(double p, double q) : price(p), quantity(q) {}
    };

    // ============================================================================
    //                             OrderBookSide
    // ============================================================================

    class OrderBookSide
    {
    private:
        bool isBid;
        std::vector<OrderBookEntry> levels;

    public:
        explicit OrderBookSide(bool bidSide) : isBid(bidSide) {}

        const std::vector<OrderBookEntry> &GetLevels() const
        {
            return levels;
        }

        void Add(double price, double qty)
        {
            for (auto &lvl : levels)
            {
                if (std::fabs(lvl.price - price) < 1e-9)
                {
                    lvl.quantity += qty;
                    if (lvl.quantity <= 0.0)
                        RemovePrice(price);
                    Sort();
                    return;
                }
            }

            if (qty > 0)
            {
                levels.emplace_back(price, qty);
                Sort();
            }
        }

        void Reduce(double price, double qty)
        {
            for (auto &lvl : levels)
            {
                if (std::fabs(lvl.price - price) < 1e-9)
                {
                    lvl.quantity -= qty;
                    if (lvl.quantity <= 0.0)
                        RemovePrice(price);
                    return;
                }
            }
        }

        void RemovePrice(double price)
        {
            levels.erase(
                std::remove_if(levels.begin(), levels.end(),
                               [&](const OrderBookEntry &e)
                               {
                                   return std::fabs(e.price - price) < 1e-9;
                               }),
                levels.end());
        }

        void Sort()
        {
            if (isBid)
            {
                std::sort(levels.begin(), levels.end(),
                          [](const OrderBookEntry &a, const OrderBookEntry &b)
                          {
                              return a.price > b.price;
                          });
            }
            else
            {
                std::sort(levels.begin(), levels.end(),
                          [](const OrderBookEntry &a, const OrderBookEntry &b)
                          {
                              return a.price < b.price;
                          });
            }
        }

        double BestPrice() const
        {
            return levels.empty() ? 0.0 : levels.front().price;
        }

        double BestQuantity() const
        {
            return levels.empty() ? 0.0 : levels.front().quantity;
        }

        void Print() const
        {
            for (const auto &lvl : levels)
            {
                std::cout << lvl.price << " : " << lvl.quantity << "\n";
            }
        }
    };

    // ============================================================================
    //                               OrderBook
    // ============================================================================

    class OrderBook
    {
    private:
        OrderBookSide bids;
        OrderBookSide asks;

        // ГОЛОВНЕ: ВИКОРИСТОВУЄМО Trade БЕЗ Trading::, бо ми У НЕМУ ж
        std::vector<Trade> trades;

    public:
        OrderBook() : bids(true), asks(false) {}

        // -------------------------- Snapshot ------------------------------------

        MarketDataPoint BuildSnapshot(const std::string &symbol,
                                      const std::string &ts) const
        {
            double bestBid = bids.BestPrice();
            double bestAsk = asks.BestPrice();
            double mid = 0.0;

            if (bestBid > 0.0 && bestAsk > 0.0)
                mid = (bestBid + bestAsk) / 2.0;

            return MarketDataPoint(symbol, mid, 0.0, bestBid, bestAsk, ts);
        }

        // ----------------------------- Add Order --------------------------------

        void AddOrder(const Order &o)
        {
            if (o.GetSide() == OrderSide::Buy)
            {
                bids.Add(o.GetPrice(), std::fabs(o.GetQuantity()));
                Match();
            }
            else
            {
                asks.Add(o.GetPrice(), std::fabs(o.GetQuantity()));
                Match();
            }
        }

        // ------------------------------- Matching --------------------------------

        void Match()
        {
            while (true)
            {
                double bestBid = bids.BestPrice();
                double bestAsk = asks.BestPrice();

                if (bestBid <= 0.0 || bestAsk <= 0.0)
                    break;
                if (bestBid < bestAsk)
                    break;

                double qty = std::min(bids.BestQuantity(), asks.BestQuantity());
                double px = (bestBid + bestAsk) / 2.0;

                trades.emplace_back(
                    static_cast<int>(trades.size() + 1),
                    0,
                    "UNKNOWN",
                    qty,
                    px,
                    px * qty * 0.001,
                    "MATCH");

                bids.Reduce(bestBid, qty);
                asks.Reduce(bestAsk, qty);
            }
        }

        // ----------------------------- Access ------------------------------------

        const std::vector<Trade> &GetTrades() const
        {
            return trades;
        }

        const OrderBookSide &GetBids() const { return bids; }
        const OrderBookSide &GetAsks() const { return asks; }

        // ----------------------------- Analysis -----------------------------------

        double Spread() const
        {
            double bid = bids.BestPrice();
            double ask = asks.BestPrice();
            if (bid <= 0.0 || ask <= 0.0)
                return 0.0;
            return ask - bid;
        }

        double MidPrice() const
        {
            double bid = bids.BestPrice();
            double ask = asks.BestPrice();
            if (bid <= 0.0 || ask <= 0.0)
                return 0.0;
            return (bid + ask) / 2.0;
        }

        double MarketDepthBid() const
        {
            double s = 0.0;
            for (const auto &lvl : bids.GetLevels())
                s += lvl.quantity;
            return s;
        }

        double MarketDepthAsk() const
        {
            double s = 0.0;
            for (const auto &lvl : asks.GetLevels())
                s += lvl.quantity;
            return s;
        }

        // ------------------------------ Print ------------------------------------

        void Print() const
        {
            std::cout << "===== ORDER BOOK =====\n";
            std::cout << "BIDS:\n";
            bids.Print();
            std::cout << "ASKS:\n";
            asks.Print();
            std::cout << "======================\n";
        }
    };

} // namespace Trading

#endif // ORDERBOOK_H
