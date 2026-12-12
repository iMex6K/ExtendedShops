#include "input_device.hpp"

#include <windows.h>

#include <atomic>
#include <cwchar>
#include <vector>

namespace extshops {

namespace {
std::atomic<int> g_symbols{0};
}
void set_pad_symbols(int mode) { g_symbols = mode; }

bool playstation_pad()
{
    if (g_symbols.load(std::memory_order_relaxed) == 1)
        return false;
    if (g_symbols.load(std::memory_order_relaxed) == 2)
        return true;
    static std::atomic<bool> sony{false};
    static std::atomic<unsigned long long> next{0};
    const unsigned long long now = GetTickCount64();
    if (now < next.load(std::memory_order_relaxed))
        return sony.load(std::memory_order_relaxed);
    next = now + 5000;
    UINT count = 0;
    if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0 || count == 0) {
        sony = false;
        return false;
    }
    std::vector<RAWINPUTDEVICELIST> list(count);
    if (GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST)) == static_cast<UINT>(-1))
        return sony.load();
    bool found = false;
    for (UINT i = 0; i < count && !found; ++i) {
        if (list[i].dwType != RIM_TYPEHID)
            continue;
        wchar_t name[512] = {};
        UINT size = 512;
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICENAME, name, &size) == static_cast<UINT>(-1))
            continue;
        for (wchar_t* c = name; *c; ++c)
            *c = static_cast<wchar_t>(towupper(*c));
        found = std::wcsstr(name, L"VID_054C") != nullptr;
    }
    sony = found;
    return found;
}

} // namespace extshops
