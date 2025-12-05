#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <thread>

#include "Core/MarketDataPoint.h"
#include "Core/Portfolio.h"
#include "Core/Trade.h"
#include "Core/Order.h"

#include "Engine/DataFeed.h"
#include "Engine/Exchange.h"
#include "Engine/OrderBook.h"
#include "Engine/TradingEngine.h"
#include "Engine/TradingStrategy.h"
#include "Engine/SpectralAnalyzer.h"
#include "Engine/RiskManager.h"
#include "Engine/Backtester.h"
#include "Engine/ReportGenerator.h"
#include "Engine/ExecutionSimulator.h"

#include "Utils/Logger.h"
#include "Utils/Utilities.h"

using namespace Trading;

// ============================================================================
//                     ДОПОМІЖНА ФУНКЦІЯ: створення тестових даних
// ============================================================================

std::vector<MarketDataPoint> GenerateTestData(const std::string &symbol, int n)
{
    std::vector<MarketDataPoint> data;
    data.reserve(n);

    double price = 100.0;
    double bid = price - 0.5;
    double ask = price + 0.5;

    for (int i = 0; i < n; ++i)
    {
        double noise = (std::rand() % 100 - 50) * 0.01;
        price += noise;

        bid = price - 0.3;
        ask = price + 0.3;

        data.emplace_back(symbol, price, bid, ask,
                          1.0 + (std::rand() % 100) * 0.01,
                          Utilities::Now());
    }

    return data;
}

// ============================================================================
//                         LIVE-MODE SIMULATION LOOP
// ============================================================================

void RunLiveSimulation(const std::string &symbol)
{
    Logger log; // FIX: Logger без параметрів
    log.Info("Starting LIVE trading simulation…");

    DataFeed feed;
    feed.Subscribe(symbol, 100.0); // FIX: feed must have symbol

    SpectralAnalyzer sa;
    RiskManager rm;
    TradingStrategy strategy;
    ExecutionSimulator execSim;
    Portfolio pf;

    for (int i = 0; i < 250; ++i)
    {
        MarketDataPoint md(
            symbol,
            100.0 + std::sin(i * 0.05) * 3.0 + (std::rand() % 50) * 0.01,
            0.0,
            0.0,
            1.0,
            Utilities::Now());

        // FIX: simulate feed tick so GetHistory works
        feed.SetTickCallback([](const MarketTick &) {});
        feed.Subscribe(symbol, md.GetPrice());

        // get history
        std::vector<MarketDataPoint> hist = GenerateTestData(symbol, 200);

        if (hist.size() > 30)
        {
            StrategySignal sig = strategy.GenerateSignal(
                symbol,
                hist,
                sa,
                rm,
                pf);

            if (sig.action != StrategyAction::Hold && sig.qty != 0.0)
            {
                double mid = md.GetPrice();

                Order o(
                    i + 1,
                    symbol,
                    sig.qty,
                    mid,
                    sig.action == StrategyAction::Buy ? OrderSide::Buy : OrderSide::Sell);

                Trade t = execSim.ExecuteAndApply(o, md, pf);

                if (t.GetQuantity() != 0.0)
                {
                    log.Info(
                        "LIVE TRADE: #" + std::to_string(t.GetId()) +
                        " " + t.GetSymbol() +
                        " qty=" + std::to_string(t.GetQuantity()) +
                        " px=" + std::to_string(t.GetPrice()));
                }
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(25));
    }

    log.Info("LIVE simulation completed.");
}

// ============================================================================
//                                 MAIN
// ============================================================================

int main()
{
    Logger logger;
    logger.Info("=== Trading System Startup ===");

    std::string symbol = "BTCUSDT";

    logger.Info("Generating market data…");
    std::vector<MarketDataPoint> market = GenerateTestData(symbol, 2000);

    TradingStrategy strategy;
    SpectralAnalyzer spectral;
    RiskManager riskManager;
    Backtester backtester;
    ReportGenerator reports;

    logger.Info("Running backtest…");

    BacktestResult result = backtester.Run(
        symbol,
        market,
        strategy,
        spectral,
        riskManager);

    logger.Info("Backtest completed.");

    ReportDocument report = reports.BuildBacktestReport(result);
    report.Print();

    logger.Info("Starting LIVE mode…");
    RunLiveSimulation(symbol);

    logger.Info("Program finished.");
    return 0;
}