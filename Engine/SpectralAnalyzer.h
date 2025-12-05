#ifndef SPECTRAL_ANALYZER_H
#define SPECTRAL_ANALYZER_H

#include <vector>
#include <string>
#include <map>
#include <complex>
#include <cmath>
#include <numeric>
#include <algorithm>
#include <optional>
#include <sstream>
#include <iostream>
#include <iomanip>

#include "../Core/MarketDataPoint.h"
#include "../Core/Trade.h"
#include "../Utils/Logger.h"

namespace Trading
{

    // ============================================================================
    //                       SpectralAnalyzerConfig — налаштування
    // ============================================================================

    class SpectralAnalyzerConfig
    {
    private:
        std::size_t minWindowSize;
        std::size_t maxWindowSize;
        bool useLogReturns;
        bool normalizeSeries;
        bool centerSeries;

    public:
        SpectralAnalyzerConfig(std::size_t minW = 16,
                               std::size_t maxW = 512,
                               bool logR = true,
                               bool norm = true,
                               bool center = true)
            : minWindowSize(minW),
              maxWindowSize(maxW),
              useLogReturns(logR),
              normalizeSeries(norm),
              centerSeries(center)
        {
        }

        std::size_t MinWindowSize() const { return minWindowSize; }
        std::size_t MaxWindowSize() const { return maxWindowSize; }
        bool UseLogReturns() const { return useLogReturns; }
        bool NormalizeSeries() const { return normalizeSeries; }
        bool CenterSeries() const { return centerSeries; }
    };

    // ============================================================================
    //                          SpectrumFeatureType / Feature
    // ============================================================================

    enum class SpectrumFeatureType
    {
        DominantFrequency,
        SecondaryFrequency,
        TrendStrength,
        NoiseLevel,
        VolatilityCluster,
        MeanReversionSignal
    };

    struct SpectrumFeature
    {
        SpectrumFeatureType type;
        double value;
        std::string description;

        SpectrumFeature(SpectrumFeatureType t = SpectrumFeatureType::DominantFrequency,
                        double v = 0.0,
                        const std::string &d = "")
            : type(t), value(v), description(d)
        {
        }
    };

    // ============================================================================
    //                          SpectrumSummary — підсумок аналізу
    // ============================================================================

    struct SpectrumSummary
    {
        std::string symbol;
        std::size_t windowSize = 0;

        double dominantFrequency = 0.0;
        double secondaryFrequency = 0.0;

        double trendStrength = 0.0; // 0..1
        double noiseLevel = 0.0;    // 0..1
        double volatilityClusterScore = 0.0;
        double meanReversionScore = 0.0;

        std::vector<SpectrumFeature> features;

        std::string ToString() const
        {
            std::ostringstream oss;
            oss << "[SpectrumSummary] symbol=" << symbol
                << " window=" << windowSize
                << " domFreq=" << dominantFrequency
                << " secFreq=" << secondaryFrequency
                << " trend=" << trendStrength
                << " noise=" << noiseLevel
                << " volCluster=" << volatilityClusterScore
                << " meanRev=" << meanReversionScore;
            return oss.str();
        }
    };

    // ============================================================================
    //                           SpectralAnalyzer
    // ============================================================================

    class SpectralAnalyzer
    {
    private:
        SpectralAnalyzerConfig config;
        Logger logger;

    public:
        SpectralAnalyzer(const SpectralAnalyzerConfig &cfg = SpectralAnalyzerConfig())
            : config(cfg),
              logger()
        {
        }

        const SpectralAnalyzerConfig &GetConfig() const { return config; }

        // ------------------------------------------------------------------------
        //                 PUBLIC ANALIZE METHODS
        // ------------------------------------------------------------------------

        SpectrumSummary AnalyzeSymbol(const std::vector<MarketDataPoint> &points,
                                      const std::string &symbol)
        {
            std::vector<double> priceSeries = BuildPriceSeries(points, symbol);
            std::vector<double> series = BuildWorkingSeries(priceSeries);

            SpectrumSummary summary;
            summary.symbol = symbol;
            summary.windowSize = series.size();

            if (series.size() < config.MinWindowSize())
            {
                logger.Warn("SpectralAnalyzer: series too short for symbol " + symbol);
                return summary;
            }

            std::vector<std::complex<double>> spectrum = ComputeDFT(series);
            std::vector<double> power = ComputePowerSpectrum(spectrum);

            summary.dominantFrequency = DetectDominantFrequency(power);
            summary.secondaryFrequency = DetectSecondaryFrequency(power, summary.dominantFrequency);
            summary.trendStrength = EstimateTrendStrength(series);
            summary.noiseLevel = EstimateNoiseLevel(series, power);
            summary.volatilityClusterScore = DetectVolatilityClusters(series);
            summary.meanReversionScore = DetectMeanReversion(series);

            BuildFeatureList(summary);

            logger.Info(summary.ToString());

            return summary;
        }

