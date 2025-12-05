#ifndef TRADING_STRATEGY_H
#define TRADING_STRATEGY_H

#include <vector>
#include <string>
#include <map>
#include <optional>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <functional>
#include <iostream>
#include <sstream>

#include "../Core/MarketDataPoint.h"
#include "../Core/Trade.h"
#include "../Core/Order.h"
#include "../Core/Portfolio.h"

#include "../Utils/Logger.h"
#include "SpectralAnalyzer.h"
#include "RiskManager.h"

namespace Trading
{

    // ============================================================================
    //                 StrategySignal
    // ============================================================================

    enum class StrategyAction
    {
        Buy,
        Sell,
        Hold
    };

    struct StrategySignal
    {
        StrategyAction action;
        double qty;
        double price;
        std::string reason;

        StrategySignal(StrategyAction a = StrategyAction::Hold,
                       double q = 0.0,
                       double p = 0.0,
                       const std::string &r = "")
            : action(a), qty(q), price(p), reason(r) {}
    };

    // ============================================================================
    //                          StrategyConfig
    // ============================================================================

    class StrategyConfig
    {
    private:
        double baseOrderSize;
        double maxOrderSize;
        double volatilitySensitivity;
        double trendSensitivity;
        double meanReversionSensitivity;
        double noiseRejectionLevel;

    public:
        StrategyConfig(double base = 0.01,
                       double max = 0.25,
                       double vol = 0.5,
                       double trend = 0.5,
                       double meanrev = 0.5,
                       double noise = 0.7)
            : baseOrderSize(base),
              maxOrderSize(max),
              volatilitySensitivity(vol),
              trendSensitivity(trend),
              meanReversionSensitivity(meanrev),
              noiseRejectionLevel(noise)
        {
        }

        double BaseOrderSize() const { return baseOrderSize; }
        double MaxOrderSize() const { return maxOrderSize; }
        double VolatilitySensitivity() const { return volatilitySensitivity; }
        double TrendSensitivity() const { return trendSensitivity; }
        double MeanReversionSensitivity() const { return meanReversionSensitivity; }
        double NoiseRejectionLevel() const { return noiseRejectionLevel; }
    };

    // ============================================================================
    //                              TradingStrategy
    // ============================================================================

    class TradingStrategy
    {
    private:
        StrategyConfig config;
        Logger logger;

    public:
        TradingStrategy(const StrategyConfig &cfg = StrategyConfig())
            : config(cfg), logger() {}

        const StrategyConfig &GetConfig() const { return config; }

        // ------------------------------------------------------------------------
        //              PUBLIC METHODS: вирішити Buy / Sell / Hold
        // ------------------------------------------------------------------------

        StrategySignal GenerateSignal(const std::string &symbol,
                                      const std::vector<MarketDataPoint> &market,
                                      SpectralAnalyzer &sa,
                                      const RiskManager &rm,
                                      const Portfolio &pf)
        {

            std::optional<double> lastPx = GetLastPrice(market, symbol);
            if (!lastPx.has_value())
            {
                logger.Warn("Strategy: no market data for " + symbol);
                return StrategySignal(StrategyAction::Hold, 0.0, 0.0, "No market data");
            }

            SpectrumSummary spectrum = sa.AnalyzeSymbol(market, symbol);

            RiskSnapshot snap = rm.BuildSnapshot(pf, market);

            double trend = spectrum.trendStrength;
            double mr = spectrum.meanReversionScore;
            double noise = spectrum.noiseLevel;
            double volCl = spectrum.volatilityClusterScore;

            double price = lastPx.value();
            double qty = ComputeDynamicSize(spectrum, snap);

            // --------------------------------------------------------------------
            //                  LOGIC OF ACCEPTING the DECISIONS
            // --------------------------------------------------------------------

            if (noise > config.NoiseRejectionLevel())
            {
                return StrategySignal(StrategyAction::Hold, 0.0, price, "Market too noisy");
            }

            if (trend > config.TrendSensitivity())
            {
                if (trend > 0.75)
                    return StrategySignal(StrategyAction::Buy, qty, price, "Strong trend upwards");
                else
                    return StrategySignal(StrategyAction::Buy, qty * 0.5, price, "Moderate trend");
            }

            if (mr > config.MeanReversionSensitivity())
            {
                double direction = ComputeMeanReversionDirection(market, symbol);

                if (direction < 0.0)
                    return StrategySignal(StrategyAction::Sell, qty, price, "Mean reversion sell");

                if (direction > 0.0)
                    return StrategySignal(StrategyAction::Buy, qty, price, "Mean reversion buy");
            }

            if (volCl > config.VolatilitySensitivity())
            {
                return StrategySignal(StrategyAction::Hold, 0.0, price, "Volatility cluster detected");
            }

            return StrategySignal(StrategyAction::Hold, 0.0, price, "Default hold");
        }

    private:
        // ========================================================================
        //                   HELPFUL METHODS
        // ========================================================================

        std::optional<double> GetLastPrice(const std::vector<MarketDataPoint> &market,
                                           const std::string &symbol) const
        {
            for (auto it = market.rbegin(); it != market.rend(); ++it)
            {
                if (it->GetSymbol() == symbol)
                    return it->GetPrice();
            }
            return std::nullopt;
        }

        double ComputeDynamicSize(const SpectrumSummary &sp,
                                  const RiskSnapshot &snap) const
        {
            double base = config.BaseOrderSize();

            // Trend
            base *= (1.0 + sp.trendStrength * 0.75);

            // Mean reversion
            base *= (1.0 + sp.meanReversionScore * 0.50);

            // Noise → зменшуємо
            base *= (1.0 - sp.noiseLevel * 0.65);

            // Висока волатильність → ще менше
            base *= (1.0 - sp.volatilityClusterScore * 0.40);

            // Експозиція → нормуємо
            if (snap.totalExposure > 0.0)
            {
                double exposureFactor = 1.0 / (1.0 + snap.totalExposure / 10000.0);
                base *= exposureFactor;
            }

            // Обмеження розміру
            if (base > config.MaxOrderSize())
                base = config.MaxOrderSize();

            if (base < config.BaseOrderSize() * 0.1)
                base = config.BaseOrderSize() * 0.1;

            return base;
        }

        // Mean reversion signal direction
        double ComputeMeanReversionDirection(const std::vector<MarketDataPoint> &market,
                                             const std::string &symbol) const
        {
            std::vector<double> prices;
            for (const auto &p : market)
            {
                if (p.GetSymbol() == symbol)
                {
                    prices.push_back(p.GetPrice());
                }
            }

            if (prices.size() < 3)
                return 0.0;

            double last = prices.back();
            double mean = std::accumulate(prices.begin(), prices.end(), 0.0) / prices.size();

            if (last > mean)
                return -1.0; // Sell

            if (last < mean)
                return 1.0; // Buy

            return 0.0;
        }
    };

} // namespace Trading

#endif // TRADING_STRATEGY_H
