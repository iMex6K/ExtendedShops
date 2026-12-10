#include "face_tattoo_kits.hpp"

#include "appearance_items.hpp"
#include "game_calls.hpp"
#include "kept_styles.hpp"
#include "virtual_styles.hpp"

#include <cstdio>
#include <cstring>
#include <iterator>

namespace extshops {
namespace {

// Ped models (MurmurHash3 x64 of the name) whose character kits together hold all 30 face tattoos. Found by reading
// character_kits_streamed.rpf with tools/.
struct FaceModel {
    uint64_t model;
    const char* name;
};
constexpr FaceModel kFaceModels[] = {
    {0x738D7DEA1347CCC9ull, "g_m_m_m7mara_00"},
    {0xBC9FF63ECE77DB3Cull, "g_m_m_koltandassoc_00"},
    {0x65BFB5A2A3E9F9F2ull, "cmp_weedg_f_00"},
    {0x04C88E1EC413A1A2ull, "csc_mom_msevn_m_00"},
    {0x28A737E2064ED4DCull, "g_m_m_koltandassoc_ldr_00"},
    {0x2BA1660D75BF9F43ull, "s_f_x_dt_tattoopatron_00"},
    {0x92D5C4EDF3F8DDFFull, "cmp_kdock_m_00"},
    {0xF51FB8723773133Eull, "ie_gangi_f_00"},
    {0x31F0E37AA5642885ull, "s_f_x_pg_pearlhousesalon_00"},
};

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

constexpr double kCheckSeconds = 5.0;
constexpr double kAskAgainSeconds = 30.0; // the store lost the kits (or never got them): ask again, this far apart

bool code_matches(uintptr_t base, uint32_t rva, const uint8_t* code, size_t size)
{
    return std::memcmp(reinterpret_cast<const void*>(base + rva), code, size) == 0;
}

size_t face_kits_in_store(size_t& all)
{
    size_t n = 0;
    all = 0;
    for (const AppearanceItem& v : kVirtualStyleKits)
        if (v.group == StyleGroup::Tattoos && v.sub_page == 20) {
            ++all;
            n += kit_in_store_now(v.hash) ? 1 : 0;
        }
    return n;
}

// Asks the game to load the first outfit of every face model. Returns how many requests it took.
size_t request_outfits(uintptr_t base)
{
    const auto model_info = reinterpret_cast<ModelInfoFn>(base + kModelInfoRva);
    const auto outfit_id = reinterpret_cast<OutfitIdFn>(base + kOutfitIdRva);
    const auto request_load = reinterpret_cast<RequestLoadFn>(base + kRequestLoadRva);
    alignas(32) const unsigned char on_loaded[32]{};
    alignas(32) const unsigned char on_failed[32]{};
    alignas(16) const unsigned char zero[16]{};
    size_t taken = 0;
    for (const FaceModel& f : kFaceModels) {
        const ModelInfo* info = model_info(f.model);
        if (!info || !info->outfit_count || !info->outfits)
            continue; // the game's model data is not there yet
        Request id{};
        outfit_id(&id, f.model, info->outfits[0]);
        Request loading{};
        request_load(&loading, &id, kRequestOwner, zero, on_loaded, on_failed);
        taken += loading.lo == id.lo && loading.hi == id.hi && (id.lo || id.hi) ? 1 : 0;
    }
    return taken;
}

} // namespace

void face_kits_tick(uintptr_t base, double dt, bool enabled, void (*log)(const std::string&))
{
    static int code_ok = -1;
    static double since_check = kCheckSeconds, since_ask = kAskAgainSeconds;
    static size_t last_count = SIZE_MAX;
    if (!enabled || !base || code_ok == 0)
        return;
    if (code_ok < 0) {
        code_ok = code_matches(base, kModelInfoRva, kModelInfoCode, sizeof kModelInfoCode) &&
                  code_matches(base, kOutfitIdRva, kOutfitIdCode, sizeof kOutfitIdCode) &&
                  code_matches(base, kRequestLoadRva, kRequestLoadCode, sizeof kRequestLoadCode);
        if (!code_ok) {
            if (log)
                log("face tattoos: code does not match this game build, left alone");
            return;
        }
    }
    since_check += dt;
    since_ask += dt;
    if (since_check < kCheckSeconds)
        return;
    since_check = 0.0;
    size_t all = 0;
    const size_t count = face_kits_in_store(all);
    char line[160];
    if (count != last_count && (count == all || count == 0 || last_count == SIZE_MAX)) {
        std::snprintf(line, sizeof line, "face tattoos: %zu of %zu in the game's kit store", count, all);
        if (log)
            log(line);
        // A bought face tattoo could not be dressed before its kit was there.
        if (count == all && last_count != SIZE_MAX)
            kept_styles_redress_now();
    }
    last_count = count;
    if (count == all || since_ask < kAskAgainSeconds)
        return;
    const size_t taken = request_outfits(base);
    if (taken) {
        since_ask = 0.0;
        std::snprintf(line, sizeof line, "face tattoos: asked the game to load the outfits of %zu NPC models", taken);
        if (log)
            log(line);
    }
}

} // namespace extshops
