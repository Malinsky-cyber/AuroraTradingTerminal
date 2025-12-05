#ifndef REPORT_GENERATOR_H
#define REPORT_GENERATOR_H

#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <iostream>
#include <algorithm>
#include <numeric>
#include <cmath>

#include "../Core/Portfolio.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"
#include "../Utils/Logger.h"

#include "RiskManager.h"
#include "Backtester.h"
#include "SpectralAnalyzer.h"

namespace Trading
{

    // ============================================================================
    //                         ReportSection
    // ============================================================================

    struct ReportSection
    {
        std::string title;
        std::string body;

        ReportSection(const std::string &t = "", const std::string &b = "")
            : title(t), body(b) {}
    };

    // ============================================================================
    //                        ReportDocument
    // ============================================================================

    struct ReportDocument
    {
        std::string name;
        std::vector<ReportSection> sections;

        std::string ToString() const
        {
            std::ostringstream oss;
            oss << "==== REPORT: " << name << " ====\n\n";
            for (const auto &s : sections)
            {
                oss << "## " << s.title << "\n";
                oss << s.body << "\n\n";
            }
            return oss.str();
        }

        void Print(std::ostream &os = std::cout) const
        {
            os << ToString();
        }
    };

    // ============================================================================
    //                            ReportGenerator
    // ============================================================================

    class ReportGenerator
    {
    private:
        Logger logger;

    public:
        ReportGenerator() : logger() {}

        // ------------------------------------------------------------------------
        //           REPORT
        // ------------------------------------------------------------------------

        ReportDocument BuildPortfolioReport(const std::string &name,
                                            const Portfolio &pf,
                                            const std::vector<MarketDataPoint> &md,
                                            const RiskManager &rm) const
        {
            ReportDocument doc;
            doc.name = name;

            RiskSnapshot snap = rm.BuildSnapshot(pf, md);
            doc.sections.push_back(BuildPortfolioOverviewSection(pf, md, snap));

            doc.sections.push_back(BuildPositionsBreakdownSection(pf, md));

            doc.sections.push_back(BuildRiskMetricsSection(snap));

            return doc;
        }

        // ------------------------------------------------------------------------
        //               REPORT OF RESULTS
        // ------------------------------------------------------------------------

        ReportDocument BuildBacktestReport(const BacktestResult &res) const
        {
            ReportDocument doc;
            doc.name = "Backtest: " + res.symbol;

            // 1) Conclusion
            doc.sections.push_back(BuildBacktestSummarySection(res));

            // 2) ARC equity
            doc.sections.push_back(BuildEquityCurveSection(res));

            // 3) Statistic of a trades
            doc.sections.push_back(BuildTradesStatsSection(res));

            return doc;
        }

        // ------------------------------------------------------------------------
        //                REPORT OF A SpectralAnalyze
        // ------------------------------------------------------------------------

        ReportDocument BuildSpectralReport(const SpectrumSummary &s) const
        {
            ReportDocument doc;
            doc.name = "Spectral analysis: " + s.symbol;

            doc.sections.push_back(BuildSpectrumOverviewSection(s));
            doc.sections.push_back(BuildSpectrumFeaturesSection(s));

            return doc;
        }

    private:
        // ========================================================================
        //                   Section
        // ========================================================================

        ReportSection BuildPortfolioOverviewSection(const Portfolio &pf,
                                                    const std::vector<MarketDataPoint> &md,
                                                    const RiskSnapshot &snap) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);

            double mv = pf.MarketValue(md);
            oss << "Total market value: " << mv << "\n";
            oss << "Realized PnL:      " << snap.realizedPnL << "\n";
            oss << "Unrealized PnL:    " << snap.unrealizedPnL << "\n";
            oss << "Net PnL:           " << snap.netPnL << "\n\n";

            oss << "Total exposure: " << snap.totalExposure << "\n";
            oss << "Long exposure:  " << snap.longExposure << "\n";
            oss << "Short exposure: " << snap.shortExposure << "\n";
            oss << "Net exposure:   " << snap.netExposure << "\n\n";

            oss << "Max symbol exposure: " << snap.maxSymbolExposure
                << " (" << snap.maxSymbol << ")\n";
            oss << "Leverage: " << snap.leverage << "\n";

