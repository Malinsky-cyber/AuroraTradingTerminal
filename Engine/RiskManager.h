#ifndef RISK_MANAGER_H
#define RISK_MANAGER_H

#include <string>
#include <vector>
#include <map>
#include <cmath>
#include <optional>
#include <iostream>
#include <sstream>
#include <iomanip>

#include "../Core/Order.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"
#include "../Core/Portfolio.h"
#include "../Utils/Logger.h"

namespace Trading
{

    // ============================================================================
    //                            RiskLimits
    // ============================================================================

    struct RiskLimits
    {

        double maxOrderNotional = 10000.0;
        double maxSymbolPosition = 2.0;
        double maxTotalExposure = 50000.0;
        double maxDailyLoss = 1000.0;
        double maxLeverage = 5.0;

        double maxExposurePerSymbol = 0.30;
        double maxPortfolioExposure = 1.0;
        double maxDrawdown = 0.30;
        double maxSingleTradeLoss = 0.02;
        double dailyLossLimit = 0.10;
    };

    // ============================================================================
    //                         RiskSnapshot — status of risk
    // ============================================================================

    struct RiskSnapshot
    {
        double totalExposure = 0.0;
        double longExposure = 0.0;
        double shortExposure = 0.0;
        double netExposure = 0.0;

        double realizedPnL = 0.0;
        double unrealizedPnL = 0.0;
        double netPnL = 0.0;

        double maxSymbolExposure = 0.0;
        std::string maxSymbol;

        double leverage = 0.0;
    };

    // ============================================================================
    //                         RiskAlert
    // ============================================================================

    struct RiskAlert
    {
        bool triggered = false;
        std::string message;

        RiskAlert() = default;
        RiskAlert(bool trig, const std::string &msg)
            : triggered(trig), message(msg)
        {
        }
    };

    // ============================================================================
    //                             RiskManager
    // ============================================================================

    class RiskManager
    {
    private:
        RiskLimits limits;
        Logger logger;

    public:
        RiskManager(const RiskLimits &l = RiskLimits())
            : limits(l), logger()
        {
        }

        const RiskLimits &GetLimits() const { return limits; }

        // ------------------------------------------------------------------------
        //              (pre-trade check)
        // ------------------------------------------------------------------------

        RiskAlert CheckOrder(const Portfolio &pf,
                             const std::string &symbol,
                             double qty,
                             double price) const
        {

            double notional = std::fabs(qty * price);
            if (notional > limits.maxOrderNotional)
            {
                std::ostringstream oss;
                oss << "Order notional " << notional
                    << " exceeds maxOrderNotional " << limits.maxOrderNotional;
                return RiskAlert(true, oss.str());
            }

            double currentPos = 0.0;
            auto allPos = pf.GetAll();
            auto it = allPos.find(symbol);
            if (it != allPos.end())
            {
                currentPos = it->second.GetQuantity();
            }

            double newPos = currentPos + qty;
            if (std::fabs(newPos) > limits.maxSymbolPosition)
            {
                std::ostringstream oss;
                oss << "Symbol position " << newPos
                    << " exceeds maxSymbolPosition "
                    << limits.maxSymbolPosition;
                return RiskAlert(true, oss.str());
            }

            return RiskAlert(false, "");
        }

        RiskAlert CheckOrder(const Portfolio &pf, const Order &o) const
        {
            return CheckOrder(pf, o.GetSymbol(), o.GetQuantity(), o.GetPrice());
        }

        RiskSnapshot BuildSnapshot(const Portfolio &pf,
                                   const std::vector<MarketDataPoint> &md) const
        {
            RiskSnapshot snap;

            auto allPos = pf.GetAll();
            for (const auto &kv : allPos)
            {
                const std::string &sym = kv.first;
                const Position &pos = kv.second;

                double px = FindPrice(sym, md);
                double exposure = pos.GetQuantity() * px;

                snap.netExposure += exposure;
                if (exposure >= 0.0)
                    snap.longExposure += exposure;
                else
                    snap.shortExposure += std::fabs(exposure);

                double absExp = std::fabs(exposure);
                snap.totalExposure += absExp;

                if (absExp > snap.maxSymbolExposure)
                {
                    snap.maxSymbolExposure = absExp;
                    snap.maxSymbol = sym;
                }
            }

            snap.realizedPnL = pf.TotalRealizedPnL();
            snap.unrealizedPnL = PortfolioPnLCalculator::Unrealized(pf, md);
            snap.netPnL = snap.realizedPnL + snap.unrealizedPnL;

            double equity = 10000.0 + snap.netPnL;
            snap.leverage = (equity != 0.0)
                                ? snap.totalExposure / std::fabs(equity)
                                : 0.0;

            return snap;
        }

