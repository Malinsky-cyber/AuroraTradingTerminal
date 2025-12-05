#ifndef UTILITIES_H
#define UTILITIES_H

#include <string>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <cctype>
#include <vector>
#include <random>
#include <limits>
#include <cmath>
#include <chrono>
#include <map>
#include <utility>

namespace Trading
{

    class Utilities
    {
    public:
        // ========================================================================
        //                                ЧАС / ДАТА
        // ========================================================================

        static std::string CurrentTimeString()
        {
            std::time_t now = std::time(nullptr);
            std::tm *tmPtr = std::localtime(&now);

            std::ostringstream oss;
            if (tmPtr != nullptr)
                oss << std::put_time(tmPtr, "%Y-%m-%d %H:%M:%S");
            else
                oss << "1970-01-01 00:00:00";

            return oss.str();
        }

        static std::string CurrentDateString()
        {
            std::time_t now = std::time(nullptr);
            std::tm *tmPtr = std::localtime(&now);

            std::ostringstream oss;
            if (tmPtr != nullptr)
                oss << std::put_time(tmPtr, "%Y-%m-%d");
            else
                oss << "1970-01-01";

            return oss.str();
        }

        static long long CurrentTimeMs()
        {
            return std::chrono::duration_cast<std::chrono::milliseconds>(
                       std::chrono::system_clock::now().time_since_epoch())
                .count();
        }

        // ---- ВИПРАВЛЕНЕ: ДЛЯ main.cpp (Now()) ----
        static std::string Now()
        {
            std::time_t t = std::time(nullptr);
            std::tm *tmPtr = std::localtime(&t);

            char buf[32];
            if (tmPtr)
                std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmPtr);
            else
                std::snprintf(buf, sizeof(buf), "1970-01-01 00:00:00");

            return std::string(buf);
        }
        // -------------------------------------------

        // ========================================================================
        //                            РОБОТА З РЯДКАМИ
        // ========================================================================

