#include "input_device.hpp"

#include <windows.h>

#include <atomic>
#include <cstdlib>

namespace extshops {
namespace {

std::atomic<int> g_device{0};

struct PadState {
    DWORD packet;
    WORD buttons;
    BYTE lt, rt;
    SHORT lx, ly, rx, ry;
};
using GetState = DWORD(WINAPI*)(DWORD, PadState*);

GetState pad_reader()
{
    static GetState get = nullptr;
    static bool tried = false;
    if (!tried) {
        tried = true;
        HMODULE pad = GetModuleHandleW(L"xinput1_4.dll");
        if (!pad)
            pad = GetModuleHandleW(L"xinput1_3.dll");
        if (pad) {
            // VISE's proxy: the raw state, before any mod hides buttons from the game.
            get = reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(pad, "vise_xinput_get_raw_state")));
            if (!get)
                get = reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(pad, "XInputGetState")));
        }
    }
    return get;
}

bool pad_active()
{
    const GetState get = pad_reader();
    PadState st{};
    if (!get || get(0, &st) != 0)
        return false;
    constexpr int kDead = 9000;
    return st.buttons != 0 || st.lt > 40 || st.rt > 40 || std::abs(st.lx) > kDead || std::abs(st.ly) > kDead ||
           std::abs(st.rx) > kDead || std::abs(st.ry) > kDead;
}

bool keyboard_or_mouse_active()
{
    static POINT last{};
    POINT p{};
    bool moved = false;
    if (GetCursorPos(&p)) {
        moved = (std::abs(p.x - last.x) + std::abs(p.y - last.y)) > 6 && (last.x || last.y);
        last = p;
    }
    if (moved)
        return true;
    for (int vk = 0x08; vk <= 0xFE; ++vk) {
        if (vk >= 0x10 && vk <= 0x12)
            continue; // shift / ctrl / alt generic codes (the left/right ones are checked)
        if (GetAsyncKeyState(vk) & 0x8000)
            return true;
    }
    return false;
}

} // namespace

void input_device_tick()
{
    static unsigned n = 0;
    if (pad_active())
        g_device = 1;
    else if ((++n & 1) == 0 && GetForegroundWindow() && keyboard_or_mouse_active())
        g_device = 0;
}

InputDevice last_input_device()
{
    return g_device.load(std::memory_order_relaxed) ? InputDevice::Controller : InputDevice::Keyboard;
}

} // namespace extshops