        // ------------------------------------------------------------------------
        //                    Checking limits of a bag
        // ------------------------------------------------------------------------

        std::vector<RiskAlert> CheckPortfolioLimits(const RiskSnapshot &snap) const
        {
            std::vector<RiskAlert> alerts;

            if (snap.totalExposure > limits.maxTotalExposure)
            {
                std::ostringstream oss;
                oss << "Total exposure " << snap.totalExposure
                    << " exceeds limit " << limits.maxTotalExposure;
                alerts.emplace_back(true, oss.str());
            }

            if (snap.leverage > limits.maxLeverage)
            {
                std::ostringstream oss;
                oss << "Leverage " << snap.leverage
                    << " exceeds maxLeverage " << limits.maxLeverage;
                alerts.emplace_back(true, oss.str());
            }

            if (snap.netPnL < -std::fabs(limits.maxDailyLoss))
            {
                std::ostringstream oss;
                oss << "Net PnL " << snap.netPnL
                    << " worse than maxDailyLoss " << -std::fabs(limits.maxDailyLoss);
                alerts.emplace_back(true, oss.str());
            }

            return alerts;
        }

        // ------------------------------------------------------------------------
        //                     Stress-tests
        // ------------------------------------------------------------------------

        double StressTestDown(const Portfolio &pf,
                              const std::vector<MarketDataPoint> &md,
                              double shockPercent) const
        {
            double result = 0.0;
            auto allPos = pf.GetAll();

            for (const auto &kv : allPos)
            {
                const std::string &sym = kv.first;
                const Position &pos = kv.second;

                double px = FindPrice(sym, md);
                double shockedPx = px * (1.0 - std::fabs(shockPercent) / 100.0);

                result += (shockedPx - pos.GetAvgPrice()) * pos.GetQuantity();
            }

            return result;
        }

        double StressTestUp(const Portfolio &pf,
                            const std::vector<MarketDataPoint> &md,
                            double shockPercent) const
        {
            double result = 0.0;
            auto allPos = pf.GetAll();

            for (const auto &kv : allPos)
            {
                const std::string &sym = kv.first;
                const Position &pos = kv.second;

                double px = FindPrice(sym, md);
                double shockedPx = px * (1.0 + std::fabs(shockPercent) / 100.0);

                result += (shockedPx - pos.GetAvgPrice()) * pos.GetQuantity();
            }

            return result;
        }

        // ------------------------------------------------------------------------
        //                       Approximate VaR
        // ------------------------------------------------------------------------

        double ApproximateVaR(const RiskSnapshot &snap,
                              double confidenceFactor = 0.02) const
        {
            return snap.totalExposure * confidenceFactor;
        }

        // ------------------------------------------------------------------------
        //                           LOGISTIC
        // ------------------------------------------------------------------------

        void LogSnapshot(const RiskSnapshot &snap)
        {
            std::ostringstream oss;
            oss << "[RiskSnapshot] totalExp=" << snap.totalExposure
                << " long=" << snap.longExposure
                << " short=" << snap.shortExposure
                << " netExp=" << snap.netExposure
                << " realizedPnL=" << snap.realizedPnL
                << " unrealizedPnL=" << snap.unrealizedPnL
                << " netPnL=" << snap.netPnL
                << " maxSym=" << snap.maxSymbol
                << " maxSymExp=" << snap.maxSymbolExposure
                << " leverage=" << snap.leverage;
            logger.Info(oss.str());
        }

        void LogAlerts(const std::vector<RiskAlert> &alerts)
        {
            for (const auto &a : alerts)
            {
                if (a.triggered)
                {
                    logger.Warn("RISK ALERT: " + a.message);
                }
            }
        }

    private:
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
    };

} // namespace Trading

#endif // RISK_MANAGER_H
