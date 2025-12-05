#ifndef DATAFEED_H
#define DATAFEED_H

#include <string>
#include <vector>
#include <map>
#include <random>
#include <chrono>
#include <thread>
#include <mutex>
#include <functional>
#include <iostream>
#include <optional>
#include <atomic>
#include <iomanip>
#include <sstream>

#include "../Core/MarketDataPoint.h"
#include "../Core/Trade.h"
#include "../Utils/Logger.h"

namespace Trading
{

    struct MarketTick
    {
        std::string symbol;
        double lastPrice;
        double bid;
        double ask;
        double volume;
        std::string timestamp;

        MarketTick(const std::string &sym = "",
                   double lp = 0.0,
                   double b = 0.0,
                   double a = 0.0,
                   double vol = 0.0,
                   const std::string &ts = "")
            : symbol(sym),
              lastPrice(lp),
              bid(b),
              ask(a),
              volume(vol),
              timestamp(ts)
        {
        }
    };

    class DataFeedConfig
    {
    private:
        int minDelayMs;
        int maxDelayMs;

        bool enableSpikes;
        bool enableDrops;
        bool enableVolumeBursts;

    public:
        DataFeedConfig(int minD = 15,
                       int maxD = 35,
                       bool spikes = true,
                       bool drops = true,
                       bool volumeBursts = true)
            : minDelayMs(minD),
              maxDelayMs(maxD),
              enableSpikes(spikes),
              enableDrops(drops),
              enableVolumeBursts(volumeBursts)
        {
        }

        int MinDelay() const { return minDelayMs; }
        int MaxDelay() const { return maxDelayMs; }
        bool SpikesEnabled() const { return enableSpikes; }
        bool DropsEnabled() const { return enableDrops; }
        bool VolumeBurstsEnabled() const { return enableVolumeBursts; }
    };

    class PriceModel
    {
    private:
        std::mt19937 rng;
        std::normal_distribution<double> volDist;
        std::uniform_real_distribution<double> spikeDist;
        std::uniform_real_distribution<double> dropDist;
        std::uniform_real_distribution<double> volBurst;

    public:
        PriceModel()
            : rng(std::random_device{}()),
              volDist(0.0, 0.35),
              spikeDist(1.02, 1.20),
              dropDist(0.75, 0.98),
              volBurst(1.5, 10.0)
        {
        }

        double Next(double px)
        {
            double delta = volDist(rng);
            double newPx = px + delta;
            return (newPx < 0.0001) ? 0.0001 : newPx;
        }

        double Spike(double px) { return px * spikeDist(rng); }
        double Drop(double px) { return px * dropDist(rng); }
        double Volume() { return volBurst(rng); }
    };

    class DataFeed
    {
    private:
        DataFeedConfig config;
        PriceModel priceModel;
        Logger logger;

        std::map<std::string, double> lastPrice;
        std::map<std::string, double> lastBid;
        std::map<std::string, double> lastAsk;
        std::map<std::string, double> lastVolume;

        // ********** історія **********
        std::map<std::string, std::vector<MarketTick>> history;

        std::mutex feedMutex;
        std::atomic<bool> running;

        std::function<void(const MarketTick &)> tickCallback;

        std::optional<std::thread> feedThread;

    public:
        DataFeed(const DataFeedConfig &cfg = DataFeedConfig())
            : config(cfg),
              priceModel(),
              logger(),
              running(false)
        {
        }

        ~DataFeed()
        {
            Stop();
        }

        void Start()
        {
            if (running.load())
                return;

            running.store(true);
            logger.Info("DataFeed started.");

            feedThread = std::thread([&]()
                                     {
                while (running.load()) {
                    GenerateTicksForAll();
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(RandomInt(config.MinDelay(),
                                                            config.MaxDelay()))
                    );
                } });
        }

        void Stop()
        {
            if (!running.load())
                return;

            running.store(false);
            if (feedThread && feedThread->joinable())
                feedThread->join();

            logger.Info("DataFeed stopped.");
        }

        bool IsRunning() const { return running.load(); }

        void Subscribe(const std::string &symbol, double initialPrice = 100.0)
        {
            std::lock_guard<std::mutex> lock(feedMutex);

            lastPrice[symbol] = initialPrice;
            lastBid[symbol] = initialPrice - 0.5;
            lastAsk[symbol] = initialPrice + 0.5;
            lastVolume[symbol] = 1.0;

            history[symbol] = {};

            logger.Info("Subscribed symbol: " + symbol);
        }

        bool IsSubscribed(const std::string &symbol) const
        {
            return lastPrice.find(symbol) != lastPrice.end();
        }

        void SetTickCallback(std::function<void(const MarketTick &)> cb)
        {
            tickCallback = cb;
        }

    private:
        void GenerateTicksForAll()
        {
            std::lock_guard<std::mutex> lock(feedMutex);

            for (auto &[symbol, px] : lastPrice)
            {
                GenerateOne(symbol);
            }
        }

        void GenerateOne(const std::string &symbol)
        {
            double px = lastPrice[symbol];
            double bid = lastBid[symbol];
            double ask = lastAsk[symbol];
            double vol = lastVolume[symbol];

            double newPx = priceModel.Next(px);

            if (config.SpikesEnabled() && RandomInt(0, 100) > 96)
                newPx = priceModel.Spike(newPx);

            if (config.DropsEnabled() && RandomInt(0, 100) > 96)
                newPx = priceModel.Drop(newPx);

            double newBid = newPx - 0.15;
            double newAsk = newPx + 0.15;

            double newVolume = config.VolumeBurstsEnabled() && RandomInt(0, 100) > 92
                                   ? priceModel.Volume()
                                   : priceModel.Volume() / 2.0;

            lastPrice[symbol] = newPx;
            lastBid[symbol] = newBid;
            lastAsk[symbol] = newAsk;
            lastVolume[symbol] = newVolume;

            MarketTick tick(
                symbol,
                newPx,
                newBid,
                newAsk,
                newVolume,
                CurrentTimestamp());

            history[symbol].push_back(tick);

            if (tickCallback)
                tickCallback(tick);
        }

        static int RandomInt(int a, int b)
        {
            static thread_local std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<int> dist(a, b);
            return dist(rng);
        }

        static std::string CurrentTimestamp()
        {
            auto now = std::chrono::system_clock::now();
            auto t = std::chrono::system_clock::to_time_t(now);

            std::ostringstream oss;
            oss << std::put_time(std::localtime(&t), "%Y-%m-%d %H:%M:%S");
            return oss.str();
        }

    public:
        // =======================================================================
        //        ********** PATCH: GetHistory returns MarketDataPoint **********
        // =======================================================================

        std::vector<MarketDataPoint> GetHistory(const std::string &symbol, int n) const
        {
            std::vector<MarketDataPoint> out;

            auto it = history.find(symbol);
            if (it == history.end())
                return out;

            const auto &vec = it->second;
            int count = std::min<int>(n, vec.size());

            out.reserve(count);

            for (int i = vec.size() - count; i < (int)vec.size(); ++i)
            {
                const auto &t = vec[i];
                out.emplace_back(
                    t.symbol,
                    t.lastPrice,
                    t.bid,
                    t.ask,
                    t.volume,
                    t.timestamp);
            }

            return out;
        }
    };

} // namespace Trading

#endif // DATAFEED_H
