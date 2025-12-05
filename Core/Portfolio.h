#ifndef PORTFOLIO_H
#define PORTFOLIO_H

#include <string>
#include <iostream>
#include <vector>
#include <map>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <sstream>
#include <iomanip>

#include "Trade.h"
#include "MarketDataPoint.h"

namespace Trading
{

    // ============================================================================
    //                              Position
    // ============================================================================

    class Position
    {
    private:
        std::string symbol;
        double quantity;
        double avgPrice;
        double realizedPnL;

    public:
        Position()
            : symbol(""), quantity(0.0), avgPrice(0.0), realizedPnL(0.0)
        {
        }

        Position(const std::string &symbol, double qty, double avg)
            : symbol(symbol), quantity(qty), avgPrice(avg), realizedPnL(0.0)
        {
        }

        const std::string &GetSymbol() const { return symbol; }
        double GetQuantity() const { return quantity; }
        double GetAvgPrice() const { return avgPrice; }
        double GetRealizedPnL() const { return realizedPnL; }

        void AddQuantity(double qty, double price)
        {

            if ((quantity > 0 && qty < 0) || (quantity < 0 && qty > 0))
            {
                double closingQty = std::min(std::fabs(quantity), std::fabs(qty));
                double pnl = closingQty * (avgPrice - price);
                if (quantity < 0)
                    pnl = -pnl; // SELL -> BUY закриття

                realizedPnL += pnl;
            }

            // new avarage price
            double newQty = quantity + qty;
            if (newQty == 0.0)
            {
                quantity = 0.0;
                avgPrice = 0.0;
                return;
            }

            if ((quantity >= 0 && qty >= 0) || (quantity <= 0 && qty <= 0))
            {
                avgPrice = ((avgPrice * std::fabs(quantity)) +
                            (price * std::fabs(qty))) /
                           std::fabs(newQty);
            }

            quantity = newQty;
        }
    };

    // ============================================================================
    //                      PositionCalculator
    // ============================================================================

    class PositionCalculator
    {
    public:
        static Position BuildFromTrades(const std::string &symbol,
                                        const std::vector<Trade> &trades)
        {
            Position pos(symbol, 0.0, 0.0);

            for (const auto &t : trades)
            {
                if (t.GetSymbol() == symbol)
                {
                    pos.AddQuantity(t.GetQuantity(), t.GetPrice());
                }
            }
            return pos;
        }
    };

    // ============================================================================
    //                              Portfolio
    // ============================================================================

    class Portfolio
    {
    private:
        std::map<std::string, Position> positions;

    public:
        Portfolio() = default;

        bool Has(const std::string &symbol) const
        {
            return positions.find(symbol) != positions.end();
        }

        const Position &Get(const std::string &symbol) const
        {
            auto it = positions.find(symbol);
            if (it == positions.end())
                throw std::runtime_error("No position for symbol: " + symbol);
            return it->second;
        }

        void ApplyTrade(const Trade &t)
        {
            if (!Has(t.GetSymbol()))
            {
                positions[t.GetSymbol()] = Position(t.GetSymbol(),
                                                    0.0, t.GetPrice());
            }
            positions[t.GetSymbol()].AddQuantity(t.GetQuantity(), t.GetPrice());
        }

        double TotalRealizedPnL() const
        {
            double sum = 0.0;
            for (const auto &kv : positions)
            {
                sum += kv.second.GetRealizedPnL();
            }
            return sum;
        }

        double MarketValue(const std::vector<MarketDataPoint> &md) const
        {
            double sum = 0.0;
            for (const auto &kv : positions)
            {
                const std::string &sym = kv.first;
                double qty = kv.second.GetQuantity();

                for (const auto &m : md)
                {
                    if (m.GetSymbol() == sym)
                    {
                        sum += qty * m.GetPrice();
                        break;
                    }
                }
            }
            return sum;
        }

        double NetPnL(const std::vector<MarketDataPoint> &md) const
        {
            return MarketValue(md) + TotalRealizedPnL();
        }

