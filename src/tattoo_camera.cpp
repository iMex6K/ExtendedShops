#include "tattoo_camera.hpp"

#include "kept_styles.hpp"
#include "native_aliases.hpp"
#include "native_hooks.hpp"
#include "start_message.hpp"
#include "virtual_items.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <map>
#include <vector>



namespace extshops {
namespace {

std::wstring g_file;
void (*g_log)(const std::string&) = nullptr;
std::map<uint64_t, uint32_t> g_picks; // studio << 32 | NPC tattoo -> game item whose camera it borrows
bool g_was_down[2] = {};
std::string g_title = "ExtendedShops"; // 0.32.70: [Texts] mod_name

void save()
{
    FILE* f = _wfopen(g_file.c_str(), L"w");
    if (!f)
        return;
    std::fprintf(f, "# studio NPC-tattoo camera-item (Page Up / Page Down on an NPC tattoo in the studio)\n");
    for (const auto& [key, item] : g_picks)
        std::fprintf(f, "%08X %08X %08X\n", static_cast<uint32_t>(key >> 32), static_cast<uint32_t>(key), item);
    std::fclose(f);
}

void step(const vise::Host& host, int direction)
{
    const uint32_t studio = current_studio();
    uint64_t at = 0;
    const uint32_t kit = last_camera_tattoo(&at);
    if (!studio || !kit || GetTickCount64() - at > 120000) {
        if (g_log)
            g_log("tattoo camera: key pressed, but no NPC tattoo was looked at in a studio lately");
        return;
    }
    const std::vector<uint32_t> candidates = tattoo_camera_candidates(studio);
    if (candidates.empty()) {
        if (g_log)
            g_log("tattoo camera: key pressed, but the studio's current list is no NPC tattoo tab");
        return;
    }
    const uint32_t now = pose_stand_in(kit);
    const auto it = std::find(candidates.begin(), candidates.end(), now);
    const int n = static_cast<int>(candidates.size());
    int index = it == candidates.end() ? (direction > 0 ? 0 : n - 1)
                                       : (static_cast<int>(it - candidates.begin()) + direction + n) % n;
    const uint32_t pick = candidates[static_cast<size_t>(index)];
    set_chosen_pose(studio, kit, pick);
    g_picks[(uint64_t(studio) << 32) | kit] = pick;
    save();
    char line[160];
    std::snprintf(line, sizeof line, "tattoo camera: NPC tattoo %08X in studio %08X borrows the camera of %08X (%d of %d)",
                  kit, studio, pick, index + 1, n);
    if (g_log)
        g_log(line);
    const char* name = "";
    switch (pick) {
    case 0x1CFB2342u: name = "face, front right"; break;
    case 0xC92FF404u: name = "face, left cheek"; break;
    case 0x1A6C4856u: name = "face, right cheek"; break;
    case 0x81A63180u: name = "face, mouth"; break;
    case 0x2BED3F5Au: name = "face, nose"; break;
    default: name = "like a game tattoo of this zone"; break;
    }
    char body[160];
    std::snprintf(body, sizeof body, "Camera %d of %d (%s). Move off the tile and back to see it.", index + 1, n, name);
    show_shop_hint(host, g_title, body, 2.0f);
}

} // namespace

void tattoo_camera_set_title(const std::string& title)
{
    if (!title.empty())
        g_title = title;
}

void tattoo_camera_load(const std::wstring& file, void (*log)(const std::string&))
{
    g_file = file;
    g_log = log;
    FILE* f = _wfopen(file.c_str(), L"r");
    if (!f)
        return;
    char line[128];
    size_t n = 0;
    while (std::fgets(line, sizeof line, f)) {
        unsigned studio = 0, kit = 0, item = 0;
        if (line[0] == '#' || std::sscanf(line, "%x %x %x", &studio, &kit, &item) != 3 || !item)
            continue;
        g_picks[(uint64_t(studio) << 32) | kit] = item;
        set_chosen_pose(studio, kit, item);
        ++n;
    }
    std::fclose(f);
    if (log)
        log("tattoo camera: " + std::to_string(n) + " picked cameras of NPC tattoos read from TattooCameras.txt");
}

// Controller (XInput, pad 0): left stick click = next camera, right stick click = previous (the studio menus use
// A, B, the shoulders, the triggers, the D-pad and the right stick's movement).
static WORD pad_buttons()
{
    struct PadState {
        DWORD packet;
        WORD buttons;
        BYTE rest[10];
    };
    using GetState = DWORD(WINAPI*)(DWORD, PadState*);
    static const GetState get = [] {
        HMODULE pad = GetModuleHandleW(L"xinput1_4.dll");
        if (!pad)
            pad = GetModuleHandleW(L"xinput1_3.dll");
        return pad ? reinterpret_cast<GetState>(reinterpret_cast<void*>(GetProcAddress(pad, "XInputGetState"))) : nullptr;
    }();
    PadState state{};
    return get && get(0, &state) == 0 ? state.buttons : 0;
}

void tattoo_camera_tick(const vise::Host& host)
{
    const int keys[2] = {VK_PRIOR, VK_NEXT};
    const WORD buttons = pad_buttons();
    const WORD pad_bits[2] = {0x0040, 0x0080}; // XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB
    for (int i = 0; i < 2; ++i) {
        const bool down = (GetAsyncKeyState(keys[i]) & 0x8000) != 0 || (buttons & pad_bits[i]) != 0;
        if (down && !g_was_down[i])
            step(host, i == 0 ? 1 : -1);
        g_was_down[i] = down;
    }
}

} // namespace extshops
