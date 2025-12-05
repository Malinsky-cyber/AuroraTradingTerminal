#ifndef PRODUCT_H
#define PRODUCT_H

#include <string>
#include <iostream>
#include <vector>
#include <map>
#include <algorithm>
#include <stdexcept>
#include <sstream>
#include <iomanip>

namespace Trading
{

    // ============================================================================
    //                          БАЗОВИЙ КЛАС PRODUCT
    // ============================================================================

    class Product
    {
    private:
        std::string name;
        std::string sku;
        std::string description;
        int quantity;
        double price;
        char category;
        bool inStock;

    public:
        Product()
            : name(""),
              sku(""),
              description(""),
              quantity(0),
              price(0.0),
              category('U'),
              inStock(false)
        {
        }

        Product(const std::string &name,
                const std::string &sku,
                const std::string &desc,
                int qty,
                double price,
                char cat,
                bool stock)
            : name(name),
              sku(sku),
              description(desc),
              quantity(qty),
              price(price),
              category(cat),
              inStock(stock)
        {
        }

        // ------------------------------ SET/GET -------------------------------
        const std::string &GetName() const { return name; }
        const std::string &GetSku() const { return sku; }
        const std::string &GetDescription() const { return description; }
        int GetQuantity() const { return quantity; }
        double GetPrice() const { return price; }
        char GetCategory() const { return category; }
        bool IsInStock() const { return inStock; }

        void SetName(const std::string &v) { name = v; }
        void SetSku(const std::string &v) { sku = v; }
        void SetDescription(const std::string &v) { description = v; }
        void SetQuantity(int v)
        {
            quantity = v;
            inStock = (v > 0);
        }
        void SetPrice(double v) { price = v; }
        void SetCategory(char v) { category = v; }
        void SetInStock(bool v) { inStock = v; }

        // ------------------------------ LOGIC ---------------------------------
        bool TryReserve(int amount)
        {
            if (amount <= 0)
                return false;
            if (amount > quantity)
                return false;
            quantity -= amount;
            if (quantity == 0)
                inStock = false;
            return true;
        }

        void Restock(int amount)
        {
            if (amount > 0)
            {
                quantity += amount;
                inStock = true;
            }
        }

        double DiscountedPrice(double percent) const
        {
            if (percent < 0.0)
                percent = 0.0;
            if (percent > 100.0)
                percent = 100.0;
            return price * (1.0 - percent / 100.0);
        }

        void Print() const
        {
            std::cout << "=== PRODUCT ===\n";
            std::cout << "Name       : " << name << "\n";
            std::cout << "SKU        : " << sku << "\n";
            std::cout << "Desc       : " << description << "\n";
            std::cout << "Qty        : " << quantity << "\n";
            std::cout << "Price      : " << price << "\n";
            std::cout << "Category   : " << category << "\n";
            std::cout << "In stock   : " << (inStock ? "yes" : "no") << "\n";
        }
    };

    // ============================================================================
    //                          PRODUCT VALIDATOR
    // ============================================================================

    class ProductValidator
    {
    public:
        static bool IsNameValid(const std::string &name)
        {
            return !name.empty() && name.size() <= 100;
        }

        static bool IsSkuValid(const std::string &sku)
        {
            if (sku.empty())
                return false;
            if (sku.size() > 40)
                return false;
            for (char c : sku)
            {
                if (!std::isalnum((unsigned char)c) && c != '-')
                {
                    return false;
                }
            }
            return true;
        }

        static bool IsPriceValid(double price)
        {
            return price >= 0.0 && price < 1e9;
        }

        static bool Validate(const Product &p, std::string &err)
        {
            if (!IsNameValid(p.GetName()))
            {
                err = "Invalid product name";
                return false;
            }
            if (!IsSkuValid(p.GetSku()))
            {
                err = "Invalid SKU";
                return false;
            }
            if (!IsPriceValid(p.GetPrice()))
            {
                err = "Invalid price";
                return false;
            }
            return true;
        }
    };

    // ============================================================================
    //                          PRODUCT SERIALIZER
    // ============================================================================

    class ProductSerializer
    {
    public:
        static std::string ToLine(const Product &p)
        {
            std::ostringstream oss;
            oss << p.GetName() << ";"
                << p.GetSku() << ";"
                << p.GetDescription() << ";"
                << p.GetQuantity() << ";"
                << p.GetPrice() << ";"
                << p.GetCategory() << ";"
                << (p.IsInStock() ? "1" : "0");
            return oss.str();
        }

        static Product FromLine(const std::string &line)
        {
            std::vector<std::string> parts;
            std::string temp;
            std::istringstream iss(line);

            while (std::getline(iss, temp, ';'))
            {
                parts.push_back(temp);
            }

            if (parts.size() != 7)
            {
                throw std::runtime_error("Invalid product line format");
            }

            return Product(
                parts[0],
                parts[1],
                parts[2],
                std::stoi(parts[3]),
                std::stod(parts[4]),
                parts[5][0],
                (parts[6] == "1"));
        }
    };

