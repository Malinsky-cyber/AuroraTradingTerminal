#ifndef ORDER_H
#define ORDER_H

#include <string>
#include <iostream>
#include <vector>
#include <algorithm>
#include <map>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <cmath>

namespace Trading
{

    // ============================================================================
    //                              ENUMS
    // ============================================================================

    enum class OrderSide
    {
        Buy,
        Sell
    };

    enum class OrderStatus
    {
        New,
        Accepted,
        Rejected,
        Filled,
        Canceled,
        PartiallyFilled
    };

    // ============================================================================
    //                              CLASS Order
    // ============================================================================

    class Order
    {
    private:
        int id;
        std::string symbol;
        double quantity;
        double price;
        OrderSide side;
        OrderStatus status;
        std::string creationTime;
        std::string comment;
        int priority;
        std::string clientId;

    public:
        Order()
            : id(0),
              symbol(""),
              quantity(0.0),
              price(0.0),
              side(OrderSide::Buy),
              status(OrderStatus::New),
              creationTime(""),
              comment(""),
              priority(0),
              clientId("")
        {
        }

        Order(int id,
              const std::string &symbol,
              double quantity,
              double price,
              OrderSide side)
            : id(id),
              symbol(symbol),
              quantity(quantity),
              price(price),
              side(side),
              status(OrderStatus::New),
              creationTime(""),
              comment(""),
              priority(0),
              clientId("")
        {
        }

        // ------------------------------- GETTERS --------------------------------
        int GetId() const { return id; }
        const std::string &GetSymbol() const { return symbol; }
        double GetQuantity() const { return quantity; }
        double GetPrice() const { return price; }

        OrderSide GetSide() const { return side; }

        // 🔥 ДОДАНИЙ МЕТОД (тільки це ти й просив)
        OrderSide GetSideEnum() const { return side; }

        OrderStatus GetStatus() const { return status; }
        const std::string &GetCreationTime() const { return creationTime; }
        const std::string &GetComment() const { return comment; }
        int GetPriority() const { return priority; }
        const std::string &GetClientId() const { return clientId; }

        // ------------------------------- SETTERS --------------------------------
        void SetCreationTime(const std::string &time)
        {
            creationTime = time;
        }

        void SetComment(const std::string &c)
        {
            comment = c;
        }

        void SetPriority(int p)
        {
            priority = p;
        }

        void SetClientId(const std::string &idStr)
        {
            clientId = idStr;
        }

        void SetPrice(double v) { price = v; }
        void SetQuantity(double v) { quantity = v; }

        // ------------------------------- STATUS ---------------------------------
        void MarkAccepted() { status = OrderStatus::Accepted; }
        void MarkRejected() { status = OrderStatus::Rejected; }
        void MarkFilled() { status = OrderStatus::Filled; }
        void MarkCanceled() { status = OrderStatus::Canceled; }
        void MarkPartiallyFilled() { status = OrderStatus::PartiallyFilled; }

        // -------------------------- HELPER FUNCTIONS ----------------------------
        static const char *SideToString(OrderSide s)
        {
            return (s == OrderSide::Buy) ? "BUY" : "SELL";
        }

        static const char *StatusToString(OrderStatus st)
        {
            switch (st)
            {
            case OrderStatus::New:
                return "NEW";
            case OrderStatus::Accepted:
                return "ACCEPTED";
            case OrderStatus::Rejected:
                return "REJECTED";
            case OrderStatus::Filled:
                return "FILLED";
            case OrderStatus::Canceled:
                return "CANCELED";
            case OrderStatus::PartiallyFilled:
                return "PARTIALLY_FILLED";
            }
            return "UNKNOWN";
        }

        bool IsActive() const
        {
            return status == OrderStatus::New ||
                   status == OrderStatus::Accepted ||
                   status == OrderStatus::PartiallyFilled;
        }

        double Notional() const
        {
            return quantity * price;
        }

        void Print() const
        {
            std::cout << "[Order] #" << id
                      << " " << SideToString(side)
                      << " " << symbol
                      << " qty=" << quantity
                      << " price=" << price
                      << " status=" << StatusToString(status)
                      << " created=" << creationTime;

            if (!clientId.empty())
                std::cout << " client=" << clientId;

            if (!comment.empty())
                std::cout << " comment=\"" << comment << "\"";

            std::cout << "\n";
        }
    };

