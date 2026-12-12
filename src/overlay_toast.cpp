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
constexpr UINT_PTR kHideTimer = 1, kFadeTimer = 2;
constexpr BYTE kPanelAlpha = 228;
constexpr COLORREF kPanel = RGB(18, 18, 22);
constexpr COLORREF kTitle = RGB(255, 255, 255);
constexpr COLORREF kLine = RGB(205, 205, 210);
constexpr COLORREF kAccent = RGB(232, 74, 160); // the pink of the game's menus

struct Text {
    std::wstring title, line, key;
    UINT ms;
    ULONGLONG at = 0; // when it was asked for
    bool list = false; // a list (worn_styles.cpp): one entry per line, smaller font, no wrapping
};
constexpr UINT_PTR kWaitTimer = 3;      // looks every 200 ms whether the next waiting message can be shown
constexpr ULONGLONG kMostWaitMs = 60000; // a message that could not be shown for this long is dropped
std::deque<Text*> g_waiting;            // UI thread only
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
HWND g_window = nullptr; // the first slot's window (ready test)
RECT g_area{};
std::wstring g_logo_file;
int g_corner = 0;
std::vector<uint8_t> g_logo; // RGBA, g_logo_size square
uint32_t g_logo_size = 0;
HBITMAP g_bitmap = nullptr; // build()'s result
SIZE g_size{};

// 0.32.43: up to four messages at once, stacked from the corner (Nico); one window each.
struct Slot {
    HWND window = nullptr;
    HBITMAP bitmap = nullptr;
    SIZE size{};
    POINT place{};
    int fade = 0, step = 0; // constant alpha 0..255; + fading in, - fading out
    bool visible = false;
    ULONGLONG since = 0;    // when it went up (stack order)
    std::wstring title, line, key;
};
constexpr int kSlots = 4;
Slot g_slots[kSlots];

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
    if (pid != GetCurrentProcessId() || !IsWindowVisible(h) || GetWindowLongPtrW(h, GWL_EXSTYLE) & WS_EX_LAYERED)
        return TRUE;
    RECT r;
    GetWindowRect(h, &r);
    auto* best = reinterpret_cast<std::pair<HWND, long>*>(lp);
    const long area = (r.right - r.left) * (r.bottom - r.top);
    if (area > best->second)
        *best = {h, area};
    return TRUE;
}