        // ANALIZE of a few methods
        std::map<std::string, SpectrumSummary>
        AnalyzeMultiSymbol(const std::vector<MarketDataPoint> &points,
                           const std::vector<std::string> &symbols)
        {
            std::map<std::string, SpectrumSummary> result;
            for (const auto &sym : symbols)
            {
                result[sym] = AnalyzeSymbol(points, sym);
            }
            return result;
        }

        double MarketComplexityScore(const SpectrumSummary &summary) const
        {
            double score =
                0.25 * summary.trendStrength +
                0.25 * summary.noiseLevel +
                0.25 * summary.volatilityClusterScore +
                0.25 * summary.meanReversionScore;

            return Clamp(score, 0.0, 1.0);
        }

        bool IsTrendDominant(const SpectrumSummary &summary, double threshold = 0.6) const
        {
            return summary.trendStrength > threshold && summary.noiseLevel < 0.8;
        }

        bool IsMeanReversionDominant(const SpectrumSummary &summary, double threshold = 0.6) const
        {
            return summary.meanReversionScore > threshold;
        }

        bool IsNoisy(const SpectrumSummary &summary, double threshold = 0.7) const
        {
            return summary.noiseLevel > threshold;
        }

    private:
        // ------------------------------------------------------------------------
        //                 BUILDING OF A TIME STRING MarketDataPoint
        // ------------------------------------------------------------------------

        std::vector<double> BuildPriceSeries(const std::vector<MarketDataPoint> &points,
                                             const std::string &symbol) const
        {
            std::vector<double> series;
            series.reserve(points.size());

            for (const auto &p : points)
            {
                if (p.GetSymbol() == symbol)
                {
                    double px = p.GetPrice();
                    if (px > 0.0)
                        series.push_back(px);
                }
            }
            return series;
        }

        std::vector<double> BuildWorkingSeries(const std::vector<double> &prices) const
        {
            std::vector<double> series;

            if (prices.size() < 2)
            {
                return series;
            }

            if (config.UseLogReturns())
            {
                series.reserve(prices.size() - 1);
                for (std::size_t i = 1; i < prices.size(); ++i)
                {
                    double prev = prices[i - 1];
                    double curr = prices[i];
                    if (prev > 0.0 && curr > 0.0)
                    {
                        double r = std::log(curr / prev);
                        series.push_back(r);
                    }
                }
            }
            else
            {
                series.reserve(prices.size() - 1);
                for (std::size_t i = 1; i < prices.size(); ++i)
                {
                    double r = prices[i] - prices[i - 1];
                    series.push_back(r);
                }
            }

            if (config.CenterSeries())
            {
                Center(series);
            }

            if (config.NormalizeSeries())
            {
                Normalize(series);
            }

            if (series.size() > config.MaxWindowSize())
            {
                series.erase(series.begin(), series.end() - static_cast<long>(config.MaxWindowSize()));
            }

            return series;
        }

        // ------------------------------------------------------------------------
        //                        BASIC TRANSFORMATIONS
        // ------------------------------------------------------------------------

        std::vector<std::complex<double>> ComputeDFT(const std::vector<double> &series) const
        {
            const std::size_t N = series.size();
            std::vector<std::complex<double>> out(N);

            const double pi = 3.14159265358979323846;
            for (std::size_t k = 0; k < N; ++k)
            {
                std::complex<double> sum(0.0, 0.0);
                for (std::size_t n = 0; n < N; ++n)
                {
                    double angle = -2.0 * pi * static_cast<double>(k * n) / static_cast<double>(N);
                    std::complex<double> w(std::cos(angle), std::sin(angle));
                    sum += series[n] * w;
                }
                out[k] = sum;
            }
            return out;
        }

        std::vector<double> ComputePowerSpectrum(const std::vector<std::complex<double>> &spectrum) const
        {
            std::vector<double> power;
            power.reserve(spectrum.size());
            for (const auto &c : spectrum)
            {
                power.push_back(std::norm(c));
            }
            return power;
        }

        double DetectDominantFrequency(const std::vector<double> &power) const
        {
            if (power.empty())
                return 0.0;

            std::size_t startIdx = 1;
            std::size_t bestIdx = startIdx;
            double bestVal = power[startIdx];

            for (std::size_t k = startIdx + 1; k < power.size() / 2; ++k)
            {
                if (power[k] > bestVal)
                {
                    bestVal = power[k];
                    bestIdx = k;
                }
            }

            double freq = static_cast<double>(bestIdx) / static_cast<double>(power.size());
            return freq;
        }

        double DetectSecondaryFrequency(const std::vector<double> &power,
                                        double dominantFreq) const
        {
            if (power.empty())
                return 0.0;

            double bestVal = 0.0;
            std::size_t bestIdx = 0;

            for (std::size_t k = 1; k < power.size() / 2; ++k)
            {
                double freq = static_cast<double>(k) / static_cast<double>(power.size());
                if (std::fabs(freq - dominantFreq) < 1e-6)
                    continue;

                if (power[k] > bestVal)
                {
                    bestVal = power[k];
                    bestIdx = k;
                }
            }

            if (bestIdx == 0)
                return 0.0;
            return static_cast<double>(bestIdx) / static_cast<double>(power.size());
        }

