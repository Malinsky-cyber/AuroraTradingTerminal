#ifndef TRADE_H
#define TRADE_H

#include <iostream>
#include <string>
#include <sstream> // додано для ToString
#include <iomanip>

namespace Trading
{

    // ============================================================================
    //                                 Trade
    // ============================================================================

    class Trade
    {
    private:
        int id;
        int orderId;
        std::string symbol;
        double quantity;
        double price;
        double fee;
        std::string timestamp;
        std::string venue;
        std::string sideString; // "BUY" або "SELL"

    public:
        Trade()
            : id(0),
              orderId(0),
              symbol(""),
              quantity(0.0),
              price(0.0),
              fee(0.0),
              timestamp(""),
              venue(""),
              sideString("")
        {
        }

        Trade(int id,
              int orderId,
              const std::string &symbol,
              double quantity,
              double price)
            : id(id),
              orderId(orderId),
              symbol(symbol),
              quantity(quantity),
              price(price),
              fee(0.0),
              timestamp(""),
              venue(""),
              sideString(quantity >= 0 ? "BUY" : "SELL")
        {
        }

        // MAIN Constructor
        Trade(int id,
              int orderId,
              const std::string &symbol,
              double quantity,
              double price,
              double fee,
              const std::string &timestamp)
            : id(id),
              orderId(orderId),
              symbol(symbol),
              quantity(quantity),
              price(price),
              fee(fee),
              timestamp(timestamp),
              venue(""),
              sideString(quantity >= 0 ? "BUY" : "SELL")
        {
        }

        // ---------------- GETTERS ----------------
        int GetId() const { return id; }
        int GetOrderId() const { return orderId; }
        const std::string &GetSymbol() const { return symbol; }
        double GetQuantity() const { return quantity; }
        double GetPrice() const { return price; }
        double GetFee() const { return fee; }
        const std::string &GetTimestamp() const { return timestamp; }
        const std::string &GetVenue() const { return venue; }
        const std::string &GetSideString() const { return sideString; }

        // ---------------- SETTERS ----------------
        void SetVenue(const std::string &v) { venue = v; }
        void SetTimestamp(const std::string &t) { timestamp = t; }
        void SetFee(double f) { fee = f; }

        // ---------------- LOGIC ----------------
        double GrossAmount() const
        {
            return quantity * price;
        }

        double NetAmount() const
        {
            return GrossAmount() - fee;
        }

        bool IsBuy() const
        {
            return quantity > 0;
        }

        bool IsSell() const
        {
            return quantity < 0;
        }

        void Print() const
        {
            std::cout << "[Trade] #" << id
                      << " ordId=" << orderId
                      << " " << symbol
                      << " qty=" << quantity
                      << " px=" << price
                      << " fee=" << fee
                      << " net=" << NetAmount()
                      << " ts=" << timestamp;
            if (!venue.empty())
                std::cout << " venue=" << venue;
            std::cout << "\n";
        }

        // ============================================================================
        //                               ToString()
        // ============================================================================
        std::string ToString() const
        {
            std::ostringstream oss;
            oss << "Trade{"
                << "id=" << id
                << ", orderId=" << orderId
                << ", symbol=" << symbol
                << ", qty=" << quantity
                << ", price=" << price
                << ", fee=" << fee
                << ", side=" << sideString
                << ", ts=" << timestamp
                << "}";
            return oss.str();
        }
    };

} // namespace Trading

#endif // TRADE_H
