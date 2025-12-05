#include "BinanceWS.h"
#include <nlohmann/json.hpp>
#include <iostream>

using json = nlohmann::json;
using namespace Trading;

BinanceWS::BinanceWS()
{
    WSADATA w;
    WSAStartup(MAKEWORD(2, 2), &w);
}

BinanceWS::~BinanceWS()
{
    Disconnect();
    WSACleanup();
}

bool BinanceWS::ConnectKline(const std::string &symbol,
                             const std::string &interval)
{
    Disconnect();

    const char *host = "stream.binance.com";
    int port = 9443;

    struct hostent *he = gethostbyname(host);
    if (!he)
        return false;

    sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET)
        return false;

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    memcpy(&addr.sin_addr, he->h_addr, he->h_length);

    if (connect(sock, (sockaddr *)&addr, sizeof(addr)) == SOCKET_ERROR)
        return false;

    std::string req =
        "GET /ws/" + symbol + "@kline_" + interval + " HTTP/1.1\r\n"
                                                     "Host: stream.binance.com:9443\r\n"
                                                     "Upgrade: websocket\r\n"
                                                     "Connection: Upgrade\r\n"
                                                     "Sec-WebSocket-Key: x3JJHMbDL1EzLkh9GBhXDw==\r\n"
                                                     "Sec-WebSocket-Version: 13\r\n\r\n";

    send(sock, req.c_str(), req.size(), 0);

    char buf[2048];
    recv(sock, buf, sizeof(buf), 0);

    running = true;
    worker = std::thread(&BinanceWS::ReaderThread, this);
    return true;
}

void BinanceWS::Disconnect()
{
    if (!running)
        return;

    running = false;

    if (sock != INVALID_SOCKET)
    {
        closesocket(sock);
        sock = INVALID_SOCKET;
    }

    if (worker.joinable())
        worker.join();
}

bool BinanceWS::Send(const std::string &msg)
{
    if (sock == INVALID_SOCKET)
        return false;

    return send(sock, msg.c_str(), msg.size(), 0) > 0;
}

void BinanceWS::SetOnKline(std::function<void(const WSKline &)> fn)
{
    klineCallback = fn;
}

void BinanceWS::SetOnPrice(std::function<void(const WSPrice &)> fn)
{
    priceCallback = fn;
}

void BinanceWS::ReaderThread()
{
    std::vector<unsigned char> buf(8192);

    while (running)
    {
        int n = recv(sock, (char *)buf.data(), buf.size(), 0);
        if (n <= 0)
            break;

        if (n < 2)
            continue;

        int opcode = buf[0] & 0x0F;
        bool masked = buf[1] & 0x80;
        size_t len = buf[1] & 0x7F;

        size_t index = 2;

        if (len == 126)
        {
            if (n < 4)
                continue;
            len = (buf[2] << 8) | buf[3];
            index = 4;
        }
        else if (len == 127)
        {

            continue;
        }

        unsigned char mask[4] = {0};
        if (masked)
        {
            if (n < index + 4)
                continue;
            mask[0] = buf[index + 0];
            mask[1] = buf[index + 1];
            mask[2] = buf[index + 2];
            mask[3] = buf[index + 3];
            index += 4;
        }

        if (n < index + len)
            continue;

        std::string payload;
        payload.resize(len);

        for (size_t i = 0; i < len; i++)
        {
            unsigned char b = buf[index + i];
            if (masked)
                b ^= mask[i % 4];
            payload[i] = (char)b;
        }

        try
        {
            json j = json::parse(payload);

            if (j.contains("k"))
            {
                auto &k = j["k"];
                WSKline kl{};

                kl.open = std::stod(k["o"].get<std::string>());
                kl.high = std::stod(k["h"].get<std::string>());
                kl.low = std::stod(k["l"].get<std::string>());
                kl.close = std::stod(k["c"].get<std::string>());
                kl.volume = std::stod(k["v"].get<std::string>());
                kl.isClosed = k["x"].get<bool>();
                kl.closeTimeMs = k["T"].get<long long>();

                if (klineCallback)
                    klineCallback(kl);
            }

            if (j.contains("p"))
            {
                WSPrice p{};
                p.price = std::stod(j["p"].get<std::string>());
                p.timeMs = j["E"].get<long long>();

                if (priceCallback)
                    priceCallback(p);
            }
        }
        catch (...)
        {
            continue;
        }
    }
}