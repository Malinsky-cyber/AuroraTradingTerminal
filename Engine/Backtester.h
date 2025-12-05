#ifndef BACKTESTER_H
#define BACKTESTER_H

#include <vector>
#include <string>
#include <map>
#include <optional>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <limits>
#include <sstream>
#include <iostream>

#include "../Core/MarketDataPoint.h"
#include "../Core/Trade.h"
#include "../Core/Portfolio.h"
#include "../Utils/Logger.h"

#include "TradingStrategy.h"
#include "SpectralAnalyzer.h"
#include "RiskManager.h"

namespace Trading
{

    // ============================================================================
    //                       BacktestConfig — налаштування
    // ============================================================================

    class BacktestConfig
    {
    private:
        double initialCapital;      // стартовий капітал
        double feeRate;             // комісія як частка від номіналу (0.001 = 0.1%)
        double slippageBps;         // проскальзування в базисних пунктах (10 = 0.10%)
        std::size_t minHistorySize; // мінімальна довжина історії, щоб запустити стратегію

    public:
        BacktestConfig(double initCap = 10000.0,
                       double feeRate = 0.0004,
                       double slippageBps = 10.0,
                       std::size_t minHist = 32)
            : initialCapital(initCap),
              feeRate(feeRate),
              slippageBps(slippageBps),
              minHistorySize(minHist)
        {
        }

        double InitialCapital() const { return initialCapital; }
        double FeeRate() const { return feeRate; }
        double SlippageBps() const { return slippageBps; }
        std::size_t MinHistorySize() const { return minHistorySize; }
    };

    // ============================================================================
    //                        EquityPoint — точка кривої equity
    // ============================================================================

    struct EquityPoint
    {
        std::size_t step = 0;  // індекс кроку (можна вважати "часом")
        double equity = 0.0;   // загальна вартість акаунта (cash + portfolio)
        double drawdown = 0.0; // поточний drawdown від max equity
    };

    // ============================================================================
    //                         BacktestResult — результат
    // ============================================================================

    struct BacktestResult
    {
        std::string symbol;

        double initialCapital = 0.0;
        double finalCapital = 0.0;
        double totalPnL = 0.0;
        double maxDrawdown = 0.0;
        double sharpeApprox = 0.0;
        double winRate = 0.0;
        double avgWin = 0.0;
        double avgLoss = 0.0;

        std::vector<Trade> trades;
        std::vector<EquityPoint> equityCurve;

        std::string ToString() const
        {
            std::ostringstream oss;
            oss << "[BacktestResult] symbol=" << symbol
                << " initial=" << initialCapital
                << " final=" << finalCapital
                << " totalPnL=" << totalPnL
                << " maxDD=" << maxDrawdown
                << " sharpe~=" << sharpeApprox
                << " winRate=" << winRate;
            return oss.str();
        }
    };

    // ============================================================================
    //                               Backtester
    // ============================================================================

    class Backtester
    {
    private:
        BacktestConfig config;
        Logger logger;

    public:
        Backtester(const BacktestConfig &cfg = BacktestConfig())
            : config(cfg), logger()
        {
        }

        const BacktestConfig &GetConfig() const { return config; }

        // ------------------------------------------------------------------------
        //                       ГОЛОВНИЙ МЕТОД BACKTEST
        // ------------------------------------------------------------------------