    // ============================================================================
    //                          PRODUCT INSPECTOR
    // ============================================================================

    class ProductInspector
    {
    public:
        static bool IsLowStock(const Product &p)
        {
            return p.GetQuantity() < 5;
        }

        static bool IsHighValue(const Product &p)
        {
            return p.GetPrice() > 100000.0;
        }

        static bool IsLuxury(const Product &p)
        {
            return p.GetCategory() == 'L';
        }
    };

    // ============================================================================
    //                      PRODUCT PRICE ANALYZER
    // ============================================================================

    class ProductPriceAnalyzer
    {
    public:
        static double ComputeVAT(double price)
        {
            return price * 0.2;
        }

        static double FinalPrice(double price)
        {
            return price + ComputeVAT(price);
        }

        static std::string PriceRange(double p)
        {
            if (p < 1000)
                return "Low range";
            if (p < 10000)
                return "Medium range";
            return "High range";
        }
    };

    // ============================================================================
    //                      PRODUCT MAPPER / FACTORY / BUILDER
    // ============================================================================

    class ProductMapper
    {
    public:
        static Product CopyWithNewPrice(const Product &p, double newPrice)
        {
            Product r = p;
            r.SetPrice(newPrice);
            return r;
        }
    };

    class ProductFactory
    {
    public:
        static Product FromName(const std::string &name)
        {
            return Product(name, "SKU-UNKNOWN", "Auto-generated", 0, 0.0, 'U', false);
        }

        static Product CreateDemo()
        {
            return Product("DemoProduct", "DEMO-1", "Demo item",
                           10, 199.99, 'D', true);
        }
    };

    class ProductBuilder
    {
    private:
        Product p;

    public:
        ProductBuilder &Name(const std::string &v)
        {
            p.SetName(v);
            return *this;
        }
        ProductBuilder &Sku(const std::string &v)
        {
            p.SetSku(v);
            return *this;
        }
        ProductBuilder &Description(const std::string &v)
        {
            p.SetDescription(v);
            return *this;
        }
        ProductBuilder &Quantity(int v)
        {
            p.SetQuantity(v);
            return *this;
        }
        ProductBuilder &Price(double v)
        {
            p.SetPrice(v);
            return *this;
        }
        ProductBuilder &Category(char v)
        {
            p.SetCategory(v);
            return *this;
        }
        ProductBuilder &InStock(bool v)
        {
            p.SetInStock(v);
            return *this;
        }

        Product Build() { return p; }
    };

    // ============================================================================
    //                        PRODUCT SEARCH ENGINE
    // ============================================================================

    class ProductSearch
    {
    public:
        static std::vector<Product> FindByName(
            const std::vector<Product> &list, const std::string &name)
        {
            std::vector<Product> out;
            for (const auto &p : list)
            {
                if (p.GetName().find(name) != std::string::npos)
                {
                    out.push_back(p);
                }
            }
            return out;
        }

        static std::vector<Product> FilterByCategory(
            const std::vector<Product> &list, char cat)
        {
            std::vector<Product> out;
            for (const auto &p : list)
            {
                if (p.GetCategory() == cat)
                {
                    out.push_back(p);
                }
            }
            return out;
        }

        static Product *FindBySku(std::vector<Product> &list, const std::string &sku)
        {
            for (auto &p : list)
            {
                if (p.GetSku() == sku)
                    return &p;
            }
            return nullptr;
        }
    };

    // ============================================================================
    //                      PRODUCT INVENTORY MANAGER
    // ============================================================================

    class ProductInventoryManager
    {
    private:
        std::map<std::string, Product> items;

    public:
        void Add(const Product &p)
        {
            items[p.GetSku()] = p;
        }

        bool Remove(const std::string &sku)
        {
            return items.erase(sku) > 0;
        }

        bool Exists(const std::string &sku) const
        {
            return items.find(sku) != items.end();
        }

        Product *Get(const std::string &sku)
        {
            auto it = items.find(sku);
            if (it == items.end())
                return nullptr;
            return &it->second;
        }

        std::vector<Product> GetAll() const
        {
            std::vector<Product> out;
            out.reserve(items.size());
            for (const auto &p : items)
            {
                out.push_back(p.second);
            }
            return out;
        }

        double TotalValue() const
        {
            double sum = 0.0;
            for (const auto &p : items)
            {
                sum += p.second.GetPrice() * p.second.GetQuantity();
            }
            return sum;
        }

        void Print() const
        {
            std::cout << "=== INVENTORY ===\n";
            for (const auto &p : items)
            {
                p.second.Print();
                std::cout << "\n";
            }
            std::cout << "Total value: " << TotalValue() << "\n";
        }
    };

} // namespace Trading

#endif // PRODUCT_H
