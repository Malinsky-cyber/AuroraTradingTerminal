#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <string>
#include <vector>

// Потрібно мати встановлений libcurl (MSYS2: pacman -S mingw-w64-x86_64-curl)
#include <curl/curl.h>

namespace Trading
{
    struct HttpResponse
    {
        long statusCode = 0; // HTTP статус (200, 400, 500...)
        std::string body;    // Тіло відповіді
        bool ok = false;     // true, якщо запит виконався без помилки curl
    };

    class HttpClient
    {
    public:
        HttpClient();
        ~HttpClient();

        // Простий GET
        HttpResponse Get(
            const std::string &url,
            const std::vector<std::string> &headers = {},
            long timeoutMs = 10000);

        // Простий POST (body — будь-який рядок: JSON, form-data, query-string)
        HttpResponse Post(
            const std::string &url,
            const std::string &body,
            const std::vector<std::string> &headers = {},
            long timeoutMs = 10000);

    private:
        CURL *curl;
        curl_slist *lastHeaders; // список останніх заголовків, щоб потім звільнити

        static size_t WriteCallback(void *contents, size_t size, size_t nmemb, void *userp);

        void ApplyCommonOptions(
            std::string &responseBuffer,
            const std::vector<std::string> &headers,
            long timeoutMs);

        void ClearHeaders();
    };

} // namespace Trading

#endif // HTTP_CLIENT_H