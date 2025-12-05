#include "TradingUI.h"
#include <windowsx.h>
#include <commctrl.h>

using namespace TradingUI;
using namespace Trading;

// ---------------------------------------------------------
// IDs
// ---------------------------------------------------------
static const int ID_BTN_BUY = 1001;
static const int ID_BTN_SELL = 1002;
static const int ID_BTN_START_BOT = 1003;
static const int ID_BTN_STOP_BOT = 1004;
static const int ID_BTN_CONNECT = 1005;
static const int ID_BTN_DISCONNECT = 1006;

static const int ID_TF_1M = 1101;
static const int ID_TF_5M = 1102;
static const int ID_TF_15M = 1103;
static const int ID_TF_1H = 1104;
static const int ID_TF_4H = 1105;
static const int ID_TF_1D = 1106;

static const int ID_CHART = 2001;
static const int ID_LOG = 2002;

static const UINT_PTR IDT_PRICE_TIMER = 1;

static const char MAIN_CLASS_NAME[] = "TradingViewMainWindow";
static const char CHART_CLASS_NAME[] = "TradingViewChartWindow";

// ---------------------------------------------------------
// Singleton
// ---------------------------------------------------------
UI &UI::Instance()
{
    static UI inst;
    return inst;
}

// ---------------------------------------------------------
// Init
// ---------------------------------------------------------
bool UI::Init(HINSTANCE hInst)
{
    m_hInst = hInst;

    WNDCLASSA wc{};
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = UI::MainWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = MAIN_CLASS_NAME;

    if (!RegisterClassA(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    WNDCLASSA wc2{};
    wc2.style = CS_HREDRAW | CS_VREDRAW;
    wc2.lpfnWndProc = UI::ChartWndProc;
    wc2.hInstance = hInst;
    wc2.hCursor = LoadCursorA(nullptr, IDC_CROSS);
    wc2.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc2.lpszClassName = CHART_CLASS_NAME;

    if (!RegisterClassA(&wc2) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
        return false;

    m_hMain = CreateWindowA(
        MAIN_CLASS_NAME,
        "Aurora Trading Terminal - TradingView Style",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1400, 900,
        nullptr, nullptr, hInst, nullptr);

    if (!m_hMain)
        return false;

    m_font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
    return true;
}

void UI::Show()
{
    ShowWindow(m_hMain, SW_SHOW);
    UpdateWindow(m_hMain);
}

// ---------------------------------------------------------
// OnCreate
// ---------------------------------------------------------
void UI::OnCreate(HWND hwnd)
{
    m_hMain = hwnd;

    RECT rc{};
    GetClientRect(hwnd, &rc);

    const int margin = 10;
    const int buttonW = 90;
    const int buttonH = 26;
    const int gap = 8;

    int x = margin;
    int y = margin;

    m_btnBuy = CreateWindowA("BUTTON", "BUY",
                             WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                             x, y, buttonW, buttonH, hwnd, (HMENU)ID_BTN_BUY, m_hInst, nullptr);
    x += buttonW + gap;

    m_btnSell = CreateWindowA("BUTTON", "SELL",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              x, y, buttonW, buttonH, hwnd, (HMENU)ID_BTN_SELL, m_hInst, nullptr);
    x += buttonW + gap;

    m_btnStart = CreateWindowA("BUTTON", "START BOT",
                               WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                               x, y, buttonW + 20, buttonH, hwnd, (HMENU)ID_BTN_START_BOT, m_hInst, nullptr);
    x += buttonW + 20 + gap;

    m_btnStop = CreateWindowA("BUTTON", "STOP BOT",
                              WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              x, y, buttonW + 20, buttonH, hwnd, (HMENU)ID_BTN_STOP_BOT, m_hInst, nullptr);
    x += buttonW + 20 + gap;

    m_btnConnect = CreateWindowA("BUTTON", "CONNECT API",
                                 WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                 x, y, buttonW + 40, buttonH, hwnd, (HMENU)ID_BTN_CONNECT, m_hInst, nullptr);
    x += buttonW + 40 + gap;

    m_btnDisconnect = CreateWindowA("BUTTON", "DISCONNECT",
                                    WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    x, y, buttonW + 20, buttonH, hwnd, (HMENU)ID_BTN_DISCONNECT, m_hInst, nullptr);

    // Timeframe buttons
    int tfY = y + buttonH + 8;
    int tfX = rc.right - 6 * (70 + 4) - 20;

    const char *tfNames[] = {"1m", "5m", "15m", "1h", "4h", "1d"};
    int tfIds[] = {ID_TF_1M, ID_TF_5M, ID_TF_15M, ID_TF_1H, ID_TF_4H, ID_TF_1D};

    for (int i = 0; i < 6; i++)
    {
        m_tfButtons[i] = CreateWindowA(
            "BUTTON", tfNames[i],
            WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | (i == 0 ? WS_GROUP : 0),
            tfX + i * (70 + 4), tfY, 70, buttonH,
            hwnd, (HMENU)(INT_PTR)tfIds[i], m_hInst, nullptr);
    }
    SendMessageA(m_tfButtons[0], BM_SETCHECK, BST_CHECKED, 0);

    // Chart window
    m_hChart = CreateWindowA(
        CHART_CLASS_NAME, "",
        WS_CHILD | WS_VISIBLE | WS_BORDER,
        margin, 70,
        rc.right - 260 - margin * 2,
        rc.bottom - 240,
        hwnd, (HMENU)ID_CHART, m_hInst, nullptr);

    // Log window
    m_hLog = CreateWindowExA(
        WS_EX_CLIENTEDGE, "EDIT", "",
        WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY,
        margin, rc.bottom - 160,
        rc.right - margin * 2, 150,
        hwnd, (HMENU)ID_LOG, m_hInst, nullptr);

    AppendLogLine("UI created.");
    SetTimer(hwnd, IDT_PRICE_TIMER, 500, nullptr);
}
// ---------------------------------------------------------
// AddLog — використовується WinMain.cpp
// ---------------------------------------------------------
void UI::AddLog(const std::string &msg)
{
    AppendLogLine(msg);
}
// ---------------------------------------------------------
// Resize
// ---------------------------------------------------------
void UI::OnResize()
{
    RECT rc{};
    GetClientRect(m_hMain, &rc);

    MoveWindow(m_hChart, 10, 70, rc.right - 280, rc.bottom - 250, TRUE);
    MoveWindow(m_hLog, 10, rc.bottom - 160, rc.right - 20, 150, TRUE);
}

// ---------------------------------------------------------
// Commands
// ---------------------------------------------------------
void UI::OnCommand(WORD id)
{
    if (!m_callback)
        return;

    switch (id)
    {
    case ID_BTN_BUY:
        m_callback(UIEvent::Buy);
        break;
    case ID_BTN_SELL:
        m_callback(UIEvent::Sell);
        break;
    case ID_BTN_START_BOT:
        m_callback(UIEvent::StartBot);
        break;
    case ID_BTN_STOP_BOT:
        m_callback(UIEvent::StopBot);
        break;
    case ID_BTN_CONNECT:
        m_callback(UIEvent::ConnectAPI);
        break;
    case ID_BTN_DISCONNECT:
        m_callback(UIEvent::DisconnectAPI);
        break;

    case ID_TF_1M:
        SetTimeframe(Timeframe::TF_1M);
        break;
    case ID_TF_5M:
        SetTimeframe(Timeframe::TF_5M);
        break;
    case ID_TF_15M:
        SetTimeframe(Timeframe::TF_15M);
        break;
    case ID_TF_1H:
        SetTimeframe(Timeframe::TF_1H);
        break;
    case ID_TF_4H:
        SetTimeframe(Timeframe::TF_4H);
        break;
    case ID_TF_1D:
        SetTimeframe(Timeframe::TF_1D);
        break;
    }
}

// ---------------------------------------------------------
// Timer → new candle
// ---------------------------------------------------------
void UI::OnTimer(UINT_PTR id)
{
    if (id != IDT_PRICE_TIMER)
        return;

    MarketDataPoint md = MarketDataFactory::RandomTick("BTCUSDT");
    AddCandle(md);
}

// ---------------------------------------------------------
// Candle push
// ---------------------------------------------------------
void UI::AddCandle(const MarketDataPoint &md)
{
    UICandle c{};

    static double lastClose = md.GetPrice();

    // Генеруємо OHLC як TradingView
    c.open = lastClose;
    c.close = md.GetPrice();

    double high = std::max(c.open, c.close);
    double low = std::min(c.open, c.close);

    // Трошки шуму для реального вигляду
    high += (rand() % 5) * 0.1;
    low -= (rand() % 5) * 0.1;

    c.high = high;
    c.low = low;

    c.time = md.GetTimestamp();

    lastClose = c.close;

    m_candles.push_back(c);

    if (m_candles.size() > 3000)
        m_candles.erase(m_candles.begin(), m_candles.begin() + (m_candles.size() - 3000));

    InvalidateRect(m_hChart, nullptr, FALSE);
}
// ---------------------------------------------------------
// Logging
// ---------------------------------------------------------
void UI::AppendLogLine(const std::string &line)
{
    if (!m_hLog)
        return;

    std::string s = line + "\r\n";
    SendMessageA(m_hLog, EM_SETSEL, -1, -1);
    SendMessageA(m_hLog, EM_REPLACESEL, FALSE, (LPARAM)s.c_str());
}

// ---------------------------------------------------------
// Timeframe
// ---------------------------------------------------------
void UI::SetTimeframe(Timeframe tf)
{
    m_timeframe = tf;

    switch (tf)
    {
    case Timeframe::TF_1M:
        m_visibleCount = 160;
        break;
    case Timeframe::TF_5M:
        m_visibleCount = 140;
        break;
    case Timeframe::TF_15M:
        m_visibleCount = 120;
        break;
    case Timeframe::TF_1H:
        m_visibleCount = 100;
        break;
    case Timeframe::TF_4H:
        m_visibleCount = 80;
        break;
    case Timeframe::TF_1D:
        m_visibleCount = 60;
        break;
    }

    InvalidateRect(m_hChart, nullptr, FALSE);
}

// ---------------------------------------------------------
// Mouse interactions
// ---------------------------------------------------------
void UI::OnMouseWheel(short delta)
{
    if (delta > 0 && m_visibleCount > 20)
        m_visibleCount -= 10;
    if (delta < 0 && m_visibleCount < 400)
        m_visibleCount += 10;

    InvalidateRect(m_hChart, nullptr, FALSE);
}

void UI::OnMouseDown(int x, int)
{
    m_isPanning = true;
    m_lastMouseX = x;
    SetCapture(m_hChart);
}

void UI::OnMouseMove(int x, int, WPARAM btn)
{
    if (m_isPanning && (btn & MK_LBUTTON))
    {
        int dx = x - m_lastMouseX;
        m_lastMouseX = x;

        m_panOffset -= dx / 8;

        int maxPan = (int)m_candles.size() - m_visibleCount;
        if (maxPan < 0)
            maxPan = 0;

        if (m_panOffset < 0)
            m_panOffset = 0;
        if (m_panOffset > maxPan)
            m_panOffset = maxPan;

        InvalidateRect(m_hChart, nullptr, FALSE);
    }
}

void UI::OnMouseUp()
{
    m_isPanning = false;
    ReleaseCapture();
}

// ---------------------------------------------------------
// Recalculate price range
// ---------------------------------------------------------
void UI::RecalcPriceRange(int s, int e, double &minP, double &maxP)
{
    minP = 1e12;
    maxP = -1e12;

    for (int i = s; i < e; i++)
    {
        minP = std::min(minP, m_candles[i].low);
        maxP = std::max(maxP, m_candles[i].high);
    }

    if (fabs(maxP - minP) < 1e-6)
    {
        maxP += 0.5;
        minP -= 0.5;
    }
}

// ---------------------------------------------------------
// Paint chart
// ---------------------------------------------------------
void UI::OnPaintChart(HDC hdc, RECT rc)
{
    int W = rc.right - rc.left;
    int H = rc.bottom - rc.top;

    HBRUSH bg = CreateSolidBrush(RGB(10, 12, 25));
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    if (m_candles.empty())
    {
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(230, 230, 230));
        TextOutA(hdc, 20, 20, "Waiting for data...", 19);
        return;
    }

    int total = m_candles.size();
    int visible = std::min((int)m_visibleCount, total);

    int start = total - visible - m_panOffset;
    if (start < 0)
        start = 0;

    int end = start + visible;
    if (end > total)
        end = total;

    RecalcPriceRange(start, end, m_priceMin, m_priceMax);

    double pad = (m_priceMax - m_priceMin) * 0.05;
    m_priceMin -= pad;
    m_priceMax += pad;

    auto Py = [&](double p)
    {
        return rc.bottom - 20 - (int)((p - m_priceMin) / (m_priceMax - m_priceMin) * (H - 40));
    };

    int L = rc.left + 40;
    int R = rc.right - 20;
    int T = rc.top + 10;
    int B = rc.bottom - 20;

    // Grid
    HPEN grid = CreatePen(PS_DOT, 1, RGB(70, 70, 90));
    HGDIOBJ oldPen = SelectObject(hdc, grid);

    for (int i = 0; i <= 6; i++)
    {
        int y = B - (int)(i / 6.0 * (B - T));
        MoveToEx(hdc, L, y, nullptr);
        LineTo(hdc, R, y);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(grid);

    // Price labels
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(180, 180, 180));

    char buf[32];
    for (int i = 0; i <= 6; i++)
    {
        double p = m_priceMin + (m_priceMax - m_priceMin) * i / 6.0;
        int y = B - (int)(i / 6.0 * (B - T));
        sprintf(buf, "%.2f", p);
        TextOutA(hdc, rc.left + 2, y - 8, buf, strlen(buf));
    }

    // Candles
    HBRUSH bull = CreateSolidBrush(RGB(0, 200, 0));
    HBRUSH bear = CreateSolidBrush(RGB(230, 50, 50));
    HPEN wickPen = CreatePen(PS_SOLID, 1, RGB(230, 230, 230));
    oldPen = SelectObject(hdc, wickPen);

    double cw = (double)(R - L) / visible;
    if (cw < 2)
        cw = 2;

    for (int i = start; i < end; i++)
    {
        const UICandle &c = m_candles[i];
        int idx = i - start;

        int xCenter = L + (int)((idx + 0.5) * cw);
        int x1 = xCenter - (int)(cw * 0.35);
        int x2 = xCenter + (int)(cw * 0.35);

        int yO = Py(c.open);
        int yC = Py(c.close);
        int yH = Py(c.high);
        int yL = Py(c.low);

        bool up = c.close >= c.open;
        HBRUSH body = up ? bull : bear;

        // Wick
        MoveToEx(hdc, xCenter, yH, nullptr);
        LineTo(hdc, xCenter, yL);

        // Candle body
        HGDIOBJ oldBrush = SelectObject(hdc, body);
        int top = up ? yC : yO;
        int bottom = up ? yO : yC;
        if (top == bottom)
            bottom++;

        Rectangle(hdc, x1, top, x2, bottom);
        SelectObject(hdc, oldBrush);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(wickPen);
    DeleteObject(bull);
    DeleteObject(bear);
}

// ---------------------------------------------------------
// Main window proc
// ---------------------------------------------------------
LRESULT CALLBACK UI::MainWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    UI &ui = UI::Instance();

    switch (msg)
    {
    case WM_CREATE:
        ui.OnCreate(hwnd);
        return 0;
    case WM_SIZE:
        ui.OnResize();
        return 0;
    case WM_COMMAND:
        ui.OnCommand(LOWORD(wp));
        return 0;
    case WM_TIMER:
        ui.OnTimer(wp);
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, IDT_PRICE_TIMER);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------
// Chart window proc
// ---------------------------------------------------------
LRESULT CALLBACK UI::ChartWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    UI &ui = UI::Instance();

    switch (msg)
    {
    case WM_LBUTTONDOWN:
        ui.OnMouseDown(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        return 0;

    case WM_LBUTTONUP:
        ui.OnMouseUp();
        return 0;

    case WM_MOUSEMOVE:
        ui.OnMouseMove(GET_X_LPARAM(lp), GET_Y_LPARAM(lp), wp);
        return 0;

    case WM_MOUSEWHEEL:
        ui.OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wp));
        return 0;

    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        ui.OnPaintChart(hdc, rc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}
