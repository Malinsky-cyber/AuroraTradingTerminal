#ifndef CONFIG_H
#define CONFIG_H

#include <string>
#include <vector>

#include "Engine/SpectralAnalyzer.h"
#include "Engine/TradingStrategy.h"
#include "Engine/Backtester.h"
#include "Engine/ExecutionSimulator.h"
#include "Engine/RiskManager.h"

namespace Trading
{

    // ============================================================================
    //                    APP MODE — modes of work app
    // ============================================================================

    enum class AppMode
    {
        BacktestOnly,
        LiveOnly,
        BacktestThenLive
    };

    // ============================================================================
    //                    LoggingConfig
    // ============================================================================

    struct LoggingConfig
    {
        bool enableConsole = true;
        bool enableFile = false;
        std::string fileName = "trading.log";

        LoggingConfig() = default;
    };

    // ============================================================================
    //                     SymbolConfig — config by one instrument
    // ============================================================================

    struct SymbolConfig
    {
        std::string symbol = "BTCUSDT";
        double tickSize = 0.01;
        double minQty = 0.0001;
        double maxQty = 1000.0;
        double feeRate = 0.0005; // 0.05%

        SymbolConfig() = default;
    };

    // ============================================================================
    //                     RiskConfig — highlevel limits of risk
    // ============================================================================

    struct RiskConfig
    {
        double maxLeverage = 3.0;
        double maxLossPerDay = 0.15;   // 15% від капіталу
        double maxLossPerTrade = 0.02; // 2% від капіталу
        double takeProfitFactor = 2.0; // TP ≈ 2 * ризик

        RiskConfig() = default;
    };

    // ============================================================================
    //                    GlobalConfig — main configuration
    // ============================================================================

    struct GlobalConfig
    {
        // mode of work
        AppMode mode = AppMode::BacktestThenLive;

        // list of actives
        std::vector<SymbolConfig> symbols;

        // capital's beginning
        double initialCapital = 10000.0;

        // Logging
        LoggingConfig logging;

        // risk of high level
        RiskConfig risk;

        // configs under the system
        SpectralAnalyzerConfig spectralConfig;
        StrategyConfig strategyConfig;
        BacktestConfig backtestConfig;
        ExecutionSimulatorConfig execSimConfig;
        RiskLimits riskLimits; // із RiskManager.h

        GlobalConfig()
        {
            // default one symbol
            symbols.push_back(SymbolConfig());
        }
    };

    // ============================================================================
    //                  Helpers for creating a new configs
    // ============================================================================

    inline GlobalConfig MakeDefaultBTCConfig()
    {
        GlobalConfig cfg;

        cfg.mode = AppMode::BacktestThenLive;

        cfg.symbols.clear();
        SymbolConfig s;
        s.symbol = "BTCUSDT";
        s.tickSize = 0.1;
        s.minQty = 0.001;
        s.maxQty = 10.0;
        s.feeRate = 0.0004;
        cfg.symbols.push_back(s);

        cfg.initialCapital = 15000.0;

        cfg.logging.enableConsole = true;
        cfg.logging.enableFile = false;

        cfg.risk.maxLeverage = 2.5;
        cfg.risk.maxLossPerDay = 0.10;
        cfg.risk.maxLossPerTrade = 0.015;
        cfg.risk.takeProfitFactor = 2.0;

        // SpectralAnalyzerConfig
        cfg.spectralConfig = SpectralAnalyzerConfig(
            32,   // min window
            512,  // max window
            true, // лог-доходності
            true, // normalization
            true  // centrelization
        );

        // StrategyConfig
        cfg.strategyConfig = StrategyConfig(
            0.02, // baseOrderSize (2% капіталу умовно)
            0.20, // maxOrderSize (20%)
            0.6,  // volatilitySensitivity
            0.55, // trendSensitivity
            0.55, // meanReversionSensitivity
            0.75  // noiseRejectionLevel
        );

        // BacktestConfig
        cfg.backtestConfig = BacktestConfig(
            cfg.initialCapital,
            0.0004, // feeRate
            8.0,    // slippage bps
            32      // minHistorySize
        );

        // ExecutionSimulatorConfig
        cfg.execSimConfig = ExecutionSimulatorConfig(
            5,    // minLatencyMs
            20,   // maxLatencyMs
            2.0,  // slippageBpsMin
            10.0, // slippageBpsMax
            0.20, // partialFillProbability
            0.03  // rejectionProbability
        );

        // RiskLimits (для RiskManager)
        cfg.riskLimits.maxLeverage = cfg.risk.maxLeverage;
        cfg.riskLimits.maxExposurePerSymbol = 0.35; // 35% на один актив
        cfg.riskLimits.maxPortfolioExposure = 1.0;  // 100% капіталу
        cfg.riskLimits.maxDrawdown = 0.30;          // 30%
        cfg.riskLimits.maxSingleTradeLoss = cfg.risk.maxLossPerTrade;
        cfg.riskLimits.dailyLossLimit = cfg.risk.maxLossPerDay;

        return cfg;
    }

    // Config for ETH
    inline GlobalConfig MakeConservativeETHConfig()
    {
        GlobalConfig cfg;

        cfg.mode = AppMode::BacktestOnly;

        cfg.symbols.clear();
        SymbolConfig s;
        s.symbol = "ETHUSDT";
        s.tickSize = 0.01;
        s.minQty = 0.01;
        s.maxQty = 50.0;
        s.feeRate = 0.0005;
        cfg.symbols.push_back(s);

        cfg.initialCapital = 8000.0;

        cfg.logging.enableConsole = true;
        cfg.logging.enableFile = false;

        cfg.risk.maxLeverage = 1.5;
        cfg.risk.maxLossPerDay = 0.07;
        cfg.risk.maxLossPerTrade = 0.01;
        cfg.risk.takeProfitFactor = 1.8;

        cfg.spectralConfig = SpectralAnalyzerConfig(
            32,
            256,
            true,
            true,
            true);

        cfg.strategyConfig = StrategyConfig(
            0.015,
            0.12,
            0.5,
            0.5,
            0.6,
            0.7);

        cfg.backtestConfig = BacktestConfig(
            cfg.initialCapital,
            0.0005,
            6.0,
            32);

        cfg.execSimConfig = ExecutionSimulatorConfig(
            10,
            30,
            1.0,
            6.0,
            0.10,
            0.02);

        cfg.riskLimits.maxLeverage = cfg.risk.maxLeverage;
        cfg.riskLimits.maxExposurePerSymbol = 0.30;
        cfg.riskLimits.maxPortfolioExposure = 0.8;
        cfg.riskLimits.maxDrawdown = 0.25;
        cfg.riskLimits.maxSingleTradeLoss = cfg.risk.maxLossPerTrade;
        cfg.riskLimits.dailyLossLimit = cfg.risk.maxLossPerDay;

        return cfg;
    }

} // namespace Trading

#endif // CONFIG_H