        double EstimateTrendStrength(const std::vector<double> &series) const
        {
            if (series.size() < 2)
                return 0.0;

            std::size_t N = series.size();
            std::vector<double> x(N);
            for (std::size_t i = 0; i < N; ++i)
            {
                x[i] = static_cast<double>(i);
            }

            double corr = Correlation(x, series);
            double strength = std::fabs(corr);
            return Clamp(strength, 0.0, 1.0);
        }

        double EstimateNoiseLevel(const std::vector<double> &series,
                                  const std::vector<double> &power) const
        {
            if (series.size() < 2 || power.empty())
                return 0.0;

            double totalPower = std::accumulate(power.begin(), power.end(), 0.0);

            // виділяємо 3 найвищих піки
            std::vector<double> sorted = power;
            std::sort(sorted.begin(), sorted.end(), std::greater<double>());

            std::size_t take = std::min<std::size_t>(3, sorted.size());
            double peakSum = 0.0;
            for (std::size_t i = 0; i < take; ++i)
            {
                peakSum += sorted[i];
            }

            if (totalPower <= 0.0)
                return 0.0;

            double ratio = (totalPower - peakSum) / totalPower;
            return Clamp(ratio, 0.0, 1.0);
        }

        double DetectVolatilityClusters(const std::vector<double> &series) const
        {
            if (series.size() < 3)
                return 0.0;

            std::vector<double> absVals(series.size());
            for (std::size_t i = 0; i < series.size(); ++i)
            {
                absVals[i] = std::fabs(series[i]);
            }

            std::vector<double> shifted(series.size());
            shifted[0] = 0.0;
            for (std::size_t i = 1; i < series.size(); ++i)
            {
                shifted[i] = absVals[i - 1];
            }

            double corr = Correlation(absVals, shifted);
            return Clamp(std::fabs(corr), 0.0, 1.0);
        }

        double DetectMeanReversion(const std::vector<double> &series) const
        {
            if (series.size() < 2)
                return 0.0;

            std::vector<double> shifted(series.size());
            shifted[0] = 0.0;
            for (std::size_t i = 1; i < series.size(); ++i)
            {
                shifted[i] = series[i - 1];
            }

            double corr = Correlation(series, shifted);

            double score = corr < 0.0 ? -corr : 0.0;
            return Clamp(score, 0.0, 1.0);
        }

        void BuildFeatureList(SpectrumSummary &summary) const
        {
            summary.features.clear();

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::DominantFrequency,
                    summary.dominantFrequency,
                    "Main cycle in normalized frequency units."));

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::SecondaryFrequency,
                    summary.secondaryFrequency,
                    "Second significant cycle (if any)."));

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::TrendStrength,
                    summary.trendStrength,
                    "0..1, where 1 ~ strong trend."));

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::NoiseLevel,
                    summary.noiseLevel,
                    "0..1, where 1 ~ highly noisy."));

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::VolatilityCluster,
                    summary.volatilityClusterScore,
                    "0..1, volatility clustering degree."));

            summary.features.push_back(
                SpectrumFeature(
                    SpectrumFeatureType::MeanReversionSignal,
                    summary.meanReversionScore,
                    "0..1, strong negative autocorrelation means > 0.6."));
        }

        // ------------------------------------------------------------------------
        //                      Mathematic Helpful Functions
        // ------------------------------------------------------------------------

        static void Center(std::vector<double> &v)
        {
            if (v.empty())
                return;
            double mean = std::accumulate(v.begin(), v.end(), 0.0) / static_cast<double>(v.size());
            for (auto &x : v)
            {
                x -= mean;
            }
        }

        static void Normalize(std::vector<double> &v)
        {
            if (v.empty())
                return;
            double sumSq = 0.0;
            for (double x : v)
                sumSq += x * x;
            if (sumSq <= 0.0)
                return;
            double norm = std::sqrt(sumSq);
            for (auto &x : v)
                x /= norm;
        }

        static double Correlation(const std::vector<double> &a,
                                  const std::vector<double> &b)
        {
            if (a.size() != b.size() || a.empty())
                return 0.0;

            std::size_t N = a.size();
            double meanA = std::accumulate(a.begin(), a.end(), 0.0) / static_cast<double>(N);
            double meanB = std::accumulate(b.begin(), b.end(), 0.0) / static_cast<double>(N);

            double num = 0.0;
            double denA = 0.0;
            double denB = 0.0;

            for (std::size_t i = 0; i < N; ++i)
            {
                double da = a[i] - meanA;
                double db = b[i] - meanB;
                num += da * db;
                denA += da * da;
                denB += db * db;
            }

            if (denA <= 0.0 || denB <= 0.0)
                return 0.0;
            double corr = num / std::sqrt(denA * denB);
            return Clamp(corr, -1.0, 1.0);
        }

        static double Clamp(double v, double lo, double hi)
        {
            if (v < lo)
                return lo;
            if (v > hi)
                return hi;
            return v;
        }
    };

} // namespace Trading

#endif // SPECTRAL_ANALYZER_H
