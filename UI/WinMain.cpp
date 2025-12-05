#include <winsock2.h>
#include <windows.h>
#include <string>
#include "TradingUI.h"
#include "../Core/MarketDataPoint.h"

#include "../API/BinanceWS.h" // >>> ДОДАНО <<<

using namespace TradingUI;

// Демо-стани
static double g_position = 0.0;
static bool g_connected = false;
static bool g_botRunning = false;

static Trading::BinanceWS ws; // >>> ДОДАНО WebSocket Binance <<<

// ===========================================
//  Обробник подій UI
// ===========================================
void HandleEvent(UIEvent evt)
{
    switch (evt)
    {
    case UIEvent::ConnectAPI:
        g_connected = true;
        UI::Instance().AddLog("API CONNECTED (WS). Starting Binance stream...");

        // >>> Виправлено: Connect → ConnectKline <<<
        ws.ConnectKline("btcusdt", "1m");

        break;

    case UIEvent::DisconnectAPI:
        g_connected = false;
        ws.Disconnect();
        UI::Instance().AddLog("API DISCONNECTED.");
        break;

    case UIEvent::StartBot:
        g_botRunning = true;
        UI::Instance().AddLog("Bot started.");
        break;

    case UIEvent::StopBot:
        g_botRunning = false;
        UI::Instance().AddLog("Bot stopped.");
        break;

    case UIEvent::Buy:
        if (!g_connected)
        {
            UI::Instance().AddLog("BUY ignored — API not connected.");
            break;
        }
        g_position += 0.01;
        UI::Instance().AddLog("BUY 0.01 BTC (demo). Position = " + std::to_string(g_position));
        break;

    case UIEvent::Sell:
        if (!g_connected)
        {
            UI::Instance().AddLog("SELL ignored — API not connected.");
            break;
        }
        g_position -= 0.01;
        UI::Instance().AddLog("SELL 0.01 BTC (demo). Position = " + std::to_string(g_position));
        break;

    case UIEvent::TimeframeChanged:
        UI::Instance().AddLog("Timeframe changed.");
        break;
    }
}

// ===========================================
//  WinMain — точка входу
// ===========================================
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int)
{
    UI &ui = UI::Instance();

    if (!ui.Init(hInst))
    {
        MessageBoxA(NULL, "Failed to initialize Trading UI", "Error", MB_ICONERROR);
        return 1;
    }

    ui.SetEventHandler(HandleEvent);
    ui.Show();

    // Початковий лог
    ui.AddLog("Aurora Trading Terminal started.");
    ui.AddLog("Press CONNECT API to start Binance WebSocket.");

    // >>> Виправлено: onKline → SetOnKline, Kline → WSKline <<<
    ws.SetOnKline([&](const Trading::WSKline &k)
                  {
        Trading::MarketDataPoint tick("BTCUSDT", k.close, k.high - k.low, "ws");
        ui.AddCandle(tick); });

    // Додаємо одну свічку
    ui.AddCandle(Trading::MarketDataPoint("BTCUSDT", 100.0, 1.0, "00:00"));

    // Цикл повідомлень
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
