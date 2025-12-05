#ifndef LOGGER_H
#define LOGGER_H

#include <string>
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <mutex>
#include <map>
#include <memory>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <thread>

namespace Trading
{

    // ============================================================================
    //                          ENUMS & BASIC UTILITIES
    // ============================================================================

    enum class LogLevel
    {
        Debug,
        Info,
        Warning,
        Error,
        Critical,
    };

    class TimeUtils
    {
    public:
        static std::string Now()
        {
            auto now = std::chrono::system_clock::now();
            auto time = std::chrono::system_clock::to_time_t(now);
            std::tm *ptm = std::localtime(&time);

            std::ostringstream oss;
            oss << std::put_time(ptm, "%Y-%m-%d %H:%M:%S");
            return oss.str();
        }

        static long long NowMs()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::system_clock::now().time_since_epoch())
                .count();
        }
    };

    class StringUtils
    {
    public:
        static std::string Trim(const std::string &s)
        {
            size_t begin = 0;
            while (begin < s.size() && std::isspace(s[begin]))
                begin++;
            size_t end = s.size();
            while (end > begin && std::isspace(s[end - 1]))
                end--;
            return s.substr(begin, end - begin);
        }

        static std::string ToUpper(std::string s)
        {
            std::transform(s.begin(), s.end(), s.begin(),
                           [](unsigned char c)
                           { return std::toupper(c); });
            return s;
        }
    };

    // ============================================================================
    //                              FORMATTER
    // ============================================================================

    class LoggerFormatter
    {
    public:
        static std::string LevelToString(LogLevel lvl)
        {
            switch (lvl)
            {
            case LogLevel::Debug:
                return "DEBUG";
            case LogLevel::Info:
                return "INFO";
            case LogLevel::Warning:
                return "WARN";
            case LogLevel::Error:
                return "ERROR";
            case LogLevel::Critical:
                return "CRITICAL";
            }
            return "UNKNOWN";
        }

        static std::string Format(LogLevel lvl, const std::string &msg)
        {
            std::ostringstream oss;
            oss << "[" << TimeUtils::Now() << "] ";
            oss << "[" << LevelToString(lvl) << "] ";
            oss << msg;
            return oss.str();
        }

        static std::string FormatJson(LogLevel lvl, const std::string &msg)
        {
            std::ostringstream oss;
            oss << "{";
            oss << "\"timestamp\": \"" << TimeUtils::Now() << "\",";
            oss << "\"level\": \"" << LevelToString(lvl) << "\",";
            oss << "\"message\": \"" << EscapeJson(msg) << "\"";
            oss << "}";
            return oss.str();
        }

    private:
        static std::string EscapeJson(const std::string &s)
        {
            std::string out;
            for (char c : s)
            {
                if (c == '"')
                    out += "\\\"";
                else if (c == '\\')
                    out += "\\\\";
                else
                    out += c;
            }
            return out;
        }
    };

    // ============================================================================
    //                                LOG WRITERS
    // ============================================================================

    class ConsoleWriter
    {
    public:
        void Write(const std::string &msg)
        {
            std::cout << msg << "\n";
        }
    };

    class FileWriter
    {
    private:
        std::string file;
        std::mutex mtx;

    public:
        FileWriter(const std::string &path) : file(path) {}

        void Write(const std::string &msg)
        {
            std::lock_guard<std::mutex> lock(mtx);
            std::ofstream f(file, std::ios::app);
            if (f.is_open())
            {
                f << msg << "\n";
            }
        }
    };

    class MemoryWriter
    {
    private:
        std::vector<std::string> buffer;

    public:
        void Write(const std::string &msg)
        {
            buffer.push_back(msg);
        }

        void PrintAll() const
        {
            for (auto &s : buffer)
                std::cout << s << "\n";
        }

        const std::vector<std::string> &Get() const
        {
            return buffer;
        }
    };

    class AsyncFileWriter
    {
    private:
        std::string file;
        std::mutex mtx;
        bool running = true;
        std::vector<std::string> queue;
        std::thread worker;

    public:
        AsyncFileWriter(const std::string &path) : file(path)
        {
            worker = std::thread([this]
                                 {
            while (running) {
                Flush();
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            } });
        }

        ~AsyncFileWriter()
        {
            running = false;
            if (worker.joinable())
                worker.join();
            Flush();
        }

        void Write(const std::string &msg)
        {
            std::lock_guard<std::mutex> lock(mtx);
            queue.push_back(msg);
        }

    private:
        void Flush()
        {
            std::lock_guard<std::mutex> lock(mtx);
            if (queue.empty())
                return;

            std::ofstream f(file, std::ios::app);
            for (auto &s : queue)
                f << s << "\n";

            queue.clear();
        }
    };

    // ============================================================================
    //                           MULTI-LOGGER PIPELINE
    // ============================================================================

    class MultiLogger
    {
    private:
        ConsoleWriter console;
        MemoryWriter memory;
        std::vector<std::shared_ptr<FileWriter>> files;
        std::vector<std::shared_ptr<AsyncFileWriter>> asyncFiles;

    public:
        void AddFile(const std::string &path)
        {
            files.push_back(std::make_shared<FileWriter>(path));
        }

        void AddAsyncFile(const std::string &path)
        {
            asyncFiles.push_back(std::make_shared<AsyncFileWriter>(path));
        }

        void Write(const std::string &msg)
        {
            console.Write(msg);
            memory.Write(msg);

            for (auto &f : files)
                f->Write(msg);
            for (auto &af : asyncFiles)
                af->Write(msg);
        }

        const MemoryWriter &GetMemory() const
        {
            return memory;
        }
    };

    // ============================================================================
    //                            LOGGER MAIN CLASS
    // ============================================================================

    class Logger
    {
    private:
        static inline MultiLogger out;
        static inline bool debugEnabled = true;
        static inline bool jsonMode = false;

    public:
        // =====================================================================
        //         ✔ ДОДАНО ДЛЯ ВИПРАВЛЕННЯ Logger log("LIVE")
        // =====================================================================
        Logger(const std::string &prefix)
        {
            // НІЧОГО НЕ РОБИМО.
            // Конструктор існує тільки для сумісності з main.cpp.
        }

        // Дефолтний конструктор (потрібен для static-викликів)
        Logger() = default;

        static void EnableDebug(bool en) { debugEnabled = en; }
        static void EnableJson(bool en) { jsonMode = en; }

        static void AddFile(const std::string &p) { out.AddFile(p); }
        static void AddAsync(const std::string &p) { out.AddAsyncFile(p); }

        static void Log(LogLevel lvl, const std::string &msg)
        {
            if (lvl == LogLevel::Debug && !debugEnabled)
                return;

            std::string formatted = jsonMode ? LoggerFormatter::FormatJson(lvl, msg)
                                             : LoggerFormatter::Format(lvl, msg);

            out.Write(formatted);
        }

        static void Debug(const std::string &m) { Log(LogLevel::Debug, m); }
        static void Info(const std::string &m) { Log(LogLevel::Info, m); }
        static void Warn(const std::string &m) { Log(LogLevel::Warning, m); }
        static void Error(const std::string &m) { Log(LogLevel::Error, m); }
        static void Critical(const std::string &m) { Log(LogLevel::Critical, m); }

        static void DumpMemory()
        {
            out.GetMemory().PrintAll();
        }
    };

    // ============================================================================
    //                           ADVANCED LOG FILTERS
    // ============================================================================

    class LogFilter
    {
    public:
        virtual bool Pass(const std::string &msg) const = 0;
        virtual ~LogFilter() = default;
    };

    class ContainsFilter : public LogFilter
    {
    private:
        std::string text;

    public:
        ContainsFilter(std::string t) : text(std::move(t)) {}

        bool Pass(const std::string &msg) const override
        {
            return msg.find(text) != std::string::npos;
        }
    };

    class LevelFilter : public LogFilter
    {
    private:
        LogLevel minLevel;

    public:
        LevelFilter(LogLevel lvl) : minLevel(lvl) {}

        bool Pass(const std::string &msg) const override
        {
            if (minLevel == LogLevel::Debug)
                return true;
            if (minLevel == LogLevel::Info && msg.find("DEBUG") == std::string::npos)
                return true;
            if (minLevel == LogLevel::Warning && msg.find("WARN") != std::string::npos)
                return true;
            if (minLevel == LogLevel::Error && msg.find("ERROR") != std::string::npos)
                return true;
            return false;
        }
    };

    // ============================================================================
    //                        FILTERED LOGGER (PIPELINE)
    // ============================================================================

    class FilteredLogger
    {
    private:
        std::vector<std::shared_ptr<LogFilter>> filters;

    public:
        void AddFilter(std::shared_ptr<LogFilter> f)
        {
            filters.push_back(f);
        }

        void Log(const std::string &msg)
        {
            for (auto &f : filters)
                if (!f->Pass(msg))
                    return; // блокуємо запис

            std::cout << msg << "\n";
        }
    };

} // namespace Trading

#endif // LOGGER_H