            return ReportSection("Portfolio overview", oss.str());
        }

        ReportSection BuildPositionsBreakdownSection(const Portfolio &pf,
                                                     const std::vector<MarketDataPoint> &md) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(4);

            auto all = pf.GetAll();
            if (all.empty())
            {
                oss << "No open positions.\n";
                return ReportSection("Positions breakdown", oss.str());
            }

            oss << "Symbol | Qty | AvgPx | LastPx | Value\n";
            oss << "---------------------------------------------\n";

            for (const auto &kv : all)
            {
                const std::string &sym = kv.first;
                const Position &pos = kv.second;
                double last = FindPrice(sym, md);
                double value = pos.GetQuantity() * last;

                oss << sym << " | "
                    << pos.GetQuantity() << " | "
                    << pos.GetAvgPrice() << " | "
                    << last << " | "
                    << value << "\n";
            }

            return ReportSection("Positions breakdown", oss.str());
        }

        ReportSection BuildRiskMetricsSection(const RiskSnapshot &snap) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(4);

            oss << "Total exposure:    " << snap.totalExposure << "\n";
            oss << "Net exposure:      " << snap.netExposure << "\n";
            oss << "Long exposure:     " << snap.longExposure << "\n";
            oss << "Short exposure:    " << snap.shortExposure << "\n\n";

            oss << "Realized PnL:      " << snap.realizedPnL << "\n";
            oss << "Unrealized PnL:    " << snap.unrealizedPnL << "\n";
            oss << "Net PnL:           " << snap.netPnL << "\n\n";

            oss << "Max symbol:        " << snap.maxSymbol << "\n";
            oss << "Max exposure:      " << snap.maxSymbolExposure << "\n";
            oss << "Leverage:          " << snap.leverage << "\n";

            return ReportSection("Risk metrics", oss.str());
        }

        // ========================================================================
        //                   SECTIONS FOR BACKTEST REPORT
        // ========================================================================

        ReportSection BuildBacktestSummarySection(const BacktestResult &res) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);

            oss << "Symbol:          " << res.symbol << "\n";
            oss << "Initial capital: " << res.initialCapital << "\n";
            oss << "Final capital:   " << res.finalCapital << "\n";
            oss << "Total PnL:       " << res.totalPnL << "\n\n";

            oss << "Max drawdown:    " << res.maxDrawdown * 100.0 << " %\n";
            oss << "Sharpe (approx): " << res.sharpeApprox << "\n";
            oss << "Trades:          " << res.trades.size() << "\n";
            oss << "Win rate:        " << res.winRate * 100.0 << " %\n";
            oss << "Avg win:         " << res.avgWin << "\n";
            oss << "Avg loss:        " << res.avgLoss << "\n";

            return ReportSection("Backtest summary", oss.str());
        }

        ReportSection BuildEquityCurveSection(const BacktestResult &res) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2);

            if (res.equityCurve.empty())
            {
                oss << "No equity data.\n";
                return ReportSection("Equity curve", oss.str());
            }

            oss << "Step | Equity | Drawdown(%)\n";
            oss << "----------------------------\n";

            for (const auto &p : res.equityCurve)
            {
                oss << p.step << " | "
                    << p.equity << " | "
                    << (p.drawdown * 100.0) << "\n";
            }

            return ReportSection("Equity curve", oss.str());
        }

        ReportSection BuildTradesStatsSection(const BacktestResult &res) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(6);

            if (res.trades.empty())
            {
                oss << "No trades.\n";
                return ReportSection("Trades statistics", oss.str());
            }

            double totalVolume = 0.0;
            double totalFees = 0.0;

            for (const auto &t : res.trades)
            {
                totalVolume += std::fabs(t.GetQuantity()) * t.GetPrice();
                totalFees += t.GetFee();
            }

            oss << "Number of trades: " << res.trades.size() << "\n";
            oss << "Total volume:     " << totalVolume << "\n";
            oss << "Total fees:       " << totalFees << "\n\n";

            oss << "List of trades (first 20):\n";
            oss << "id | sym | qty | px | fee\n";
            oss << "------------------------------\n";

            std::size_t limit = std::min<std::size_t>(20, res.trades.size());
            for (std::size_t i = 0; i < limit; ++i)
            {
                const Trade &t = res.trades[i];
                oss << t.GetId() << " | "
                    << t.GetSymbol() << " | "
                    << t.GetQuantity() << " | "
                    << t.GetPrice() << " | "
                    << t.GetFee() << "\n";
            }

            return ReportSection("Trades statistics", oss.str());
        }

        // ========================================================================
        //                 SECTIONS FOR SPECTRAL (SPECTRUM) REPORT
        // ========================================================================

        ReportSection BuildSpectrumOverviewSection(const SpectrumSummary &s) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(4);

            oss << "Symbol:           " << s.symbol << "\n";
            oss << "Window size:      " << s.windowSize << "\n";
            oss << "Dominant freq:    " << s.dominantFrequency << "\n";
            oss << "Secondary freq:   " << s.secondaryFrequency << "\n\n";

            oss << "Trend strength:   " << s.trendStrength << "\n";
            oss << "Noise level:      " << s.noiseLevel << "\n";
            oss << "Vol. clustering:  " << s.volatilityClusterScore << "\n";
            oss << "Mean reversion:   " << s.meanReversionScore << "\n";

            return ReportSection("Spectrum overview", oss.str());
        }

        ReportSection BuildSpectrumFeaturesSection(const SpectrumSummary &s) const
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(4);

            if (s.features.empty())
            {
                oss << "No features.\n";
                return ReportSection("Spectrum features", oss.str());
            }

            oss << "Type | Value | Description\n";
            oss << "--------------------------\n";

            for (const auto &f : s.features)
            {
                oss << FeatureTypeToString(f.type)
                    << " | " << f.value
                    << " | " << f.description << "\n";
            }

            return ReportSection("Spectrum features", oss.str());
        }

        // ========================================================================
        //                          HELPFUL METHODS
        // ========================================================================

        static double FindPrice(const std::string &symbol,
                                const std::vector<MarketDataPoint> &md)
        {
            for (const auto &m : md)
            {
                if (m.GetSymbol() == symbol)
                    return m.GetPrice();
            }
            return 0.0;
        }

        static const char *FeatureTypeToString(SpectrumFeatureType t)
        {
            switch (t)
            {
            case SpectrumFeatureType::DominantFrequency:
                return "DominantFrequency";
            case SpectrumFeatureType::SecondaryFrequency:
                return "SecondaryFrequency";
            case SpectrumFeatureType::TrendStrength:
                return "TrendStrength";
            case SpectrumFeatureType::NoiseLevel:
                return "NoiseLevel";
            case SpectrumFeatureType::VolatilityCluster:
                return "VolatilityCluster";
            case SpectrumFeatureType::MeanReversionSignal:
                return "MeanReversionSignal";
            }
            return "Unknown";
        }
    };

} // namespace Trading

#endif // REPORT_GENERATOR_H
