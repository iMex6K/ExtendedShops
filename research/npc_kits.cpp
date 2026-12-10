#include "npc_kits.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <iterator>

namespace allstyles {
namespace {

constexpr uint64_t kRequestModel = 0x9DB903CF05D701C5ull;  // STREAMING::REQUEST_MODEL(u64 model)
constexpr uint64_t kHasModelLoaded = 0x622A2E49ED7C4747ull; // STREAMING::HAS_MODEL_LOADED(u64) -> bool
constexpr uint64_t kIsModelValid = 0xF848F103C6D37271ull;   // STREAMING::IS_MODEL_VALID(u64) -> bool

// Model = MurmurHash3 x64 (seed 0, first half) of the name. These NPCs' character kits (character_kits_streamed)
// hold all 30 face tattoos of the Z-ROX table (smallest set found by scanning the archive).
struct NpcModel {
    uint64_t model;
    uint32_t kit; // character kit = joaat(name)
    const char* name;
};
constexpr NpcModel kFaceTattooNpcs[] = {
    {0x738D7DEA1347CCC9ull, 0x868E0684u, "g_m_m_m7mara_00"},
    {0xBC9FF63ECE77DB3Cull, 0x3416F7E4u, "g_m_m_koltandassoc_00"},
    {0x65BFB5A2A3E9F9F2ull, 0x4930825Cu, "cmp_weedg_f_00"},
    {0x04C88E1EC413A1A2ull, 0x405B1D5Bu, "csc_mom_msevn_m_00"},
    {0x28A737E2064ED4DCull, 0x6EFFCB44u, "g_m_m_koltandassoc_ldr_00"},
    {0x2BA1660D75BF9F43ull, 0x2532B879u, "s_f_x_dt_tattoopatron_00"},
    {0x92D5C4EDF3F8DDFFull, 0x77F746A3u, "cmp_kdock_m_00"},
    {0xF51FB8723773133Eull, 0xE0130279u, "ie_gangi_f_00"},
    {0x31F0E37AA5642885ull, 0x61558905u, "s_f_x_pg_pearlhousesalon_00"},
};

// Z-ROX "Tattoos/Face" (sub-page 20).
constexpr uint32_t kFaceTattoos[] = {
    0x01D2E4C8u, 0x275AD15Fu, 0x2814496Au, 0x29D8DBD6u, 0x3400E037u, 0x37044C0Du, 0x5043C97Cu, 0x56581AF8u,
    0x6F1BFBE8u, 0x7342541Cu, 0x73686D32u, 0x77AC6BBCu, 0x77FD8FD8u, 0x7B37F178u, 0x86B9D900u, 0x96AEE291u,
    0x989126A7u, 0x9F222997u, 0xA3FDA055u, 0xB6D17E33u, 0xB830C696u, 0xC6AF7552u, 0xC9929B18u, 0xD31B0FF0u,
    0xD3E38968u, 0xDBCC1E88u, 0xE2A93F1Bu, 0xE3CB6507u, 0xE6C516B0u, 0xE8FE5A87u,
};

// Kit store lookup (u8 store, u32 kit) -> record or null; build checked by its first bytes.
constexpr uintptr_t kKitLookupRva = 0x65FB0;
constexpr uint8_t kKitLookupCheck[] = {0x0F, 0xB6, 0xC1, 0x48, 0x8D, 0x0C, 0x40, 0xC1, 0xE1, 0x04, 0x48, 0x03, 0x0D};

constexpr uint64_t kRequestOutfitFromKit = 0x3917CCB414B4228Dull; // MISC::_REQUEST_OUTFIT_FOR_BODY_TYPE_FROM_KIT
bool g_requested = false;
bool g_outfits_wanted = false;
bool g_outfits_done = false;
double g_since_check = 0.0;
int g_last_kits = -1, g_last_models = -1;
int g_checks = 0;

bool call_bool(const vise::Host& host, uint64_t native, uint64_t arg)
{
    vise::NativeCall c;
    c.push_u64(arg);
    if (host.invoke_native(native, c) != VISE_OK)
        return false;
    return c.ctx.return_count && (c.ctx.returns[0] & 0xFF) != 0;
}

} // namespace

void npc_kits_tick(const vise::Host& host, uintptr_t image_base, double dt, void (*log)(const std::string&))
{
    if (!image_base || g_checks > 600)
        return;
    if (!g_requested) {
        g_requested = true;
        std::string line = "face tattoo NPCs:";
        for (const NpcModel& m : kFaceTattooNpcs) {
            const bool valid = call_bool(host, kIsModelValid, m.model);
            if (valid) {
                vise::NativeCall c;
                c.push_u64(m.model);
                host.invoke_native(kRequestModel, c);
            }
            line += std::string(" ") + m.name + (valid ? "" : "(invalid)");
        }
        if (log)
            log(line);
        return;
    }
    if (g_outfits_wanted && !g_outfits_done) {
        // Research: ask for an outfit from each NPC's character kit (body type 0), which may stream the kit in.
        g_outfits_done = true;
        g_checks = 0;
        std::string line = "outfit requests from the NPC kits:";
        for (const NpcModel& m : kFaceTattooNpcs) {
            vise::NativeCall c;
            c.push_u64(0);
            c.push_u64(m.kit);
            c.push_u64(0);
            c.push_u64(0);
            c.push_u64(0);
            c.push_u64(0);
            const vise_status st = host.invoke_native(kRequestOutfitFromKit, c);
            char b[48];
            std::snprintf(b, sizeof b, " %s=%llX", st == VISE_OK ? "ok" : "fail",
                          static_cast<unsigned long long>(c.ctx.return_count ? c.ctx.returns[0] : 0));
            line += b;
        }
        if (log)
            log(line);
    }
    g_since_check += dt;
    if (g_since_check < 1.0)
        return;
    g_since_check = 0.0;
    ++g_checks;
    int models = 0;
    for (const NpcModel& m : kFaceTattooNpcs)
        models += call_bool(host, kHasModelLoaded, m.model) ? 1 : 0;
    int kits = 0;
    if (std::memcmp(reinterpret_cast<const void*>(image_base + kKitLookupRva), kKitLookupCheck,
                    sizeof kKitLookupCheck) == 0) {
        auto lookup = reinterpret_cast<const void* (*)(uint8_t, uint32_t)>(image_base + kKitLookupRva);
        for (uint32_t k : kFaceTattoos)
            for (uint8_t store = 0; store < 2; ++store)
                if (lookup(store, k)) {
                    ++kits;
                    break;
                }
    }
    if ((kits != g_last_kits || models != g_last_models) && log) {
        char line[128];
        std::snprintf(line, sizeof line, "face tattoo kits loaded: %d of %zu (NPC models loaded %d of %zu)", kits,
                      std::size(kFaceTattoos), models, std::size(kFaceTattooNpcs));
        log(line);
    }
    g_last_kits = kits;
    g_last_models = models;
}

void npc_kits_request_outfits()
{
    g_outfits_wanted = true;
}

} // namespace allstyles