    // ============================================================================
    //                          OrderValidator
    // ============================================================================

    class OrderValidator
    {
    public:
        static bool CheckQuantity(double qty)
        {
            return qty != 0.0 && std::fabs(qty) < 1e9;
        }

        static bool CheckPrice(double price)
        {
            return price > 0.0 && price < 1e9;
        }

        static bool CheckSymbol(const std::string &symbol)
        {
            return !symbol.empty() && symbol.size() <= 30;
        }

        static bool Validate(const Order &o, std::string &error)
        {
            if (!CheckSymbol(o.GetSymbol()))
            {
                error = "Invalid symbol";
                return false;
            }
            if (!CheckQuantity(o.GetQuantity()))
            {
                error = "Invalid quantity";
                return false;
            }
            if (!CheckPrice(o.GetPrice()))
            {
                error = "Invalid price";
                return false;
            }
            return true;
        }
    };

    // ============================================================================
    //                          OrderFormatter
    // ============================================================================

    class OrderFormatter
    {
    public:
        static std::string ToCSV(const Order &o)
        {
            std::ostringstream oss;
            oss << o.GetId() << ","
                << o.GetSymbol() << ","
                << o.GetQuantity() << ","
                << o.GetPrice() << ","
                << SideToChar(o.GetSide()) << ","
                << StatusToInt(o.GetStatus()) << ","
                << o.GetCreationTime() << ","
                << o.GetClientId() << ","
                << Escape(o.GetComment());

            return oss.str();
        }

        static Order FromCSV(const std::string &line)
        {
            std::vector<std::string> parts;
            std::string temp;
            std::istringstream iss(line);

            while (std::getline(iss, temp, ','))
                parts.push_back(temp);

            if (parts.size() < 6)
                throw std::runtime_error("Invalid Order CSV");

            int id = std::stoi(parts[0]);
            std::string symbol = parts[1];
            double qty = std::stod(parts[2]);
            double price = std::stod(parts[3]);
            OrderSide side = CharToSide(parts[4].empty() ? 'B' : parts[4][0]);
            OrderStatus status = IntToStatus(std::stoi(parts[5]));

            Order o(id, symbol, qty, price, side);

            if (parts.size() >= 7)
                o.SetCreationTime(parts[6]);
            if (parts.size() >= 8)
                o.SetClientId(parts[7]);
            if (parts.size() >= 9)
                o.SetComment(Unescape(parts[8]));

            switch (status)
            {
            case OrderStatus::New:
                break;
            case OrderStatus::Accepted:
                o.MarkAccepted();
                break;
            case OrderStatus::Rejected:
                o.MarkRejected();
                break;
            case OrderStatus::Filled:
                o.MarkFilled();
                break;
            case OrderStatus::Canceled:
                o.MarkCanceled();
                break;
            case OrderStatus::PartiallyFilled:
                o.MarkPartiallyFilled();
                break;
            }

            return o;
        }

    private:
        static char SideToChar(OrderSide s)
        {
            return (s == OrderSide::Buy) ? 'B' : 'S';
        }

        static OrderSide CharToSide(char c)
        {
            return (c == 'S') ? OrderSide::Sell : OrderSide::Buy;
        }

        static int StatusToInt(OrderStatus st)
        {
            switch (st)
            {
            case OrderStatus::New:
                return 0;
            case OrderStatus::Accepted:
                return 1;
            case OrderStatus::Rejected:
                return 2;
            case OrderStatus::Filled:
                return 3;
            case OrderStatus::Canceled:
                return 4;
            case OrderStatus::PartiallyFilled:
                return 5;
            }
            return -1;
        }

        static OrderStatus IntToStatus(int v)
        {
            switch (v)
            {
            case 0:
                return OrderStatus::New;
            case 1:
                return OrderStatus::Accepted;
            case 2:
                return OrderStatus::Rejected;
            case 3:
                return OrderStatus::Filled;
            case 4:
                return OrderStatus::Canceled;
            case 5:
                return OrderStatus::PartiallyFilled;
            }
            return OrderStatus::New;
        }

