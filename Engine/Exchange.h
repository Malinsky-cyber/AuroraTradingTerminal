#ifndef EXCHANGE_H
#define EXCHANGE_H

#include <string>
#include <vector>
#include <map>
#include <random>
#include <chrono>
#include <thread>
#include <iostream>
#include <optional>
#include <sstream>
#include <iomanip>

#include "../Core/Order.h"
#include "../Core/Trade.h"
#include "../Core/MarketDataPoint.h"
#include "OrderBook.h"

namespace Trading
{

    class ExchangeInfo
    {
    private:
        std::string name;
        std::string country;
        std::string version;
        bool isSimulated;

    public:
        ExchangeInfo(const std::string &name = "DefaultExchange",
                     const std::string &country = "Unknown",
                     const std::string &version = "1.0",
                     bool isSimulated = true)
            : name(name), country(country),
              version(version), isSimulated(isSimulated)
        {
        }

        const std::string &GetName() const { return name; }
        const std::string &GetCountry() const { return country; }
        const std::string &GetVersion() const { return version; }
        bool IsSimulated() const { return isSimulated; }
    };

    class ExchangeConfig
    {
    private:
        double makerFee;
        double takerFee;
        int minLatencyMs;
        int maxLatencyMs;
        bool enableRandomFailures;

    public:
        ExchangeConfig(double makerFee = 0.0002,
                       double takerFee = 0.0004,
                       int minLatency = 3,
                       int maxLatency = 12,
                       bool randomFailures = false)
            : makerFee(makerFee), takerFee(takerFee),
              minLatencyMs(minLatency), maxLatencyMs(maxLatency),
              enableRandomFailures(randomFailures)
        {
        }

        double GetMakerFee() const { return makerFee; }
        double GetTakerFee() const { return takerFee; }
        int GetMinLatency() const { return minLatencyMs; }
        int GetMaxLatency() const { return maxLatencyMs; }
        bool RandomFailuresEnabled() const { return enableRandomFailures; }
    };

    class ExchangeConnection
    {
    private:
        bool connected;
        int reconnectAttempts;

    public:
        ExchangeConnection()
            : connected(false), reconnectAttempts(0)
        {
        }

        bool IsConnected() const { return connected; }

        void Connect()
        {
            connected = true;
            reconnectAttempts = 0;
        }

        void Disconnect()
        {
            connected = false;
        }

        void Reconnect()
        {
            reconnectAttempts++;
            connected = true;
        }

        int GetReconnectAttempts() const { return reconnectAttempts; }
    };

    class ExchangeLatencyModel
    {
    private:
        std::mt19937 rng;
        std::uniform_int_distribution<int> dist;

    public:
        ExchangeLatencyModel(int minMs = 2, int maxMs = 10)
            : rng(std::random_device{}()),
              dist(minMs, maxMs)
        {
        }

        int NextLatencyMs()
        {
            return dist(rng);
        }