        static std::string DoubleToString(double value, int precision = 2)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(precision) << value;
            return oss.str();
        }

        static std::string ToUpper(const std::string &s)
        {
            std::string r = s;
            std::transform(
                r.begin(), r.end(), r.begin(),
                [](unsigned char c)
                { return static_cast<char>(std::toupper(c)); });
            return r;
        }

        static std::string ToLower(const std::string &s)
        {
            std::string r = s;
            std::transform(
                r.begin(), r.end(), r.begin(),
                [](unsigned char c)
                { return static_cast<char>(std::tolower(c)); });
            return r;
        }

        static std::string Trim(const std::string &s)
        {
            if (s.empty())
                return s;

            std::size_t start = 0;
            while (start < s.size() &&
                   std::isspace(static_cast<unsigned char>(s[start])))
                ++start;

            if (start == s.size())
                return "";

            std::size_t end = s.size() - 1;
            while (end > start &&
                   std::isspace(static_cast<unsigned char>(s[end])))
                --end;

            return s.substr(start, end - start + 1);
        }

        static std::string RemoveSpaces(const std::string &s)
        {
            std::string r;
            r.reserve(s.size());
            for (char c : s)
            {
                if (!std::isspace(static_cast<unsigned char>(c)))
                    r.push_back(c);
            }
            return r;
        }

        static std::vector<std::string> Split(const std::string &s, char delimiter)
        {
            std::vector<std::string> result;
            std::string current;
            std::istringstream iss(s);

            while (std::getline(iss, current, delimiter))
                result.push_back(current);

            return result;
        }

        static std::string JoinStrings(const std::vector<std::string> &parts,
                                       const std::string &sep)
        {
            std::ostringstream oss;
            for (std::size_t i = 0; i < parts.size(); ++i)
            {
                if (i > 0)
                    oss << sep;
                oss << parts[i];
            }
            return oss.str();
        }

        static std::string EscapeQuotes(const std::string &s)
        {
            std::string out;
            out.reserve(s.size());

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

        // ========================================================================
        //                     КОНВЕРТАЦІЯ ТА ПЕРЕВІРКА ЧИСЕЛ
        // ========================================================================

        static bool TryParseDouble(const std::string &s, double &out)
        {
            std::istringstream iss(s);
            double value;
            iss >> value;

            if (!iss.fail() && iss.eof())
            {
                out = value;
                return true;
            }
            return false;
        }

        static bool TryParseInt(const std::string &s, int &out)
        {
            std::istringstream iss(s);
            int value;
            iss >> value;

            if (!iss.fail() && iss.eof())
            {
                out = value;
                return true;
            }
            return false;
        }

        static bool IsNumber(const std::string &s)
        {
            if (s.empty())
                return false;

            bool hasDigit = false, hasDot = false;
            std::size_t i = 0;

            if (s[0] == '+' || s[0] == '-')
                i = 1;

            for (; i < s.size(); ++i)
            {
                char c = s[i];

                if (std::isdigit((unsigned char)c))
                {
                    hasDigit = true;
                    continue;
                }

                if (c == '.' && !hasDot)
                {
                    hasDot = true;
                    continue;
                }

                return false;
            }

            return hasDigit;
        }

        template <typename T>
        static T Clamp(T value, T minVal, T maxVal)
        {
            if (value < minVal)
                return minVal;
            if (value > maxVal)
                return maxVal;
            return value;
        }

        static double Normalize(double value, double minVal, double maxVal)
        {
            if (maxVal <= minVal)
                return 0.0;
            return (value - minVal) / (maxVal - minVal);
        }

        // ========================================================================
        //                          ВИПАДКОВІ ЧИСЛА
        // ========================================================================

        static std::mt19937 &RandomEngine()
        {
            static std::mt19937 engine(
                static_cast<unsigned int>(
                    std::chrono::steady_clock::now().time_since_epoch().count()));
            return engine;
        }

        static int RandomInt(int minVal, int maxVal)
        {
            std::uniform_int_distribution<int> dist(minVal, maxVal);
            return dist(RandomEngine());
        }

        static double RandomDouble(double minVal, double maxVal)
        {
            std::uniform_real_distribution<double> dist(minVal, maxVal);
            return dist(RandomEngine());
        }

        static double RandomNormal(double mean, double stddev)
        {
            std::normal_distribution<double> dist(mean, stddev);
            return dist(RandomEngine());
        }

        // ========================================================================
        //                        ПРОСТА СТАТИСТИКА
        // ========================================================================

        static double Sum(const std::vector<double> &data)
        {
            double s = 0;
            for (double x : data)
                s += x;
            return s;
        }

        static double Mean(const std::vector<double> &data)
        {
            if (data.empty())
                return 0.0;
            return Sum(data) / data.size();
        }

        static double Variance(const std::vector<double> &data)
        {
            if (data.size() < 2)
                return 0.0;

            double m = Mean(data);
            double s = 0;

            for (double x : data)
            {
                double d = x - m;
                s += d * d;
            }

            return s / data.size();
        }

        static double StdDev(const std::vector<double> &data)
        {
            return std::sqrt(Variance(data));
        }

        static double Min(const std::vector<double> &data)
        {
            if (data.empty())
                return std::numeric_limits<double>::quiet_NaN();

            double m = data.front();
            for (double x : data)
                if (x < m)
                    m = x;

            return m;
        }

        static double Max(const std::vector<double> &data)
        {
            if (data.empty())
                return std::numeric_limits<double>::quiet_NaN();

            double m = data.front();
            for (double x : data)
                if (x > m)
                    m = x;

            return m;
        }

        static double MovingAverage(const std::vector<double> &data, int period)
        {
            if (period <= 0 || data.size() < (size_t)period)
                return 0.0;

            double s = 0;
            for (int i = 0; i < period; ++i)
                s += data[data.size() - 1 - i];

            return s / period;
        }

        // ========================================================================
        //                        ВЕКТОРИ ТА МАПИ
        // ========================================================================

        template <typename T>
        static bool Contains(const std::vector<T> &vec, const T &value)
        {
            return std::find(vec.begin(), vec.end(), value) != vec.end();
        }

        template <typename T>
        static std::vector<T> Unique(const std::vector<T> &vec)
        {
            std::vector<T> r = vec;
            std::sort(r.begin(), r.end());
            r.erase(std::unique(r.begin(), r.end()), r.end());
            return r;
        }

        template <typename T>
        static void Append(std::vector<T> &dst, const std::vector<T> &src)
        {
            dst.insert(dst.end(), src.begin(), src.end());
        }

        template <typename K, typename V>
        static std::vector<K> Keys(const std::map<K, V> &m)
        {
            std::vector<K> ks;
            ks.reserve(m.size());
            for (const auto &p : m)
                ks.push_back(p.first);
            return ks;
        }

        template <typename K, typename V>
        static std::vector<V> Values(const std::map<K, V> &m)
        {
            std::vector<V> vs;
            vs.reserve(m.size());
            for (const auto &p : m)
                vs.push_back(p.second);
            return vs;
        }

        template <typename K, typename V>
        static std::string KeyValueToString(const K &key, const V &value)
        {
            std::ostringstream oss;
            oss << key << "=" << value;
            return oss.str();
        }

        // ========================================================================
        //                        ДРІБНІ КОРИСНІ РЕЧІ
        // ========================================================================

        template <typename T>
        static bool InRange(T value, T minVal, T maxVal)
        {
            return value >= minVal && value <= maxVal;
        }

        static double Lerp(double a, double b, double t)
        {
            return a + (b - a) * t;
        }

        static double InverseLerp(double a, double b, double value)
        {
            if (b == a)
                return 0.0;
            return (value - a) / (b - a);
        }

        static double Remap(double value,
                            double inMin, double inMax,
                            double outMin, double outMax)
        {
            double t = InverseLerp(inMin, inMax, value);
            return Lerp(outMin, outMax, t);
        }
    };

} // namespace Trading

#endif // UTILITIES_H