#ifndef BINANCE_WS_H
#define BINANCE_WS_H

#include <string>
#include <functional>
#include <thread>
#include <atomic>

#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

namespace Trading
{
    struct WSKline
    {
        double open = 0.0;
        double high = 0.0;
        double low = 0.0;
        double close = 0.0;
        double volume = 0.0;
        bool isClosed = false;
        long long closeTimeMs = 0;
    };

    struct WSPrice
    {
        double price = 0.0;
        long long timeMs = 0;
    };

    class BinanceWS
    {
    public:
        BinanceWS();
        ~BinanceWS();

        bool ConnectKline(const std::string &symbol, const std::string &interval);
        void Disconnect();
        bool Send(const std::string &msg);

        void SetOnKline(std::function<void(const WSKline &)> fn);
        void SetOnPrice(std::function<void(const WSPrice &)> fn);

    private:
        void ReaderThread();

    private:
        SOCKET sock = INVALID_SOCKET;
        std::thread worker;
        std::atomic<bool> running = false;

        std::function<void(const WSKline &)> klineCallback;
        std::function<void(const WSPrice &)> priceCallback;
    };
}

#endif
