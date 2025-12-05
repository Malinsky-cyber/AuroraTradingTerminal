#ifndef MARKETDATAPOINT_H
#define MARKETDATAPOINT_H

#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <map>
#include <chrono>
#include <sstream>
#include <random>
#include <stdexcept>
#include <iomanip>

namespace Trading
{

    // ============================================================================
    //                              MarketDataPoint
    // ============================================================================

    class MarketDataPoint
    {
    private:
        std::string symbol;
        double price;
        double volume;
        double bid;
        double ask;
        std::string timestamp;

        double open = 0.0;
        double high = 0.0;
        double low = 0.0;
        double close = 0.0;

    public:
        MarketDataPoint()
            : symbol(""),
              price(0.0),
              volume(0.0),
              bid(0.0),
              ask(0.0),
              timestamp("")
        {
        }

        MarketDataPoint(const std::string &symbol,
                        double price,
                        double volume,
                        const std::string &timestamp)
            : symbol(symbol),
              price(price),
              volume(volume),
              bid(price - 0.5),
              ask(price + 0.5),
              timestamp(timestamp)
        {
        }

        MarketDataPoint(const std::string &symbol,
                        double price,
                        double volume,
                        double bid,
                        double ask,
                        const std::string &timestamp)
            : symbol(symbol),
              price(price),
              volume(volume),
              bid(bid),
              ask(ask),
              timestamp(timestamp)
        {
        }

        // -------------------------------- GETTERS -------------------------------
        const std::string &GetSymbol() const { return symbol; }
        double GetPrice() const { return price; }
        double GetVolume() const { return volume; }
        double GetBid() const { return bid; }
        double GetAsk() const { return ask; }
        const std::string &GetTimestamp() const { return timestamp; }

        // -------------------------------- SETTERS -------------------------------
        void SetPrice(double v) { price = v; }
        void SetVolume(double v) { volume = v; }
        void SetBid(double v) { bid = v; }
        void SetAsk(double v) { ask = v; }
        void SetTimestamp(const std::string &t) { timestamp = t; }

        // OHLC getters
        double GetOpen() const { return open; }
        double GetHigh() const { return high; }
        double GetLow() const { return low; }
        double GetClose() const { return close; }

        // OHLC setters
        void SetOpen(double v) { open = v; }
        void SetHigh(double v) { high = v; }
        void SetLow(double v) { low = v; }
        void SetClose(double v) { close = v; }

        // -------------------------------- LOGIC --------------------------------
        double Spread() const
        {
            if (bid == 0 || ask == 0)
                return 0.0;
            return ask - bid;
        }

        double MidPrice() const
        {
            if (bid > 0 && ask > 0)
            {
                return (bid + ask) / 2.0;
            }
            return price;
        }

        bool IsValid() const
        {
            return price > 0 && volume >= 0;
        }

        void Print() const
        {
            std::cout << "[MD] " << symbol
                      << " price=" << price
                      << " bid=" << bid
                      << " ask=" << ask
                      << " vol=" << volume
                      << " time=" << timestamp
                      << "\n";
        }
    };

    // ============================================================================
    //                          MarketDataValidator
    // ============================================================================

    class MarketDataValidator
    {
    public:
        static bool CheckPrice(double p)
        {
            return p > 0 && p < 10e9;
        }

        static bool CheckVolume(double v)
        {
            return v >= 0 && v < 1e9;
        }

        static bool CheckBidAsk(double bid, double ask)
        {
            return bid > 0 && ask > 0 && bid < ask;
        }

        static bool Validate(const MarketDataPoint &md, std::string &err)
        {
            if (!CheckPrice(md.GetPrice()))
            {
                err = "Invalid price";
                return false;
            }
            if (!CheckVolume(md.GetVolume()))
            {
                err = "Invalid volume";
                return false;
            }
            if (!CheckBidAsk(md.GetBid(), md.GetAsk()))
            {
                err = "Invalid bid/ask";
                return false;
            }
            return true;
        }
    };

    // ============================================================================
    //                         MarketDataFormatter
    // ============================================================================

    class MarketDataFormatter
    {
    public:
        static std::string ToCSV(const MarketDataPoint &p)
        {
            std::ostringstream oss;
            oss << p.GetSymbol() << ","
                << p.GetPrice() << ","
                << p.GetVolume() << ","
                << p.GetBid() << ","
                << p.GetAsk() << ","
                << p.GetTimestamp();
            return oss.str();
        }

        static MarketDataPoint FromCSV(const std::string &line)
        {
            std::vector<std::string> parts;
            std::string temp;
            std::istringstream iss(line);

            while (std::getline(iss, temp, ','))
            {
                parts.push_back(temp);
            }
            if (parts.size() != 6)
                throw std::runtime_error("Invalid MD CSV");

            return MarketDataPoint(
                parts[0],
                std::stod(parts[1]),
                std::stod(parts[2]),
                std::stod(parts[3]),
                std::stod(parts[4]),
                parts[5]);
        }

        static std::string Pretty(const MarketDataPoint &p)
        {
            std::ostringstream oss;
            oss << "MD(" << p.GetSymbol()
                << " px=" << p.GetPrice()
                << " bid=" << p.GetBid()
                << " ask=" << p.GetAsk()
                << " vol=" << p.GetVolume()
                << ")";
            return oss.str();
        }
    };

    // ============================================================================
    //                          MarketDataNoiseSimulator
    // ============================================================================