        void SleepRandom()
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(NextLatencyMs()));
        }
    };

    class ExchangeFeeModel
    {
    private:
        double maker;
        double taker;

    public:
        ExchangeFeeModel(double makerFee = 0.0002,
                         double takerFee = 0.0004)
            : maker(makerFee), taker(takerFee)
        {
        }

        double Maker(double amount) const { return amount * maker; }
        double Taker(double amount) const { return amount * taker; }
    };

    class ExchangeEventLog
    {
    private:
        std::vector<std::string> events;

    public:
        void AddEvent(const std::string &e)
        {
            events.push_back(e);
        }

        void Print() const
        {
            std::cout << "=== Exchange Log ===\n";
            for (const auto &e : events)
            {
                std::cout << e << "\n";
            }
        }
    };

    class ExchangeOrderRouter
    {
    public:
        static bool Validate(const Order &o, std::string &error)
        {
            if (o.GetSymbol().empty())
            {
                error = "Symbol is empty";
                return false;
            }
            if (o.GetQuantity() == 0.0)
            {
                error = "Quantity cannot be zero";
                return false;
            }
            if (o.GetPrice() < 0.0)
            {
                error = "Price cannot be negative";
                return false;
            }
            return true;
        }
    };

    class Exchange
    {
    private:
        ExchangeInfo info;
        ExchangeConfig config;
        ExchangeConnection connection;
        ExchangeLatencyModel latency;
        ExchangeFeeModel fees;
        ExchangeEventLog log;

        std::map<std::string, OrderBook> orderBooks;

        // status of rink
        double lastPrice = 0.0;
        std::vector<MarketDataPoint> history;

        std::string FormatOrder(const Order &o) const
        {
            std::ostringstream oss;
            oss << "#" << o.GetId()
                << " " << Order::SideToString(o.GetSide())
                << " " << o.GetSymbol()
                << " qty=" << o.GetQuantity()
                << " px=" << o.GetPrice()
                << " status=" << Order::StatusToString(o.GetStatus());
            return oss.str();
        }

    public:
        Exchange(const ExchangeInfo &i = ExchangeInfo(),
                 const ExchangeConfig &cfg = ExchangeConfig())
            : info(i),
              config(cfg),
              connection(),
              latency(cfg.GetMinLatency(), cfg.GetMaxLatency()),
              fees(cfg.GetMakerFee(), cfg.GetTakerFee())
        {
        }

        void Connect()
        {
            connection.Connect();
            log.AddEvent("Connected to exchange: " + info.GetName());
        }

        void Disconnect()
        {
            connection.Disconnect();
            log.AddEvent("Disconnected from exchange.");
        }

        bool IsConnected() const { return connection.IsConnected(); }

        bool HasOrderBook(const std::string &symbol) const
        {
            return orderBooks.find(symbol) != orderBooks.end();
        }

        OrderBook &GetOrderBook(const std::string &symbol)
        {
            if (!HasOrderBook(symbol))
            {
                orderBooks[symbol] = OrderBook();
            }
            return orderBooks[symbol];
        }

        std::vector<Trade> SubmitOrder(const Order &o)
        {
            if (!IsConnected())
            {
                log.AddEvent("SubmitOrder failed: not connected.");
                return {};
            }

            std::string error;
            if (!ExchangeOrderRouter::Validate(o, error))
            {
                log.AddEvent("Order rejected: " + error);
                return {};
            }

            latency.SleepRandom();

            OrderBook &book = GetOrderBook(o.GetSymbol());
            book.AddOrder(o);

            std::vector<Trade> result = book.GetTrades();

            for (auto &t : result)
            {
                double gross = t.GrossAmount();
                double fee = t.IsBuy() ? fees.Taker(gross)
                                       : fees.Maker(gross);
                t.SetFee(fee);
            }

            log.AddEvent("Order executed: " + FormatOrder(o));

            return result;
        }

        MarketDataPoint GetMarketData(const std::string &symbol)
        {
            if (!HasOrderBook(symbol))
            {
                return MarketDataPoint(symbol, 0.0, 0.0, 0.0, 0.0, "NO DATA");
            }
            return GetOrderBook(symbol).BuildSnapshot(symbol, "AUTO");
        }

        // ---- UPDATING datat rink (БЕЗ OrderBook-методів) ----
        void UpdateMarket(const MarketDataPoint &md)
        {
            lastPrice = md.GetPrice();
            history.push_back(md);
        }

        void PrintStatus() const
        {
            std::cout << "Exchange: " << info.GetName() << "\n"
                      << "Country: " << info.GetCountry() << "\n"
                      << "Version: " << info.GetVersion() << "\n"
                      << "Connected: " << (IsConnected() ? "YES" : "NO") << "\n";
        }

        void PrintLogs() const
        {
            log.Print();
        }
    };

} // namespace Trading

#endif // EXCHANGE_H
