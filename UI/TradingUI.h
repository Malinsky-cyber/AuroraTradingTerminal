#pragma once
#ifndef TRADING_UI_H
#define TRADING_UI_H

#include <windows.h>
#include <string>
#include <vector>
#include <functional>
#include "../Core/MarketDataPoint.h"

namespace TradingUI
{
    // ------------------ UI Events ------------------
    enum class UIEvent
    {
        Buy,
        Sell,
        StartBot,
        StopBot,
        ConnectAPI,
        DisconnectAPI,
        TimeframeChanged
    };

    // ------------------ Timeframe ------------------
    enum class Timeframe
    {
        TF_1M = 0,
        TF_5M,
        TF_15M,
        TF_1H,
        TF_4H,
        TF_1D
    };

    // ------------------ Candle struct ------------------
    struct UICandle
    {
        double open = 0.0;
        double high = 0.0;
        double low = 0.0;
        double close = 0.0;
        std::string time;
    };

    struct CandleDraw
    {
        double open, high, low, close;
        double volume;
    };

    // ------------------ Control IDs ------------------
    static const int ID_LOG = 2000;
    static const int ID_BTN_BUY = 1001;
    static const int ID_BTN_SELL = 1002;
    static const int ID_BTN_START = 1003;
    static const int ID_BTN_STOP = 1004;
    static const int ID_BTN_CONNECT = 1005;
    static const int ID_BTN_DISCONNECT = 1006;

    static const int ID_TF_1M = 1101;
    static const int ID_TF_5M = 1102;
    static const int ID_TF_15M = 1103;
    static const int ID_TF_1H = 1104;
    static const int ID_TF_4H = 1105;
    static const int ID_TF_1D = 1106;

    static const int ID_PRICE_TIMER = 3001;

    // ========================================================
    //                        UI CLASS
    // ========================================================
    class UI
    {
    public:
        // ---------------- Constructor ----------------
        UI() = default;

        // ---------------- Singleton ----------------
        static UI &Instance();

        // ---------------- API ----------------
        bool Init(HINSTANCE hInst);
        void Show();

        void AddCandle(const Trading::MarketDataPoint &md);
        void AddLog(const std::string &msg);

        void SetTimeframe(Timeframe tf);
        Timeframe GetTimeframe() const { return m_timeframe; }

        void SetEventHandler(std::function<void(UIEvent)> fn) { m_callback = fn; }

        HWND GetMainWindow() const { return m_hMain; }

        // ---------------- Window procedures ----------------
        static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
        static LRESULT CALLBACK ChartWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

    private:
        // ---------------- Internal handlers ----------------
        void OnCreate(HWND hwnd);
        void OnResize();
        void OnCommand(WORD id);
        void OnPaintChart(HDC hdc, RECT rc);
        void OnTimer(UINT_PTR id);

        void OnMouseDown(int x, int y);
        void OnMouseMove(int x, int y, WPARAM buttons);
        void OnMouseUp();
        void OnMouseWheel(short delta);

        void AppendLogLine(const std::string &line);
        void RecalcPriceRange(int startIdx, int endIdx, double &minP, double &maxP);

        // ======================================================
        //                     UI STATE
        // ======================================================

        // Instance + windows
        HINSTANCE m_hInst = nullptr;
        HWND m_hMain = nullptr;
        HWND m_hChart = nullptr;
        HWND m_hLog = nullptr;

        // Buttons
        HWND m_btnBuy = nullptr;
        HWND m_btnSell = nullptr;
        HWND m_btnStart = nullptr;
        HWND m_btnStop = nullptr;
        HWND m_btnConnect = nullptr;
        HWND m_btnDisconnect = nullptr;

        // Timeframe selectors
        HWND m_tfButtons[6]{};

        // Font
        HFONT m_font = nullptr;

        // Data
        std::vector<UICandle> m_candles;

        Timeframe m_timeframe = Timeframe::TF_1M;

        // Chart navigation
        int m_visibleCount = 120; // кількість видимих свічок
        int m_panOffset = 0;      // панорамування
        bool m_isPanning = false;
        int m_lastMouseX = 0;

        // Auto-calculated price range
        double m_priceMin = 0.0;
        double m_priceMax = 0.0;

        // Callback
        std::function<void(UIEvent)> m_callback;
    };

} // namespace TradingUI

#endif // TRADING_UI_H