    class MarketDataNoiseSimulator
    {
    public:
        static double AddGaussianNoise(double value, double stddev)
        {
            static std::mt19937 rng(std::random_device{}());
            std::normal_distribution<double> dist(0.0, stddev);
            return value + dist(rng);
        }

        static MarketDataPoint Noisy(const MarketDataPoint &p, double sdev)
        {
            MarketDataPoint r = p;
            r.SetPrice(AddGaussianNoise(p.GetPrice(), sdev));
            r.SetBid(AddGaussianNoise(p.GetBid(), sdev / 2));
            r.SetAsk(AddGaussianNoise(p.GetAsk(), sdev / 2));
            return r;
        }
    };

    // ============================================================================
    //                           MarketDataStatistics
    // ============================================================================

    class MarketDataStatistics
    {
    public:
        static double Mean(const std::vector<MarketDataPoint> &data)
        {
            if (data.empty())
                return 0.0;
            double s = 0.0;
            for (const auto &p : data)
                s += p.GetPrice();
            return s / data.size();
        }

        static double Variance(const std::vector<MarketDataPoint> &data)
        {
            if (data.size() < 2)
                return 0.0;
            double mean = Mean(data);
            double s = 0.0;
            for (const auto &p : data)
            {
                double d = p.GetPrice() - mean;
                s += d * d;
            }
            return s / data.size();
        }

        static double StdDev(const std::vector<MarketDataPoint> &data)
        {
            return std::sqrt(Variance(data));
        }

        static double MaxPrice(const std::vector<MarketDataPoint> &data)
        {
            double m = 0;
            for (const auto &p : data)
                m = std::max(m, p.GetPrice());
            return m;
        }

        static double MinPrice(const std::vector<MarketDataPoint> &data)
        {
            if (data.empty())
                return 0.0;
            double m = data.front().GetPrice();
            for (const auto &p : data)
                m = std::min(m, p.GetPrice());
            return m;
        }
    };

    // ============================================================================
    //                           MarketDataRepository
    // ============================================================================

    class MarketDataRepository
    {
    private:
        std::map<std::string, std::vector<MarketDataPoint>> db;

    public:
        void Add(const MarketDataPoint &p)
        {
            db[p.GetSymbol()].push_back(p);
        }

        bool Has(const std::string &symbol) const
        {
            return db.find(symbol) != db.end();
        }

        const std::vector<MarketDataPoint> &Get(const std::string &symbol) const
        {
            auto it = db.find(symbol);
            if (it == db.end())
                throw std::runtime_error("No data for symbol: " + symbol);
            return it->second;
        }

        size_t Count(const std::string &symbol) const
        {
            auto it = db.find(symbol);
            return it == db.end() ? 0 : it->second.size();
        }

        void Print(const std::string &symbol) const
        {
            if (!Has(symbol))
            {
                std::cout << "No market data for " << symbol << "\n";
                return;
            }
            for (const auto &p : db.at(symbol))
            {
                p.Print();
            }
        }
    };

    // ============================================================================
    //                           MarketDataAggregator
    // ============================================================================

    class MarketDataAggregator
    {
    public:
        static MarketDataPoint Aggregate(const std::string &symbol,
                                         const std::vector<MarketDataPoint> &data)
        {
            if (data.empty())
                return MarketDataPoint(symbol, 0.0, 0.0, "UNKNOWN");

            double price = 0.0, vol = 0.0;
            for (const auto &p : data)
            {
                price += p.GetPrice();
                vol += p.GetVolume();
            }
            price /= data.size();

            double bid = data.back().GetBid();
            double ask = data.back().GetAsk();
            std::string time = data.back().GetTimestamp();

            return MarketDataPoint(symbol, price, vol, bid, ask, time);
        }
    };

    // ============================================================================
    //                              MarketDataFactory
    // ============================================================================

    class MarketDataFactory
    {
    public:
        static MarketDataPoint RandomTick(const std::string &symbol)
        {
            static std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<double> px(100.0, 110.0);
            std::uniform_real_distribution<double> vol(0.1, 2.0);

            double price = px(rng);
            double volume = vol(rng);

            return MarketDataPoint(
                symbol,
                price,
                volume,
                price - 0.5,
                price + 0.5,
                CurrentTimestamp());
        }

        static std::string CurrentTimestamp()
        {
            auto now = std::chrono::system_clock::now();
            auto t = std::chrono::system_clock::to_time_t(now);
            std::stringstream ss;
            ss << std::put_time(std::localtime(&t), "%H:%M:%S");
            return ss.str();
        }
    };

    // ============================================================================
    //                         MarketDataComparator
    // ============================================================================

    class MarketDataComparator
    {
    public:
        static bool ByPriceAsc(const MarketDataPoint &a, const MarketDataPoint &b)
        {
            return a.GetPrice() < b.GetPrice();
        }

        static bool ByPriceDesc(const MarketDataPoint &a, const MarketDataPoint &b)
        {
            return a.GetPrice() > b.GetPrice();
        }

        static bool ByVolume(const MarketDataPoint &a, const MarketDataPoint &b)
        {
            return a.GetVolume() > b.GetVolume();
        }

        static bool BySpread(const MarketDataPoint &a, const MarketDataPoint &b)
        {
            return a.Spread() > b.Spread();
        }
    };

} // namespace Trading

#endif // MARKETDATAPOINT_H
