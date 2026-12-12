#include "overlay_toast.hpp"

#include "mod_picture.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <deque>
#include <map>
#include <utility>
#include <vector>

namespace extshops {

namespace {

constexpr UINT kShow = WM_APP + 0x51; // lParam = new Text
constexpr UINT kPanelMsg = WM_APP + 0x52; // lParam = new std::pair<title, text> (empty title: hide)
constexpr UINT_PTR kHideTimer = 1, kFadeTimer = 2;
constexpr BYTE kPanelAlpha = 228;
constexpr COLORREF kPanel = RGB(18, 18, 22);
constexpr COLORREF kTitle = RGB(255, 255, 255);
constexpr COLORREF kLine = RGB(205, 205, 210);
constexpr COLORREF kAccent = RGB(232, 74, 160); // the pink of the game's menus

struct Text {
    std::wstring title, line;
    UINT ms;
    ULONGLONG at = 0; // when it was asked for
    bool list = false; // a list (worn_styles.cpp): one entry per line, smaller font, no wrapping
};
constexpr UINT_PTR kWaitTimer = 3;      // looks every 200 ms whether the next waiting message can be shown
constexpr ULONGLONG kMostWaitMs = 60000; // a message that could not be shown for this long is dropped
std::deque<Text*> g_waiting;            // UI thread only
bool g_visible = false;
std::wstring g_shown_title, g_shown_line; // the message up now
constexpr ULONGLONG kCooldownMs = 10000;   // 0.32.43: the same message at most every 10 s (Nico: a small cooldown)
std::map<std::wstring, ULONGLONG> g_last_shown; // title + line -> when it went up

bool game_in_front()
{
    DWORD front = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &front);
    return front == GetCurrentProcessId();
}

HANDLE g_thread = nullptr;
std::atomic<DWORD> g_thread_id{0};
HWND g_window = nullptr;
std::wstring g_logo_file;
int g_corner = 0;
std::vector<uint8_t> g_logo; // RGBA, g_logo_size square
uint32_t g_logo_size = 0;
int g_fade = 0;      // current constant alpha 0..255
int g_fade_step = 0; // + fading in, - fading out
HBITMAP g_bitmap = nullptr;
SIZE g_size{};
POINT g_place{};
// 0.32.45: a panel that stays (the random look's settings and buttons), left side, middle.
HWND g_panel = nullptr;
HBITMAP g_panel_bmp = nullptr;
SIZE g_panel_size{};
POINT g_panel_place{};
std::wstring g_panel_title, g_panel_text; // UI thread only
bool g_panel_shown = false;

std::wstring wide(const std::string& s)
{
    if (s.empty())
        return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

// The largest visible window of this process is the game's.
BOOL CALLBACK find_game_window(HWND h, LPARAM lp)
{
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid != GetCurrentProcessId() || h == g_window || h == g_panel || !IsWindowVisible(h))
        return TRUE;
    RECT r;
    GetWindowRect(h, &r);
    auto* best = reinterpret_cast<std::pair<HWND, long>*>(lp);
    const long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > best->second)
        *best = {h, area};
    return TRUE;
}

