#include "BinanceAPI.h"
#include "../Utils/Logger.h"

#include <nlohmann/json.hpp>
#include <sstream>

using json = nlohmann::json;

namespace Trading
{
    // ----------------------------------------------------
    //                Constructor
    // ----------------------------------------------------
    BinanceAPI::BinanceAPI(const std::string &base)
        : baseUrl(base),
          logger("BINANCE_API"),
          http()
    {
    }

    // ----------------------------------------------------
    //        Отримання сирого JSON з Binance
    // ----------------------------------------------------
    std::string BinanceAPI::GetKlinesJson(
        const std::string &symbol,
        const std::string &interval,
        int limit)
    {
        std::string url =
            baseUrl +
            "/api/v3/klines?symbol=" + symbol +
            "&interval=" + interval +
            "&limit=" + std::to_string(limit);

        auto resp = http.Get(url);
        if (!resp.ok || resp.statusCode != 200)
        {
            logger.Error("GetKlinesJson failed, status=" +
                         std::to_string(resp.statusCode));
            return {};
        }

        return resp.body;
    }

    // ----------------------------------------------------
    //   Парсер JSON → std::vector<Kline>
    // ----------------------------------------------------
    std::vector<Kline> BinanceAPI::ParseKlines(const std::string &jsonStr)
    {
        std::vector<Kline> out;

        if (jsonStr.empty())
            return out;

        json j;
        try
        {
            j = json::parse(jsonStr);
        }
        catch (const std::exception &ex)
        {
            logger.Error(std::string("ParseKlines JSON parse error: ") + ex.what());
            return out;
        }

        if (!j.is_array())
            return out;

        for (const auto &row : j)
        {
            try
            {
                if (!row.is_array() || row.size() < 7)
                    continue;

                Kline k;
                // Формат Binance klines:
                k.openTimeMs = row[0].get<long long>();
                k.open = std::stod(row[1].get<std::string>());
                k.high = std::stod(row[2].get<std::string>());
                k.low = std::stod(row[3].get<std::string>());
                k.close = std::stod(row[4].get<std::string>());
                k.volume = std::stod(row[5].get<std::string>());
                k.closeTimeMs = row[6].get<long long>();

                out.push_back(k);
            }
            catch (...)
            {
                // Skip a damaged candle
                continue;
            }
        }

        return out;
    }

    // ----------------------------------------------------
    //  HIGH LEVEL: seize the candle now
    // ----------------------------------------------------
    std::vector<Kline> BinanceAPI::GetKlines(
        const std::string &symbol,
        const std::string &interval,
        int limit)
    {
        std::string json = GetKlinesJson(symbol, interval, limit);
        if (json.empty())
            return {};

        return ParseKlines(json);
    }

} // namespace Trading
