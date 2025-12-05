#ifndef EXECUTION_SIMULATOR_H
#define EXECUTION_SIMULATOR_H

#include <vector>
#include <string>
#include <optional>
#include <random>
#include <chrono>
#include <thread>
#include <cmath>
#include <algorithm>
#include <sstream>

#include "../Core/Order.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"
#include "../Core/Portfolio.h"
#include "../Utils/Logger.h"

namespace Trading
{

    // ============================================================================
    //                     ExecutionSimulatorConfig — configuration
    // ============================================================================

    class ExecutionSimulatorConfig
    {
    private:
        int minLatencyMs;
        int maxLatencyMs;

        double slippageBpsMin;
        double slippageBpsMax;

        double partialFillProbability;
        double rejectionProbability;

    public:
        ExecutionSimulatorConfig(int minL = 5,
                                 int maxL = 20,
                                 double slipMin = 2.0,
                                 double slipMax = 8.0,
                                 double partialProb = 0.15,
                                 double rejectProb = 0.03)
            : minLatencyMs(minL),
              maxLatencyMs(maxL),
              slippageBpsMin(slipMin),
              slippageBpsMax(slipMax),
              partialFillProbability(partialProb),
              rejectionProbability(rejectProb)
        {
        }

        int MinLatency() const { return minLatencyMs; }
        int MaxLatency() const { return maxLatencyMs; }

        double SlippageMin() const { return slippageBpsMin; }
        double SlippageMax() const { return slippageBpsMax; }

        double PartialFillProb() const { return partialFillProbability; }
        double RejectionProb() const { return rejectionProbability; }
    };

    // ============================================================================
    //                        ExecutionReport — result
    // ============================================================================

    struct ExecutionReport
    {
        bool filled = false;
        bool partiallyFilled = false;
        bool rejected = false;

        double executedQty = 0.0;
        double executedPrice = 0.0;
        double fee = 0.0;

        std::string message;

        std::string ToString() const
        {
            std::ostringstream oss;
            oss << "[ExecutionReport] filled=" << filled
                << " partial=" << partiallyFilled
                << " rejected=" << rejected
                << " qty=" << executedQty
                << " px=" << executedPrice
                << " fee=" << fee
                << " msg=" << message;
            return oss.str();
        }
    };

    // ============================================================================
    //                            ExecutionSimulator
    // ============================================================================

    class ExecutionSimulator
    {
    private:
        ExecutionSimulatorConfig config;
        Logger logger;

    public:
        ExecutionSimulator(const ExecutionSimulatorConfig &cfg = ExecutionSimulatorConfig())
            : config(cfg), logger() {}

        const ExecutionSimulatorConfig &GetConfig() const { return config; }

        // ------------------------------------------------------------------------
        //                         MAIN METHOD
        // ------------------------------------------------------------------------

        ExecutionReport Execute(const Order &order,
                                const MarketDataPoint &mkt,
                                double feeRate = 0.0005)
        {
            ExecutionReport report;

            // imulame latency
            int delay = RandomInt(config.MinLatency(), config.MaxLatency());
            SleepMs(delay);

            // possible a canceled order
            if (RandomReal(0.0, 1.0) < config.RejectionProb())
            {
                report.rejected = true;
                report.message = "Order rejected by simulator.";
                logger.Warn(report.ToString());
                return report;
            }

            double basePrice = mkt.GetPrice();
            if (basePrice <= 0.0)
            {
                report.rejected = true;
                report.message = "Invalid market price.";
                logger.Warn(report.ToString());
                return report;
            }

            bool isBuy = (order.GetSideEnum() == OrderSide::Buy);

            // spread
            double bid = mkt.GetBid();
            double ask = mkt.GetAsk();

            double refPrice =
                isBuy ? ask : bid > 0.0 ? bid
                                        : basePrice;

            double slip = RandomReal(config.SlippageMin(), config.SlippageMax()) / 10000.0;
            double execPrice = refPrice * (isBuy ? (1.0 + slip) : (1.0 - slip));

            double finalQty = order.GetQuantity();

            double partialChance = RandomReal(0.0, 1.0);
            if (partialChance < config.PartialFillProb())
            {

                double factor = RandomReal(0.2, 0.8);
                finalQty *= factor;
                report.partiallyFilled = true;
            }

            report.filled = true;
            report.executedQty = finalQty;
            report.executedPrice = execPrice;

            double notional = std::fabs(finalQty * execPrice);
            report.fee = notional * feeRate;
            report.message = "Order executed successfully.";

            logger.Info(report.ToString());
            return report;
        }

        // ------------------------------------------------------------------------
        //                  ALTERNATIVE METHOD: with updating of a bag
        // ------------------------------------------------------------------------

        Trade ExecuteAndApply(const Order &order,
                              const MarketDataPoint &mkt,
                              Portfolio &pf,
                              double feeRate = 0.0005)
        {
            ExecutionReport rep = Execute(order, mkt, feeRate);

            if (rep.rejected || rep.executedQty == 0.0)
            {
                return Trade(0, 0, order.GetSymbol(), 0.0, 0.0, 0.0, "REJECTED");
            }

            Trade t(
                static_cast<int>(std::rand()),
                0,
                order.GetSymbol(),
                rep.executedQty,
                rep.executedPrice,
                rep.fee,
                "SIM");

            pf.ApplyTrade(t);
            return t;
        }

    private:
        // ========================================================================
        //                         HELPFUL METHODS
        // ========================================================================

        static void SleepMs(int ms)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }

        static int RandomInt(int a, int b)
        {
            static thread_local std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<int> dist(a, b);
            return dist(rng);
        }

        static double RandomReal(double a, double b)
        {
            static thread_local std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<double> dist(a, b);
            return dist(rng);
        }
    };

} // namespace Trading

#endif // EXECUTION_SIMULATOR_H