// Draws the card into a 32-bit picture with alpha: a dark panel with round corners, a pink bar, the logo, the
// mod's name and the line.
void build(const Text& t)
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
    const int max_text = t.list ? std::max(unit * 40, screen_w * 9 / 20) : std::max(unit * 26, screen_w / 4);
    const UINT line_flags = t.list ? DT_NOPREFIX | DT_EXPANDTABS | DT_END_ELLIPSIS : DT_WORDBREAK | DT_NOPREFIX;
    HGDIOBJ old_font = SelectObject(mem, title_font);
    RECT title_r{0, 0, max_text, 0};
    DrawTextW(mem, t.title.c_str(), -1, &title_r, DT_CALCRECT | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    RECT line_r{0, 0, max_text, 0};
    DrawTextW(mem, t.line.c_str(), -1, &line_r, DT_CALCRECT | line_flags);
    line_r.right = std::min<LONG>(line_r.right, max_text);
    line_r.bottom = std::min<LONG>(line_r.bottom, screen_h * 3 / 4);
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
    HBRUSH panel = CreateSolidBrush(kPanel);
    FillRect(mem, &all, panel);
    DeleteObject(panel);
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
    DrawTextW(mem, t.title.c_str(), -1, &tr, DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(mem, line_font);
    SetTextColor(mem, kLine);
    RECT lr{text_x, tr.bottom + unit / 3, text_x + text_w, h};
    DrawTextW(mem, t.line.c_str(), -1, &lr, line_flags);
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

    g_bitmap = bmp; // taken over by the slot that shows it
    g_size = {w, h};
    g_area = area;
}

void push(Slot& sl)
{
    if (!sl.bitmap || !sl.window)
        return;
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, sl.bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, static_cast<BYTE>(sl.fade), AC_SRC_ALPHA};
    UpdateLayeredWindow(sl.window, screen, &sl.place, &sl.size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

// The shown messages stacked from the corner, oldest nearest to it.
void layout()
{
    const RECT area = g_area;
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int margin_x = screen_w / 40, margin_y = screen_h / 14, gap = screen_h / 140;
    const bool right = g_corner == 0 || g_corner == 2, bottom = g_corner >= 2;
    std::vector<Slot*> order;
    for (Slot& sl : g_slots)
        if (sl.visible)
            order.push_back(&sl);
    std::sort(order.begin(), order.end(), [](const Slot* a, const Slot* b) { return a->since < b->since; });
    int offset = 0;
    for (Slot* sl : order) {
        sl->place = {right ? area.right - margin_x - sl->size.cx : area.left + margin_x,
                     bottom ? area.bottom - margin_y - offset - sl->size.cy : area.top + margin_y + offset};
        offset += sl->size.cy + gap;
        push(*sl);
    }
}

void hide(Slot& sl)
{
    KillTimer(sl.window, kHideTimer);
    KillTimer(sl.window, kFadeTimer);
    sl.fade = 0;
    push(sl);
    ShowWindow(sl.window, SW_HIDE);
    sl.visible = false;
    sl.key.clear();
}

// Puts `t` into `sl` (a free slot, or the one showing the same setting: replaced at once).
void show_in(Slot& sl, const Text& t, bool replace)
{
    build(t);
    if (!g_bitmap)
        return;
    if (sl.bitmap)
        DeleteObject(sl.bitmap);
    sl.bitmap = g_bitmap;
    g_bitmap = nullptr;
    sl.size = g_size;
    sl.title = t.title;
    sl.line = t.line;
    sl.key = t.key;
    const bool was = replace && sl.visible;
    if (!was) {
        sl.since = GetTickCount64();
        sl.fade = 0;
    }
    sl.visible = true;
    if (!was || sl.step < 0) {
        sl.step = 40;
        SetTimer(sl.window, kFadeTimer, 16, nullptr);
    }
    layout();
    SetWindowPos(sl.window, HWND_TOPMOST, sl.place.x, sl.place.y, sl.size.cx, sl.size.cy, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetTimer(sl.window, kHideTimer, t.ms, nullptr);
    g_last_shown[t.title + L"\n" + t.line] = GetTickCount64();
    if (g_last_shown.size() > 200)
        g_last_shown.clear();
}

Slot* slot_of(HWND h)
{
    for (Slot& sl : g_slots)
        if (sl.window == h)
            return &sl;
    return nullptr;
}

void wait_tick()
{
    // Only over the game: while another program is in front, messages wait (and the ones up are hidden).
    const bool front = game_in_front();
    if (!front)
        for (Slot& sl : g_slots)
            if (sl.visible)
                hide(sl);
    const ULONGLONG now = GetTickCount64();
    while (!g_waiting.empty() && now - g_waiting.front()->at > kMostWaitMs) {
        delete g_waiting.front();
        g_waiting.pop_front();
    }
    while (front && !g_waiting.empty()) {
        Text* t = g_waiting.front();
        Slot* target = nullptr;
        bool replace = false;
        for (Slot& sl : g_slots)
            if (sl.visible && !t->key.empty() && sl.key == t->key) {
                target = &sl;
                replace = true;
            }
        for (Slot& sl : g_slots)
            if (!target && !sl.visible)
                target = &sl;
        if (!target)
            break; // all four in use: waits for one to go
        g_waiting.pop_front();
        show_in(*target, *t, replace);
        delete t;
    }
}

// ---- 0.32.47: the worn-styles debug panel, a window of its own (right edge, below the message stack) ----
constexpr UINT kPanelMsg = WM_APP + 0x52; // lParam = new Text for the panel, 0 = hide it
HWND g_panel_window = nullptr;
HBITMAP g_panel_bitmap = nullptr;
SIZE g_panel_size{};
POINT g_panel_place{};
bool g_panel_on = false; // asked for (shown while the game is in front)

void push_panel(bool show)
{
    if (!g_panel_window)
        return;
    if (!show || !g_panel_bitmap) {
        ShowWindow(g_panel_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_panel_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_panel_window, screen, &g_panel_place, &g_panel_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    SetWindowPos(g_panel_window, HWND_TOPMOST, g_panel_place.x, g_panel_place.y, g_panel_size.cx, g_panel_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void build_panel(const Text& t)
{
    build(t);
    if (!g_bitmap)
        return;
    if (g_panel_bitmap)
        DeleteObject(g_panel_bitmap);
    g_panel_bitmap = g_bitmap;
    g_bitmap = nullptr;
    g_panel_size = g_size;
    // Right edge, from 45 % down (the messages stack from the top right; the random-look panel is left middle).
    const RECT area = g_area;
    const int screen_h = std::max(360L, area.bottom - area.top);
    const int screen_w = std::max(640L, area.right - area.left);
    const int top = std::max<int>(screen_h / 14, std::min<int>(screen_h * 45 / 100, screen_h * 95 / 100 - g_size.cy));
    g_panel_place = {area.right - screen_w / 40 - g_size.cx, area.top + top};
}

void panel_tick()
{
    if (!g_panel_window)
        return;
    const bool want = g_panel_on && game_in_front();
    if ((IsWindowVisible(g_panel_window) != FALSE) != want)
        push_panel(want);
}

// ---- 0.32.45/0.32.53: the random look's panel (settings and buttons), left side, middle ----
constexpr UINT kSideMsg = WM_APP + 0x53; // lParam = new std::pair<title, text> (empty title: hide)
HWND g_side_window = nullptr;
HBITMAP g_side_bitmap = nullptr;
SIZE g_side_size{};
POINT g_side_place{};
std::wstring g_side_title, g_side_text; // UI thread only

void side_push(bool show)
{
    if (!g_side_window)
        return;
    if (!show || !g_side_bitmap) {
        ShowWindow(g_side_window, SW_HIDE);
        return;
    }
    HDC screen = GetDC(nullptr);
    HDC mem = CreateCompatibleDC(screen);
    HGDIOBJ old = SelectObject(mem, g_side_bitmap);
    POINT from{0, 0};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    UpdateLayeredWindow(g_side_window, screen, &g_side_place, &g_side_size, mem, &from, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    SetWindowPos(g_side_window, HWND_TOPMOST, g_side_place.x, g_side_place.y, g_side_size.cx, g_side_size.cy,
                 SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void side_build()
{
    if (g_side_title.empty())
        return;
    Text t{};
    t.title = g_side_title;
    t.line = g_side_text;
    t.list = true;
    build(t);
    if (!g_bitmap)
        return;
    if (g_side_bitmap)
        DeleteObject(g_side_bitmap);
    g_side_bitmap = g_bitmap;
    g_bitmap = nullptr;
    g_side_size = g_size;
    const RECT area = g_area;
    const int screen_h = std::max(360L, area.bottom - area.top), screen_w = std::max(640L, area.right - area.left);
    g_side_place = {area.left + screen_w / 40, area.top + (screen_h - g_size.cy) / 2};
}

void side_tick()
{
    if (!g_side_window)
        return;
    const bool want = !g_side_title.empty() && game_in_front();
    if ((IsWindowVisible(g_side_window) != FALSE) != want)
        side_push(want);
}

LRESULT CALLBACK window_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_TIMER: {
        if (wp == kWaitTimer) {
            wait_tick();
            panel_tick();
            side_tick();
            return 0;
        }
        Slot* sl = slot_of(h);
        if (!sl)
            return 0;
        if (wp == kHideTimer) {
            KillTimer(h, kHideTimer);
            sl->step = -40;
            SetTimer(h, kFadeTimer, 16, nullptr);
        } else if (wp == kFadeTimer) {
            sl->fade = std::clamp(sl->fade + sl->step, 0, 255);
            push(*sl);
            if (sl->fade == 255)
                KillTimer(h, kFadeTimer);
            if (sl->fade == 0 && sl->step < 0) {
                hide(*sl);
                layout(); // the others close the gap
            }
        }
        return 0;
    }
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
    for (Slot& sl : g_slots)
        sl.window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                    wc.lpszClassName, L"ExtendedShops", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                    instance, nullptr);
    g_panel_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                     wc.lpszClassName, L"ExtendedShops debug", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr,
                                     instance, nullptr);
    g_side_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                    wc.lpszClassName, L"ExtendedShops random look", WS_POPUP, 0, 0, 10, 10, nullptr,
                                    nullptr, instance, nullptr);
    MSG msg;
    // The message queue exists now: overlay_show may post.
    PeekMessageW(&msg, nullptr, 0, 0, PM_NOREMOVE);
    if (g_slots[0].window)
        SetTimer(g_slots[0].window, kWaitTimer, 100, nullptr);
    g_window = g_slots[0].window;
    g_thread_id = GetCurrentThreadId();
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == kSideMsg) {
            auto* p = reinterpret_cast<std::pair<std::wstring, std::wstring>*>(msg.lParam);
            g_side_title = p->first;
            g_side_text = p->second;
            delete p;
            side_build();
            side_push(!g_side_title.empty() && game_in_front());
            continue;
        }
        if (msg.message == kPanelMsg) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            g_panel_on = t != nullptr;
            if (t) {
                build_panel(*t);
                delete t;
            }
            push_panel(g_panel_on && game_in_front());
            continue;
        }
        if (msg.message == kShow) {
            Text* t = reinterpret_cast<Text*>(msg.lParam);
            t->at = GetTickCount64();
            // The same message up right now or waiting is not shown again, and at most every 10 s. A message for
            // a setting replaces the waiting one of that setting (and the shown one, at once).
            bool same = false;
            for (const Slot& sl : g_slots)
                same = same || (sl.visible && sl.title == t->title && sl.line == t->line);
            for (auto it = g_waiting.begin(); it != g_waiting.end();) {
                if ((*it)->title == t->title && (*it)->line == t->line)
                    same = true;
                if (!t->key.empty() && (*it)->key == t->key) {
                    delete *it;
                    it = g_waiting.erase(it);
                    continue;
                }
                ++it;
            }
            const auto last = g_last_shown.find(t->title + L"\n" + t->line);
            if (t->key.empty() && last != g_last_shown.end() && t->at - last->second < kCooldownMs)
                same = true;
            if (same) {
                delete t;
            } else {
                g_waiting.push_back(t);
                wait_tick();
            }
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    for (Text* t : g_waiting)
        delete t;
    g_waiting.clear();
    g_window = nullptr;
    if (g_panel_window)
        DestroyWindow(g_panel_window);
    g_panel_window = nullptr;
    if (g_panel_bitmap)
        DeleteObject(g_panel_bitmap);
    g_panel_bitmap = nullptr;
    for (Slot& sl : g_slots) {
        if (sl.window)
            DestroyWindow(sl.window);
        if (sl.bitmap)
            DeleteObject(sl.bitmap);
        sl = Slot{};
    }
    if (g_side_window)
        DestroyWindow(g_side_window);
    g_side_window = nullptr;
    if (g_side_bitmap)
        DeleteObject(g_side_bitmap);
    g_side_bitmap = nullptr;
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
bool post_text(const std::string& title, const std::string& line, float seconds, bool list, const std::string& key)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    // Shown when the game is in front; while another program is, it waits there (up to a minute).
    auto* t = new Text{wide(title), wide(line), wide(key), static_cast<UINT>(std::max(1.0f, seconds) * 1000.0f)};
    t->list = list;
    if (!PostThreadMessageW(id, kShow, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}
} // namespace

bool overlay_show(const std::string& title, const std::string& line, float seconds, const std::string& key)
{
    return post_text(title, line, seconds, false, key);
}

bool overlay_show_list(const std::string& title, const std::string& lines, float seconds)
{
    return post_text(title, lines, seconds, true, "list:" + title); // a newer list replaces the shown one
}

bool overlay_panel(const std::string& title, const std::string& lines)
{
    const DWORD id = g_thread_id.load();
    if (!id || !g_window)
        return false;
    auto* t = new Text{};
    t->title = wide(title);
    t->line = wide(lines);
    t->list = true;
    if (!PostThreadMessageW(id, kPanelMsg, 0, reinterpret_cast<LPARAM>(t))) {
        delete t;
        return false;
    }
    return true;
}

void overlay_panel_hide()
{
    if (const DWORD id = g_thread_id.load())
        PostThreadMessageW(id, kPanelMsg, 0, 0);
}

bool overlay_side_panel(const std::string& title, const std::string& text)
{
    const DWORD id = g_thread_id.load();
    if (!id)
        return false;
    auto* p = new std::pair<std::wstring, std::wstring>(wide(title), wide(text));
    if (!PostThreadMessageW(id, kSideMsg, 0, reinterpret_cast<LPARAM>(p))) {
        delete p;
        return false;
    }
    return true;
}

} // namespace extshops
