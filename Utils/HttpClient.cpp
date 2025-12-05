#include "HttpClient.h"
#include "Logger.h"

#include <sstream>
#include <stdexcept>

namespace Trading
{

    // ========================================================================
    //                   CALLBACK ДЛЯ ЗАПИСУ ВІДПОВІДІ У std::string
    // ========================================================================
    size_t HttpClient::WriteCallback(void *contents, size_t size, size_t nmemb, void *userp)
    {
        size_t totalSize = size * nmemb;
        std::string *buffer = static_cast<std::string *>(userp);
        buffer->append(static_cast<char *>(contents), totalSize);
        return totalSize;
    }

    // ========================================================================
    //                               CTOR / DTOR
    // ========================================================================
    HttpClient::HttpClient()
        : curl(nullptr),
          lastHeaders(nullptr)
    {
        curl_global_init(CURL_GLOBAL_DEFAULT);
        curl = curl_easy_init();
    }

    HttpClient::~HttpClient()
    {
        if (curl)
        {
            curl_easy_cleanup(curl);
            curl = nullptr;
        }

        ClearHeaders();
        curl_global_cleanup();
    }

    // ========================================================================
    //                         НАЛАШТУВАННЯ СПІЛЬНИХ ОПЦІЙ
    // ========================================================================
    void HttpClient::ApplyCommonOptions(
        std::string &responseBuffer,
        const std::vector<std::string> &headers,
        long timeoutMs)
    {
        // Куди писати відповідь
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, HttpClient::WriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseBuffer);

        // Безпечний HTTPS (не відключаємо перевірку)
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        // Таймаут
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeoutMs);

        // Заголовки
        ClearHeaders();
        for (const auto &h : headers)
        {
            lastHeaders = curl_slist_append(lastHeaders, h.c_str());
        }

        if (lastHeaders)
        {
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, lastHeaders);
        }
    }

    void HttpClient::ClearHeaders()
    {
        if (lastHeaders)
        {
            curl_slist_free_all(lastHeaders);
            lastHeaders = nullptr;
        }
    }

    // ========================================================================
    //                                   GET
    // ========================================================================
    HttpResponse HttpClient::Get(
        const std::string &url,
        const std::vector<std::string> &headers,
        long timeoutMs)
    {
        Logger log("HTTP");
        HttpResponse resp;

        if (!curl)
        {
            log.Error("curl_easy_init() failed");
            resp.ok = false;
            return resp;
        }

        std::string buffer;

        curl_easy_reset(curl);
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);

        ApplyCommonOptions(buffer, headers, timeoutMs);

        CURLcode code = curl_easy_perform(curl);

        long httpCode = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

        resp.statusCode = httpCode;
        resp.body = buffer;
        resp.ok = (code == CURLE_OK);

        if (code != CURLE_OK)
        {
            log.Error("GET error: " + std::string(curl_easy_strerror(code)));
        }
        else
        {
            log.Debug("GET " + url + " -> HTTP " + std::to_string(httpCode));
        }

        return resp;
    }

    // ========================================================================
    //                                   POST
    // ========================================================================
    HttpResponse HttpClient::Post(
        const std::string &url,
        const std::string &body,
        const std::vector<std::string> &headers,
        long timeoutMs)
    {
        Logger log("HTTP");
        HttpResponse resp;

        if (!curl)
        {
            log.Error("curl_easy_init() failed");
            resp.ok = false;
            return resp;
        }

        std::string buffer;

        curl_easy_reset(curl);
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));

        ApplyCommonOptions(buffer, headers, timeoutMs);

        CURLcode code = curl_easy_perform(curl);

        long httpCode = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

        resp.statusCode = httpCode;
        resp.body = buffer;
        resp.ok = (code == CURLE_OK);

        if (code != CURLE_OK)
        {
            log.Error("POST error: " + std::string(curl_easy_strerror(code)));
        }
        else
        {
            log.Debug("POST " + url + " -> HTTP " + std::to_string(httpCode));
        }

        return resp;
    }

} // namespace Trading