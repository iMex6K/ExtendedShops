#include "tattoo_camera.hpp"

#include "kept_styles.hpp"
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
    const uint32_t kit = last_previewed_kit(&at);
    if (!studio || !kit || !is_virtual_tattoo(kit) || GetTickCount64() - at > 120000)
        return;
    const std::vector<uint32_t> candidates = tattoo_camera_candidates(studio);
    if (candidates.empty())
        return;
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
    char body[120];
    std::snprintf(body, sizeof body, "Camera %d of %d. Move off the tile and back to see it.", index + 1, n);
    show_shop_hint(host, "ExtendedShops", body, 3.0f);
}

} // namespace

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

void tattoo_camera_tick(const vise::Host& host)
{
    const int keys[2] = {VK_PRIOR, VK_NEXT};
    for (int i = 0; i < 2; ++i) {
        const bool down = (GetAsyncKeyState(keys[i]) & 0x8000) != 0;
        if (down && !g_was_down[i])
            step(host, i == 0 ? 1 : -1);
        g_was_down[i] = down;
    }
}

} // namespace extshops