        BacktestResult Run(const std::string &symbol,
                           const std::vector<MarketDataPoint> &marketData,
                           TradingStrategy &strategy,
                           SpectralAnalyzer &spectralAnalyzer,
                           RiskManager &riskManager)
        {
            BacktestResult result;
            result.symbol = symbol;
            result.initialCapital = config.InitialCapital();

            Portfolio portfolio;
            double cash = config.InitialCapital();

            std::vector<MarketDataPoint> history;
            history.reserve(marketData.size());

            if (marketData.empty())
            {
                logger.Warn("Backtester: empty market data for symbol " + symbol);
                result.finalCapital = cash;
                result.totalPnL = 0.0;
                return result;
            }

            double prevEquity = cash;
            double peakEquity = cash;

            int wins = 0;
            int losses = 0;
            double sumWin = 0.0;
            double sumLoss = 0.0;

            // основний цикл по даних
            std::size_t step = 0;
            for (const auto &md : marketData)
            {
                if (md.GetSymbol() != symbol)
                {
                    // якщо в масиві є дані по кількох символах — пропускаємо інші
                    history.push_back(md);
                    continue;
                }

                history.push_back(md);
                ++step;

                // поки історії мало — стратегію не запускаємо
                if (history.size() < config.MinHistorySize())
                    continue;

                double lastPrice = md.GetPrice();
                if (lastPrice <= 0.0)
                    continue;

                // поточний snapshot ринку (по факту — історія символа) вже в history
                StrategySignal sig = strategy.GenerateSignal(
                    symbol,
                    history,
                    spectralAnalyzer,
                    riskManager,
                    portfolio);

                // Equity до можливого трейда
                double equityBefore = cash + portfolio.MarketValue(history);

                // обробка сигналу
                if (sig.action != StrategyAction::Hold && sig.qty != 0.0)
                {
                    double qty = sig.qty;
                    double sideSign = (sig.action == StrategyAction::Buy) ? 1.0 : -1.0;
                    qty = std::fabs(qty) * sideSign;

                    double usedPrice = ApplySlippage(lastPrice);
                    double notional = usedPrice * qty;
                    double fee = std::fabs(notional) * config.FeeRate();

                    // просте правило: якщо Buy — потрібен кеш, якщо Sell — можна шортити
                    bool canExecute = true;
                    if (qty > 0.0 && cash < (notional + fee))
                    {
                        canExecute = false;
                    }

                    if (canExecute)
                    {
                        Trade t(
                            static_cast<int>(result.trades.size() + 1),
                            0,
                            symbol,
                            qty,
                            usedPrice,
                            fee,
                            "BACKTEST");

                        portfolio.ApplyTrade(t);
                        if (qty > 0.0)
                        {
                            cash -= usedPrice * qty + fee;
                        }
                        else
                        {
                            // sell/short — отримуємо кеш
                            cash += usedPrice * std::fabs(qty) - fee;
                        }

                        result.trades.push_back(t);
                    }
                }

                // Equity після кроку
                double equityAfter = cash + portfolio.MarketValue(history);

                // записуємо точку на кривій equity
                EquityPoint ep;
                ep.step = step;
                ep.equity = equityAfter;

                if (equityAfter > peakEquity)
                {
                    peakEquity = equityAfter;
                }
                ep.drawdown = (peakEquity > 0.0)
                                  ? (peakEquity - equityAfter) / peakEquity
                                  : 0.0;

                result.equityCurve.push_back(ep);

                // статистика win/loss по зміні equity (наближено)
                double delta = equityAfter - prevEquity;
                if (std::fabs(delta) > 1e-8)
                {
                    if (delta > 0)
                    {
                        wins++;
                        sumWin += delta;
                    }
                    else
                    {
                        losses++;
                        sumLoss += -delta;
                    }
                }

                prevEquity = equityAfter;
            }

            // фінальні метрики
            double finalMarketValue = portfolio.MarketValue(history);
            result.finalCapital = cash + finalMarketValue;
            result.totalPnL = result.finalCapital - result.initialCapital;
            result.maxDrawdown = ComputeMaxDrawdown(result.equityCurve);
            result.sharpeApprox = ComputeSharpeApprox(result.equityCurve);

            int totalTrades = wins + losses;
            if (totalTrades > 0)
            {
                result.winRate = static_cast<double>(wins) /
                                 static_cast<double>(totalTrades);
            }
            else
            {
                result.winRate = 0.0;
            }

            if (wins > 0)
                result.avgWin = sumWin / static_cast<double>(wins);
            if (losses > 0)
                result.avgLoss = sumLoss / static_cast<double>(losses);

            logger.Info(result.ToString());
            return result;
        }

    private:
        // ------------------------------------------------------------------------
        //                    HELPFUL METRICS AND FUNCTIONS
        // ------------------------------------------------------------------------

        double ApplySlippage(double price) const
        {
            double bps = config.SlippageBps();
            double factor = 1.0 + bps / 10000.0; // 10 bps = 0.1%
            return price * factor;
        }

        static double ComputeMaxDrawdown(const std::vector<EquityPoint> &curve)
        {
            if (curve.empty())
                return 0.0;

            double peak = curve.front().equity;
            double maxDD = 0.0;

            for (const auto &p : curve)
            {
                if (p.equity > peak)
                {
                    peak = p.equity;
                }
                if (peak > 0.0)
                {
                    double dd = (peak - p.equity) / peak;
                    if (dd > maxDD)
                        maxDD = dd;
                }
            }
            return maxDD;
        }

        static double ComputeSharpeApprox(const std::vector<EquityPoint> &curve)
        {
            if (curve.size() < 2)
                return 0.0;

            std::vector<double> rets;
            rets.reserve(curve.size() - 1);

            for (std::size_t i = 1; i < curve.size(); ++i)
            {
                double prev = curve[i - 1].equity;
                double curr = curve[i].equity;
                if (prev > 0.0)
                {
                    double r = (curr - prev) / prev;
                    rets.push_back(r);
                }
            }

            if (rets.size() < 2)
                return 0.0;

            double mean = std::accumulate(rets.begin(), rets.end(), 0.0) / static_cast<double>(rets.size());

            double var = 0.0;
            for (double r : rets)
            {
                double d = r - mean;
                var += d * d;
            }
            var /= static_cast<double>(rets.size() - 1);

            if (var <= 0.0)
                return 0.0;

            double stdev = std::sqrt(var);

            // annualized Sharpe ~ mean / stdev * sqrt(N),
            // де N ~ 252, but steps are abstract → take sqrt(252)
            double sharpe = (mean / stdev) * std::sqrt(252.0);
            return sharpe;
        }
    };

} // namespace Trading

#endif // BACKTESTER_H
