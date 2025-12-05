#ifndef BINANCE_API_H
#define BINANCE_API_H

#include <string>
#include <vector>

#include "../Utils/Logger.h"
#include "../Utils/HttpClient.h"

namespace Trading
{
    // ----------- Structure Kline -----------
    struct Kline
    {
        long long openTimeMs = 0;
        double open = 0.0;
        double high = 0.0;
        double low = 0.0;
        double close = 0.0;
        double volume = 0.0;
        long long closeTimeMs = 0;
    };

    // ----------- Client for Binance Klines API ----------
    class BinanceAPI
    {
    public:
        explicit BinanceAPI(const std::string &baseUrl = "https://api.binance.com");

        // Lowlevel: стягнути JSON масиву klines
        std::string GetKlinesJson(
            const std::string &symbol,
            const std::string &interval,
            int limit);

        // Розпарсити JSON → вектор Kline
        std::vector<Kline> ParseKlines(const std::string &jsonStr);

        // Високорівневий метод: одразу вектор Kline
        std::vector<Kline> GetKlines(
            const std::string &symbol,
            const std::string &interval,
            int limit);

    private:
        std::string baseUrl;
        Logger logger;
        HttpClient http;
    };

} // namespace Trading

#endif // BINANCE_API_H