        std::map<std::string, Position> GetAll() const
        {
            return positions;
        }

        void Print() const
        {
            std::cout << "=== PORTFOLIO ===\n";
            for (const auto &kv : positions)
            {
                std::cout << kv.first << ": qty=" << kv.second.GetQuantity()
                          << " avg=" << kv.second.GetAvgPrice()
                          << " realizedPnL=" << kv.second.GetRealizedPnL()
                          << "\n";
            }
            std::cout << "=================\n";
        }
    };

    // ============================================================================
    //                       PortfolioValidator
    // ============================================================================

    class PortfolioValidator
    {
    public:
        static bool CheckPosition(const Position &p)
        {
            return !p.GetSymbol().empty() &&
                   std::fabs(p.GetQuantity()) < 1e9 &&
                   p.GetAvgPrice() >= 0.0;
        }

        static bool Validate(const Portfolio &pf)
        {
            auto map = pf.GetAll();
            for (const auto &kv : map)
            {
                if (!CheckPosition(kv.second))
                    return false;
            }
            return true;
        }
    };

    // ============================================================================
    //                          PortfolioPnLCalculator
    // ============================================================================

    class PortfolioPnLCalculator
    {
    public:
        static double Unrealized(const Portfolio &pf,
                                 const std::vector<MarketDataPoint> &md)
        {
            double sum = 0.0;
            for (const auto &kv : pf.GetAll())
            {
                const std::string &symbol = kv.first;
                const Position &pos = kv.second;

                for (const auto &m : md)
                {
                    if (m.GetSymbol() == symbol)
                    {
                        double diff = m.GetPrice() - pos.GetAvgPrice();
                        sum += diff * pos.GetQuantity();
                        break;
                    }
                }
            }
            return sum;
        }

        static double Realized(const Portfolio &pf)
        {
            return pf.TotalRealizedPnL();
        }
    };

    // ============================================================================
    //                        PortfolioRiskManager
    // ============================================================================

    class PortfolioRiskManager
    {
    public:
        static double Exposure(const Portfolio &pf,
                               const std::vector<MarketDataPoint> &md)
        {
            return pf.MarketValue(md);
        }

        static double GrossExposure(const Portfolio &pf,
                                    const std::vector<MarketDataPoint> &md)
        {
            double longExp = 0.0;
            double shortExp = 0.0;

            for (const auto &kv : pf.GetAll())
            {
                double qty = kv.second.GetQuantity();
                for (const auto &m : md)
                {
                    if (m.GetSymbol() == kv.first)
                    {
                        if (qty >= 0)
                            longExp += qty * m.GetPrice();
                        else
                            shortExp += std::fabs(qty * m.GetPrice());
                    }
                }
            }
            return longExp + shortExp;
        }

        static double MaxPositionSize(const Portfolio &pf,
                                      const std::vector<MarketDataPoint> &md)
        {
            double maxSize = 0.0;
            for (const auto &kv : pf.GetAll())
            {
                for (const auto &m : md)
                {
                    if (m.GetSymbol() == kv.first)
                    {
                        double val = std::fabs(kv.second.GetQuantity() * m.GetPrice());
                        maxSize = std::max(maxSize, val);
                    }
                }
            }
            return maxSize;
        }
    };

    // ============================================================================
    //                          PortfolioStatistics
    // ============================================================================

    class PortfolioStatistics
    {
    public:
        static int PositionCount(const Portfolio &pf)
        {
            return pf.GetAll().size();
        }

        static double LongShortRatio(const Portfolio &pf)
        {
            double l = 0.0, s = 0.0;
            for (const auto &kv : pf.GetAll())
            {
                if (kv.second.GetQuantity() >= 0)
                    l++;
                else
                    s++;
            }
            if (s == 0)
                return 99999.0;
            return l / s;
        }

