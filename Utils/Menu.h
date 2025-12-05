#ifndef MENU_H
#define MENU_H

#include <iostream>
#include <string>
#include <functional>
#include <limits>

class Menu
{
public:
    static void Show()
    {
        std::cout << "\n============== MARKET CONTROL PANEL ==============\n";
        std::cout << "1. Start LIVE market analysis\n";
        std::cout << "2. Change symbol\n";
        std::cout << "3. Show last prediction\n";
        std::cout << "4. Enable autotrading\n";
        std::cout << "5. Disable autotrading\n";
        std::cout << "0. Exit\n";
        std::cout << "==================================================\n";
        std::cout << "Choose: ";
    }

    static int ReadChoice()
    {
        int choice;
        std::cin >> choice;

        if (std::cin.fail())
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return -1;
        }
        return choice;
    }

    static std::string ReadString(const std::string &msg)
    {
        std::string s;
        std::cout << msg;
        std::cin >> s;
        return s;
    }
};

#endif // MENU_H
