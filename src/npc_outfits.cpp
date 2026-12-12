#include "npc_outfits.hpp"

#include "appearance_items.hpp"
#include "game_calls.hpp"
#include "kept_styles.hpp"
#include "mod_actions.hpp"
#include "npc_kit_models.hpp"
#include "virtual_hair.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"

#include <windows.h>
#include <psapi.h>

#include <algorithm>
#include <atomic>
#include <utility>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <vector>
#include <string>

namespace extshops {
namespace {

// The engine side of MISC::_REQUEST_OUTFIT_FROM_MODEL, called directly because the native wraps the request in a
// script object:
//   model info   (model) -> info; outfit count at +4, 32-byte outfit entries at +8 (outfit hash first)
//   outfit id    (out request, model, outfit hash) -> 12-byte request; names the outfit, loads nothing
//   request load (out request, request, owner, 16 zero bytes, on loaded, on failed) -> the request when taken.
//                Every outfit load ends here (the collection load in game_calls.cpp too). The callbacks are 32-byte
//                delegates, all zero = none; owner 6 is what the game's scripts pass.
constexpr uint32_t kModelInfoRva = 0x00FB4C70u;
constexpr uint8_t kModelInfoCode[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x3D};
constexpr uint32_t kOutfitIdRva = 0x027946F0u;
constexpr uint8_t kOutfitIdCode[] = {0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x89, 0xCE, 0x48, 0xB8};
constexpr uint32_t kRequestLoadRva = 0x007A0E80u;
constexpr uint8_t kRequestLoadCode[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x78, 0x4C, 0x89, 0xC8, 0x4C, 0x8B, 0x8C, 0x24};
constexpr uint8_t kRequestOwner = 6;

struct ModelInfo {
    uint32_t unknown;
    uint32_t outfit_count;
    const uint32_t* outfits;
};
struct Request {
    uint64_t lo;
    uint32_t hi;
};
using ModelInfoFn = const ModelInfo* (*)(uint64_t model);
using OutfitIdFn = Request* (*)(Request* out, uint64_t model, uint32_t outfit);
using RequestLoadFn = Request* (*)(Request* out, const Request* request, uint8_t owner, const void* zero,
                                   const void* on_loaded, const void* on_failed);

constexpr double kCheckSeconds = 2.0;
constexpr double kAskAgainSeconds = 30.0; // the store lost a model's kits (or never got them): ask again, this far apart
constexpr int kMostAsksPerModel = 5;      // then its kits are taken as not loadable this session
constexpr size_t kMostAsksPerCheck = 64;  // spreads the loading over a few seconds
// Loading all ahead (preload_npc_outfits): 200 asks a second, so all ~517 models are asked for within ~3 s (Nico
// 0.32.12: everything loaded in about 5 s; the menu keeps a tab's list as it was when first opened in a session).
constexpr size_t kMostAsksPerPreloadCheck = 200;
constexpr double kPreloadCheckSeconds = 1.0;

bool code_matches(uintptr_t base, uint32_t rva, const uint8_t* code, size_t size)
{
    return std::memcmp(reinterpret_cast<const void*>(base + rva), code, size) == 0;
}

// How many of a model's kits the store has now.
size_t kits_in_store(const NpcKitModel& m)
{
    size_t n = 0;
    for (size_t i = 0; i < m.kit_count; ++i)
        n += kit_in_store_now(kNpcModelKits[m.first_kit + i]) ? 1 : 0;
    return n;
}

// Asks the game to load the first outfit of a model: that brings all of the model's kits. Returns whether the game
// took the request (false also when its model data is not there yet).
bool request_outfit(uintptr_t base, uint64_t model)
{
    const auto model_info = reinterpret_cast<ModelInfoFn>(base + kModelInfoRva);
    const auto outfit_id = reinterpret_cast<OutfitIdFn>(base + kOutfitIdRva);
    const auto request_load = reinterpret_cast<RequestLoadFn>(base + kRequestLoadRva);
    alignas(32) const unsigned char on_loaded[32]{};
    alignas(32) const unsigned char on_failed[32]{};
    alignas(16) const unsigned char zero[16]{};
    const ModelInfo* info = model_info(model);
    if (!info || !info->outfit_count || !info->outfits)
        return false;
    Request id{};
    outfit_id(&id, model, info->outfits[0]);
    Request loading{};
    request_load(&loading, &id, kRequestOwner, zero, on_loaded, on_failed);
    return loading.lo == id.lo && loading.hi == id.hi && (id.lo || id.hi);
}

std::atomic<bool> g_loaded{false};
std::atomic<size_t> g_styles_there{0};

// Models whose outfit is wanted: a style of theirs is on a tile the menu shows, in a shop's preview, or kept.
std::atomic<uint8_t> g_wanted[std::size(kNpcKitModels)];
std::atomic<uint32_t> g_wanted_count{0};

// Which model brings a kit (each style is listed with one model), SIZE_MAX for none.
size_t model_of_kit(uint32_t kit)
{
    static const std::vector<std::pair<uint32_t, uint16_t>> index = [] {
        std::vector<std::pair<uint32_t, uint16_t>> v;
        v.reserve(std::size(kNpcModelKits));
        for (size_t i = 0; i < std::size(kNpcKitModels); ++i)
            for (size_t k = 0; k < kNpcKitModels[i].kit_count; ++k)
                v.emplace_back(kNpcModelKits[kNpcKitModels[i].first_kit + k], static_cast<uint16_t>(i));
        std::sort(v.begin(), v.end());
        return v;
    }();
    const auto it = std::lower_bound(index.begin(), index.end(), std::make_pair(kit, uint16_t(0)));
    return it != index.end() && it->first == kit ? it->second : SIZE_MAX;
}

// Whether a model's outfit is to be loaded: on demand, or all of them ahead (ini preload_npc_outfits).
bool needed(size_t i, const NpcOutfitWishes& wishes)
{
    const NpcKitModel& m = kNpcKitModels[i];
    if (wishes.all && g_wanted[i].load(std::memory_order_relaxed))
        return true;
    if (wishes.all && wishes.preload)
        return true;
    return !wishes.all && wishes.face_tattoos && m.face_tattoos;
}

} // namespace

void npc_outfit_wanted(uint32_t kit)
{
    const size_t i = model_of_kit(kit);
    if (i != SIZE_MAX && !g_wanted[i].exchange(1, std::memory_order_relaxed))
        g_wanted_count.fetch_add(1, std::memory_order_relaxed);
}

bool npc_outfits_loaded(size_t* styles)
{
    if (styles)
        *styles = g_styles_there.load(std::memory_order_relaxed);
    return g_loaded.load(std::memory_order_relaxed);
}

void npc_outfits_tick(uintptr_t base, double dt, NpcOutfitWishes wishes, void (*log)(const std::string&))
{
    constexpr size_t kModels = std::size(kNpcKitModels);
    static int code_ok = -1;
    static double since_check = kCheckSeconds, clock = 0.0;
    static double asked_at[kModels];
    static int asks[kModels];
    static size_t last_count = SIZE_MAX, last_face = SIZE_MAX;
    if ((!wishes.all && !wishes.face_tattoos) || !base || code_ok == 0)
        return;
    if (code_ok < 0) {
        code_ok = code_matches(base, kModelInfoRva, kModelInfoCode, sizeof kModelInfoCode) &&
                  code_matches(base, kOutfitIdRva, kOutfitIdCode, sizeof kOutfitIdCode) &&
                  code_matches(base, kRequestLoadRva, kRequestLoadCode, sizeof kRequestLoadCode);
        if (!code_ok) {
            if (log)
                log("NPC outfits: code does not match this game build, left alone");
            return;
        }
    }
    clock += dt;
    since_check += dt;
    // The kept styles first: the game builds the character wheel's portraits while a save loads, and a style whose
    // kit is not in the store by then is missing in the portrait (2026-12-11: Jason bald in the wheel after every
    // game start). Their models are asked for at once and again every 2 s until the kits are there, outside the
    // slow round below.
    {
        static double since_fast = 1.0, fast_asked_at[kModels];
        static bool fast_told[kModels];
        static bool all_there = true;
        since_fast += dt;
        if (wishes.all && since_fast >= 0.25) {
            since_fast = 0.0;
            size_t missing = 0, asked_now = 0;
            for (const uint32_t kit : kept_style_kits()) {
                npc_outfit_wanted(kit); // kept for the session: the slow round below asks again should it leave
                if (kit_in_store_now(kit))
                    continue;
                ++missing;
                for (size_t i = 0; i < kModels && asked_now < 8; ++i) {
                    const NpcKitModel& m = kNpcKitModels[i];
                    bool holds = false;
                    for (size_t k = 0; k < m.kit_count && !holds; ++k)
                        holds = kNpcModelKits[m.first_kit + k] == kit;
                    if (!holds || (fast_asked_at[i] != 0.0 && clock - fast_asked_at[i] < 2.0))
                        continue;
                    if (request_outfit(base, m.model)) {
                        fast_asked_at[i] = clock;
                        ++asked_now;
                        if (log && !fast_told[i]) {
                            fast_told[i] = true;
                            char text[160];
                            std::snprintf(text, sizeof text, "NPC outfits: kept style %08X is not in the kit store, its model %s is asked for first",
                                          kit, m.name ? m.name : "?");
                            log(text);
                        }
                    }
                    break;
                }
            }
            if (log && (missing == 0) != all_there) {
                all_there = missing == 0;
                log(all_there ? "NPC outfits: every kept style is in the kit store" :
                                "NPC outfits: kept styles are missing in the kit store (a load?), asked for first");
            }
        }
    }
    static uint32_t wanted_seen = 0;
    const uint32_t wanted_now = g_wanted_count.load(std::memory_order_relaxed);
    const bool preloading = wishes.all && wishes.preload && !g_loaded.load(std::memory_order_relaxed);
    const double check_every = preloading ? kPreloadCheckSeconds : kCheckSeconds;
    const size_t most_asks = preloading ? kMostAsksPerPreloadCheck : kMostAsksPerCheck;
    if (since_check < check_every && !(wanted_now != wanted_seen && since_check >= 0.2))
        return;
    wanted_seen = wanted_now;
    since_check = 0.0;

    size_t count = 0, all = 0, face = 0, face_all = 0, asked = 0, given_up = 0;
    for (size_t i = 0; i < kModels; ++i) {
        const NpcKitModel& m = kNpcKitModels[i];
        if (!needed(i, wishes))
            continue;
        const size_t there = kits_in_store(m);
        count += there;
        all += m.kit_count;
        if (m.face_tattoos) {
            for (size_t k = 0; k < m.kit_count; ++k)
                if (const size_t v = virtual_style_index(kNpcModelKits[m.first_kit + k]);
                    v != SIZE_MAX && kVirtualStyleKits[v].group == StyleGroup::Tattoos &&
                    kVirtualStyleKits[v].sub_page == 20) {
                    ++face_all;
                    face += kit_in_store_now(kVirtualStyleKits[v].hash) ? 1 : 0;
                }
        }
        if (there == m.kit_count)
            continue;
        if (asks[i] >= kMostAsksPerModel) {
            ++given_up;
            continue;
        }
        if (asked >= most_asks || (asks[i] && clock - asked_at[i] < kAskAgainSeconds))
            continue;
        if (request_outfit(base, m.model)) {
            asked_at[i] = clock;
            ++asks[i];
            ++asked;
        }
    }
    // Loaded: every model has its kits, or was asked for twice without all of them coming (a few never do).
    {
        bool waiting = false;
        for (size_t i = 0; i < kModels && !waiting; ++i) {
            const NpcKitModel& m = kNpcKitModels[i];
            if (needed(i, wishes) && asks[i] < 2 && kits_in_store(m) != m.kit_count)
                waiting = true;
        }
        g_loaded.store(!waiting, std::memory_order_relaxed);
    }
    // A bought style could not be dressed before its kit was there.
    if (face == face_all && last_face != SIZE_MAX && last_face != face)
        kept_styles_redress_now();
    last_face = face;
    // All NPC styles the mod knows, also those no kit file names: a line whenever the number in the store changes
    // (they come with NPCs the game loads and may leave with them).
    if (log && wishes.all) {
        static size_t last_total = SIZE_MAX;
        static std::vector<uint8_t> was;
        const size_t hair = std::size(kVirtualHairKits), known = hair + std::size(kVirtualStyleKits);
        auto key_of = [&](size_t i) { return i < hair ? kVirtualHairKits[i] : kVirtualStyleKits[i - hair].hash; };
        const bool first = was.empty();
        if (first)
            was.assign(known, 0);
        size_t total = 0;
        std::string came, left, missing;
        char word[12];
        size_t styles = 0;
        for (size_t i = 0; i < known; ++i) {
            if (is_reset_item(key_of(i)))
                continue; // the remove tiles are no styles
            ++styles;
            const uint8_t there = kit_in_store_now(key_of(i)) ? 1 : 0;
            total += there;
            std::snprintf(word, sizeof word, " %08X", key_of(i));
            if (first && !there)
                missing += word;
            else if (!first && there != was[i])
                (there ? came : left) += word;
            was[i] = there;
        }
        g_styles_there.store(total, std::memory_order_relaxed);
        if (total != last_total || !came.empty() || !left.empty()) {
            char all_line[200];
            PROCESS_MEMORY_COUNTERS_EX mem{};
            mem.cb = sizeof mem;
            GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem), sizeof mem);
            std::snprintf(all_line, sizeof all_line,
                          "NPC styles in the game's kit store: %zu of %zu (game memory %.0f MB, in use %.0f MB)", total,
                          styles, static_cast<double>(mem.PrivateUsage) / 1048576.0,
                          static_cast<double>(mem.WorkingSetSize) / 1048576.0);
            log(all_line);
            last_total = total;
            auto lines = [&](const char* what, const std::string& keys) {
                for (size_t at = 0; at < keys.size() && at < 9 * 180; at += 180)
                    log(std::string("NPC styles ") + what + ":" + keys.substr(at, 180));
            };
            lines("not in the kit store", missing);
            lines("that came", came);
            lines("that left", left);
        }
    }
    if (!log || (count == last_count && !asked))
        return;
    last_count = count;
    char line[200];
    std::snprintf(line, sizeof line,
                  "NPC outfits: %zu of %zu NPC styles in the game's kit store (face tattoos %zu of %zu)%s", count, all,
                  face, face_all, asked ? "" : given_up ? ", some models did not load" : "");
    std::string text = line;
    if (asked)
        text += ", asked the game for " + std::to_string(asked) + " more NPC outfits";
    log(text);
}

} // namespace extshops