        static double TotalAvgPrice(const Portfolio &pf)
        {
            auto m = pf.GetAll();
            if (m.empty())
                return 0.0;

            double sum = 0.0;
            for (const auto &kv : m)
            {
                sum += kv.second.GetAvgPrice();
            }
            return sum / m.size();
        }
    };

    // ============================================================================
    //                        PortfolioFormatter
    // ============================================================================

    class PortfolioFormatter
    {
    public:
        static std::string ToCSV(const Portfolio &pf)
        {
            std::ostringstream oss;
            for (const auto &kv : pf.GetAll())
            {
                const Position &p = kv.second;
                oss << p.GetSymbol() << ","
                    << p.GetQuantity() << ","
                    << p.GetAvgPrice() << ","
                    << p.GetRealizedPnL() << "\n";
            }
            return oss.str();
        }
    };

    // ============================================================================
    //                        PortfolioRepository
    // ============================================================================

    class PortfolioRepository
    {
    private:
        std::map<std::string, Portfolio> storage;

    public:
        void Save(const std::string &name, const Portfolio &pf)
        {
            storage[name] = pf;
        }

        bool Exists(const std::string &name) const
        {
            return storage.find(name) != storage.end();
        }

        const Portfolio &Load(const std::string &name) const
        {
            auto it = storage.find(name);
            if (it == storage.end())
                throw std::runtime_error("Portfolio not found");
            return it->second;
        }

        void PrintAll() const
        {
            std::cout << "=== PORTFOLIO STORAGE ===\n";
            for (const auto &kv : storage)
            {
                std::cout << "Portfolio: " << kv.first << "\n";
                kv.second.Print();
            }
        }
    };

    // ============================================================================
    //                        PortfolioExposure (per symbol)
    // ============================================================================

    class PortfolioExposure
    {
    public:
        static std::map<std::string, double> BySymbol(
            const Portfolio &pf,
            const std::vector<MarketDataPoint> &md)
        {
            std::map<std::string, double> out;

            for (const auto &kv : pf.GetAll())
            {
                const std::string &sym = kv.first;
                double qty = kv.second.GetQuantity();

                for (const auto &m : md)
                {
                    if (m.GetSymbol() == sym)
                    {
                        out[sym] = qty * m.GetPrice();
                    }
                }
            }
            return out;
        }
    };

    // ============================================================================
    //                        PortfolioRebalancer
    // ============================================================================

    class PortfolioRebalancer
    {
    public:
        static void Rebalance(Portfolio &pf,
                              const std::vector<std::string> &symbols,
                              double targetValue,
                              const std::vector<MarketDataPoint> &md)
        {
            // проста імітація: рівне розподілення
            double portion = targetValue / symbols.size();

            // для прикладу — виставляємо позиції у рівну вартість
            // Реальних ордерів не створюємо — лише модель
            for (const auto &sym : symbols)
            {
                for (const auto &m : md)
                {
                    if (m.GetSymbol() == sym)
                    {
                        double qty = portion / m.GetPrice();
                        Position p(sym, qty, m.GetPrice());
                        // замінюємо позицію
                        Portfolio temp;
                        temp.ApplyTrade(Trade(0, 0, sym, qty, m.GetPrice(), 0, m.GetTimestamp()));
                        // не використовуємо temp напряму, бо AddQuantity в портфелі складніший
                    }
                }
            }
        }
    };

    // ============================================================================
    //                        PortfolioStressTester
    // ============================================================================

    class PortfolioStressTester
    {
    public:
        static double ShockPrice(const Portfolio &pf,
                                 const std::vector<MarketDataPoint> &md,
                                 double shockPercent)
        {
            double val = 0.0;
            for (const auto &kv : pf.GetAll())
            {
                const std::string &sym = kv.first;

                for (const auto &m : md)
                {
                    if (m.GetSymbol() == sym)
                    {
                        double newPx = m.GetPrice() * (1.0 + shockPercent / 100.0);
                        val += newPx * kv.second.GetQuantity();
                    }
                }
            }
            return val;
        }
    };

} // namespace Trading

#endif // PORTFOLIO_H