        static std::string Escape(const std::string &s)
        {
            std::string out;
            for (char c : s)
            {
                if (c == ';')
                    out += "\\;";
                else if (c == ',')
                    out += "\\,";
                else
                    out += c;
            }
            return out;
        }

        static std::string Unescape(const std::string &s)
        {
            std::string out;
            bool escape = false;
            for (char c : s)
            {
                if (escape)
                {
                    out += c;
                    escape = false;
                }
                else
                {
                    if (c == '\\')
                        escape = true;
                    else
                        out += c;
                }
            }
            return out;
        }
    };

    // ============================================================================
    //                          OrderFactory
    // ============================================================================

    class OrderFactory
    {
    public:
        static Order CreateMarketLike(int id,
                                      const std::string &symbol,
                                      double quantity,
                                      double priceHint,
                                      OrderSide side)
        {
            double p = priceHint;
            if (side == OrderSide::Buy)
                p += 1.0;
            else
                p -= 1.0;

            return Order(id, symbol, quantity, p, side);
        }

        static Order CreateTestBuy(int id, const std::string &symbol)
        {
            return Order(id, symbol, 1.0, 1000.0, OrderSide::Buy);
        }

        static Order CreateTestSell(int id, const std::string &symbol)
        {
            return Order(id, symbol, -1.0, 1000.0, OrderSide::Sell);
        }
    };

    // ============================================================================
    //                          OrderFilter
    // ============================================================================

    class OrderFilter
    {
    public:
        static std::vector<Order> ByStatus(const std::vector<Order> &orders,
                                           OrderStatus status)
        {
            std::vector<Order> out;
            for (const auto &o : orders)
                if (o.GetStatus() == status)
                    out.push_back(o);

            return out;
        }

        static std::vector<Order> Active(const std::vector<Order> &orders)
        {
            std::vector<Order> out;
            for (const auto &o : orders)
                if (o.IsActive())
                    out.push_back(o);

            return out;
        }

        static std::vector<Order> BySymbol(const std::vector<Order> &orders,
                                           const std::string &symbol)
        {
            std::vector<Order> out;
            for (const auto &o : orders)
                if (o.GetSymbol() == symbol)
                    out.push_back(o);

            return out;
        }

        static std::vector<Order> ByClient(const std::vector<Order> &orders,
                                           const std::string &clientId)
        {
            std::vector<Order> out;
            for (const auto &o : orders)
                if (o.GetClientId() == clientId)
                    out.push_back(o);

            return out;
        }
    };

    // ============================================================================
    //                          OrderStatistics
    // ============================================================================

    class OrderStatistics
    {
    public:
        static double TotalNotional(const std::vector<Order> &orders)
        {
            double sum = 0.0;
            for (const auto &o : orders)
                sum += o.Notional();

            return sum;
        }

        static int CountByStatus(const std::vector<Order> &orders,
                                 OrderStatus status)
        {
            int c = 0;
            for (const auto &o : orders)
                if (o.GetStatus() == status)
                    c++;

            return c;
        }

        static std::map<OrderStatus, int> HistogramByStatus(
            const std::vector<Order> &orders)
        {
            std::map<OrderStatus, int> hist;
            for (const auto &o : orders)
                hist[o.GetStatus()]++;

            return hist;
        }
    };

    // ============================================================================
    //                          OrderRepository
    // ============================================================================

    class OrderRepository
    {
    private:
        std::vector<Order> orders;

    public:
        void Add(const Order &o)
        {
            orders.push_back(o);
        }

        bool RemoveById(int id)
        {
            auto it = std::remove_if(
                orders.begin(),
                orders.end(),
                [&](const Order &o)
                { return o.GetId() == id; });

            if (it == orders.end())
                return false;

            orders.erase(it, orders.end());
            return true;
        }

        Order *FindById(int id)
        {
            for (auto &o : orders)
                if (o.GetId() == id)
                    return &o;

            return nullptr;
        }

        std::vector<Order> GetAll() const { return orders; }

        void PrintAll() const
        {
            std::cout << "=== ORDER REPOSITORY ===\n";
            for (const auto &o : orders)
                o.Print();
        }
    };

} // namespace Trading

#endif // ORDER_H