void push_to(HWND window, HBITMAP bitmap, POINT place, SIZE size, BYTE alpha)
{
    if (!bitmap || !window)
        return;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    UpdateLayeredWindow(window, screen, &place, &size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

void push(BYTE alpha) { push_to(g_window, g_bitmap, g_place, g_size, alpha); }

// Draws the card into a 32-bit picture with alpha: a dark panel with round corners, a pink bar, the logo, the
// mod's name and the line.
void render(const std::wstring& title, const std::wstring& line, bool panel, HBITMAP& out_bmp, SIZE& out_size,
            POINT& out_place)
{
    std::pair<HWND, long> game{nullptr, 0};
    EnumWindows(find_game_window, reinterpret_cast<LPARAM>(&game));
    RECT area{0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    if (game.first) {
        GetClientRect(game.first, &area);
        MapWindowPoints(game.first, nullptr, reinterpret_cast<POINT*>(&area), 2);
    }
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int unit = screen_h / 108; // 10 at 1080p
    const int pad = unit + unit / 2;
    const int logo = unit * 6;
    HFONT title_font = CreateFontW(-(unit * 21 / 10), 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                   ANTIALIASED_QUALITY, 0, L"Segoe UI");
    HFONT line_font = CreateFontW(-(t.list ? unit * 15 / 10 : unit * 19 / 10), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0,
                                  ANTIALIASED_QUALITY, 0, L"Segoe UI");

    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    // Measure: the line wraps at about a quarter of the screen's width.
<<<<<<< HEAD
    const int max_text = panel ? std::max(unit * 30, screen_w / 5) : std::max(unit * 26, screen_w / 4);
=======
    const int max_text = t.list ? std::max(unit * 40, screen_w * 9 / 20) : std::max(unit * 26, screen_w / 4);
    const UINT line_flags = t.list ? DT_NOPREFIX | DT_EXPANDTABS | DT_END_ELLIPSIS : DT_WORDBREAK | DT_NOPREFIX;
>>>>>>> origin/claude/project-thread-sxcv54
    HGDIOBJ old_font = SelectObject(mem, title_font);
    RECT title_r{0, 0, max_text, 0};
    DrawTextW(mem, title.c_str(), -1, &title_r, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    RECT line_r{0, 0, max_text, 0};
<<<<<<< HEAD
    DrawTextW(mem, line.c_str(), -1, &line_r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
=======
    DrawTextW(mem, t.line.c_str(), -1, &line_r, DT_CALCRECT | line_flags);
    line_r.right = std::min<LONG>(line_r.right, max_text);
    line_r.bottom = std::min<LONG>(line_r.bottom, screen_h * 3 / 4);
>>>>>>> origin/claude/project-thread-sxcv54
    const int text_w = std::max(title_r.right, line_r.right);
    const int text_h = title_r.bottom + unit / 3 + line_r.bottom;
    const int has_logo = g_logo_size ? 1 : 0;
    const int w = unit / 2 + pad + (has_logo ? logo + pad : 0) + text_w + pad + unit;
    const int h = std::max(logo, text_h) + 2 * pad;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp) {
        SelectObject(mem, old_font);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        DeleteObject(title_font);
        DeleteObject(line_font);
        return;
    }
    HGDIOBJ old_bmp = SelectObject(mem, bmp);
    RECT all{0, 0, w, h};
    HBRUSH panel_brush = CreateSolidBrush(kPanel);
    FillRect(mem, &all, panel_brush);
    DeleteObject(panel_brush);
    RECT bar{0, 0, unit / 2, h};
    HBRUSH accent = CreateSolidBrush(kAccent);
    FillRect(mem, &bar, accent);
    DeleteObject(accent);
    SetBkMode(mem, TRANSPARENT);
    const int text_x = unit / 2 + pad + (has_logo ? logo + pad : 0);
    const int text_y = t.list ? pad : (h - text_h) / 2;
    SelectObject(mem, title_font);
    SetTextColor(mem, kTitle);
    RECT tr{text_x, text_y, text_x + text_w, text_y + title_r.bottom};
    DrawTextW(mem, title.c_str(), -1, &tr, DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    SetTextColor(mem, kLine);
    RECT lr{text_x, tr.bottom + unit / 3, text_x + text_w, h};
<<<<<<< HEAD
    DrawTextW(mem, line.c_str(), -1, &lr, DT_WORDBREAK | DT_NOPREFIX);
=======
    DrawTextW(mem, t.line.c_str(), -1, &lr, line_flags);
>>>>>>> origin/claude/project-thread-sxcv54
    GdiFlush();

    // The logo, scaled to its square by nearest pixel, laid over the panel.
    auto* px = static_cast<uint8_t*>(bits); // BGRA
    if (has_logo) {
        const int lx = unit / 2 + pad, ly = t.list ? pad : (h - logo) / 2;
        for (int y = 0; y < logo; ++y)
            for (int x = 0; x < logo; ++x) {
                const uint8_t* s = &g_logo[(static_cast<size_t>(y * g_logo_size / logo) * g_logo_size +
                                            static_cast<size_t>(x * g_logo_size / logo)) * 4];
                uint8_t* d = &px[(static_cast<size_t>(ly + y) * w + lx + x) * 4];
                const int a = s[3];
                d[0] = static_cast<uint8_t>((s[2] * a + d[0] * (255 - a)) / 255);
                d[1] = static_cast<uint8_t>((s[1] * a + d[1] * (255 - a)) / 255);
                d[2] = static_cast<uint8_t>((s[0] * a + d[2] * (255 - a)) / 255);
            }
    }
    // Alpha: the panel see-through a little, round corners cut out; colours premultiplied.
    const int r = unit;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            int a = kPanelAlpha;
            const int cx = x < r ? r - x : (x >= w - r ? x - (w - r - 1) : 0);
            const int cy = y < r ? r - y : (y >= h - r ? y - (h - r - 1) : 0);
            if (cx && cy && cx * cx + cy * cy > r * r)
                a = 0;
            uint8_t* d = &px[(static_cast<size_t>(y) * w + x) * 4];
            d[0] = static_cast<uint8_t>(d[0] * a / 255);
            d[1] = static_cast<uint8_t>(d[1] * a / 255);
            d[2] = static_cast<uint8_t>(d[2] * a / 255);
            d[3] = static_cast<uint8_t>(a);
        }
    SelectObject(mem, old_bmp);
    SelectObject(mem, old_font);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    DeleteObject(title_font);
    DeleteObject(line_font);

    if (out_bmp)
        DeleteObject(out_bmp);
    out_bmp = bmp;
    out_size = {w, h};
    const int margin_x = screen_w / 40, margin_y = screen_h / 14;
    const bool right = g_corner == 0 || g_corner == 2, bottom = g_corner >= 2;
    if (panel)
        out_place = {area.left + margin_x, area.top + (screen_h - h) / 2};
    else
        out_place = {right ? area.right - margin_x - w : area.left + margin_x,
                     bottom ? area.bottom - margin_y - h : area.top + margin_y};
}

void build(const Text& t) { render(t.title, t.line, false, g_bitmap, g_size, g_place); }

void panel_update(bool front)
{
    if (!g_panel)
        return;
    const bool want = front && !g_panel_title.empty();
    if (!want) {
        if (g_panel_shown)
            ShowWindow(g_panel, SW_HIDE);
        g_panel_shown = false;
        return;
    }
    render(g_panel_title, g_panel_text, true, g_panel_bmp, g_panel_size, g_panel_place);
    SetWindowPos(g_panel, HWND_TOPMOST, g_panel_place.x, g_panel_place.y, g_panel_size.cx, g_panel_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
    push_to(g_panel, g_panel_bmp, g_panel_place, g_panel_size, 255);
    g_panel_shown = true;
}


LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER:
        if (wp == kWaitTimer) {
            // Only over the game: while another program is in front, messages wait (and one up is hidden).
            const bool front = game_in_front();
            if (front != g_panel_shown && !g_panel_title.empty())
                panel_update(front);
            if (g_visible && !front) {
                KillTimer(h, kHideTimer);
                KillTimer(h, kFadeTimer);
                g_fade = 0;
                push(0);
                ShowWindow(h, SW_HIDE);
                g_visible = false;
            }
            const ULONGLONG now = GetTickCount64();
            while (!g_waiting.empty() && now - g_waiting.front()->at > kMostWaitMs) {
                delete g_waiting.front();
                g_waiting.pop_front();
            }
            if (!g_visible && front && !g_waiting.empty()) {
                Text* t = g_waiting.front();
                g_waiting.pop_front();
                g_shown_title = t->title;
                g_shown_line = t->line;
                g_last_shown[t->title + L"\n" + t->line] = GetTickCount64();
                if (g_last_shown.size() > 200)
                    g_last_shown.clear();
                build(*t);
                if (g_bitmap) {
                    g_fade = 0;
                    push(0);
                    SetWindowPos(h, HWND_TOPMOST, g_place.x, g_place.y, g_size.cx, g_size.cy,
                                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
                    g_visible = true;
                    g_fade_step = 40;
                    SetTimer(h, kFadeTimer, 16, nullptr);
                    SetTimer(h, kHideTimer, t->ms, nullptr);
                }
                delete t;
            }
            return 0;
        }
        if (wp == kHideTimer) {
            KillTimer(h, kHideTimer);
            g_fade_step = -40;
            SetTimer(h, kFadeTimer, 16, nullptr);
        } else if (wp == kFadeTimer) {
            g_fade = std::clamp(g_fade + g_fade_step, 0, 255);
            push(static_cast<BYTE>(g_fade));
            if (g_fade == 0 || g_fade == 255)
                KillTimer(h, kFadeTimer);
            if (g_fade == 0 && g_fade_step < 0) {
                ShowWindow(h, SW_HIDE);
                g_visible = false;
            }
        }
        return 0;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

DWORD WINAPI ui_thread(void*)
{
    if (!g_logo_file.empty()) {
        std::vector<uint8_t> pixels;
        uint32_t size = 128;
        uint32_t height = 128;
        if (decode_png(g_logo_file, pixels, size, height) && size == height) {
            g_logo = std::move(pixels);
            g_logo_size = size;
        }
    }
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc{};
    wc.lpfnWndProc = window_proc;
    wc.hInstance = instance;
    wc.lpszClassName = L"ExtendedShopsNotice";
    RegisterClassW(&wc);
    g_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                               wc.lpszClassName, L"ExtendedShops", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, instance,
                               nullptr);
    g_panel = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                              wc.lpszClassName, L"ExtendedShops panel", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                              instance, nullptr);
    MSG msg;
    // The message queue exists now: overlay_show may post.
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    if (g_window)
        SetTimer(g_window, kWaitTimer, 200, nullptr);
    g_thread_id = GetCurrentThreadId();

    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == kShow) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            t->at = GetTickCount64();
            // 0.32.43: the same message up right now or already waiting is not shown again (Nico).
            bool same = g_visible && t->title == g_shown_title && t->line == g_shown_line;
            for (const Text* w : g_waiting)
                same = same || (w->title == t->title && w->line == t->line);
            const auto last = g_last_shown.find(t->title + L"\n" + t->line);
            if (last != g_last_shown.end() && t->at - last->second < kCooldownMs)
                same = true;
            if (same)
                delete t;
            else
                g_waiting.push_back(t);
            continue;
        }
        if (msg.message == kPanelMsg) {
            auto* p = reinterpret_cast<std::pair<std::wstring, std::wstring>*>(msg.lParam);
            g_panel_title = p->first;
            g_panel_text = p->second;
            delete p;
            panel_update(game_in_front());
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    for (Text* t : g_waiting)
        delete t;
    g_waiting.clear();
    if (g_window)
        DestroyWindow(g_window);
    g_window = nullptr;
    if (g_panel)
        DestroyWindow(g_panel);
    g_panel = nullptr;
    if (g_panel_bmp)
        DeleteObject(g_panel_bmp);
    g_panel_bmp = nullptr;
    g_panel_shown = false;
    if (g_bitmap)
        DeleteObject(g_bitmap);
    g_bitmap = nullptr;
    UnregisterClassW(wc.lpszClassName, instance);
    return 0;
}

} // namespace

void overlay_start(const std::wstring& logo_file, int corner)
{
    if (g_thread)
        return;
    g_logo_file = logo_file;
    g_corner = std::clamp(corner, 0, 3);
    g_thread = CreateThread(nullptr, 0, ui_thread, nullptr, 0, nullptr);
}

void overlay_stop()
{
    const DWORD id = g_thread_id.exchange(0);
    if (id)
        PostThreadMessageW(id, WM_QUIT, 0, 0);
    if (g_thread) {
        WaitForSingleObject(g_thread, 1000);
        CloseHandle(g_thread);
        g_thread = nullptr;
    }
}

bool overlay_ready() { return g_thread_id.load() != 0 && g_window != nullptr; }

namespace {
bool post_text(const std::string& title, const std::string& line, float seconds, bool list)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    // Shown when the game is in front; while another program is, it waits there (up to a minute).
    auto* t = new Text{wide(title), wide(line), static_cast<UINT>(std::max(1.0f, seconds) * 1000.0f)};
    t->list = list;
    if (!PostThreadMessageW(id, kShow, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}
} // namespace

bool overlay_show(const std::string& title, const std::string& line, float seconds)
{
    return post_text(title, line, seconds, false);
}

bool overlay_show_list(const std::string& title, const std::string& lines, float seconds)
{
    return post_text(title, lines, seconds, true);
}

bool overlay_panel(const std::string& title, const std::string& text)
{
    const DWORD id = g_thread_id.load();
    if (!id)
        return false;
    auto* p = new std::pair<std::wstring, std::wstring>(wide(title), wide(text));
    if (!PostThreadMessageW(id, kPanelMsg, 0, reinterpret_cast<LPARAM>(p))) {
        delete p;
        return false;
    }
    return true;
}

} // namespace extshops
