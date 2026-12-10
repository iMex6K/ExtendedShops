#include "hair_keeper.hpp"

#include "hair_items.hpp"
#include "virtual_items.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <mutex>

#include <windows.h>

namespace allstyles {
namespace {

constexpr uint32_t kKitRefTag = 0x44E21C90u; // high half of an outfit collection item that names a kit
constexpr uint32_t kBarberJason = 0x50D3744Eu;
constexpr uint32_t kBarberLucia = 0x1546FB62u;

std::mutex g_mutex;
bool g_enabled = true;
KeptHair g_kept[kKeptSlots];
bool g_changed = false;
void (*g_log)(const std::string&) = nullptr;
uint32_t (*g_entity_model)(uint64_t) = nullptr;
bool (*g_insert_kit)(uint64_t collection, uint32_t kit) = nullptr;

int g_barber_slot = -1;           // character of the barber last opened
uint32_t g_real_candidate = 0;    // real hairstyle in the last purchase check that passed
uint32_t g_last_hair = 0;         // last hairstyle put into a collection (the preview)
bool g_hair_since_apply = false;  // a hairstyle was put into a collection since the last look was applied
bool g_restore = false;           // the barber read the inventory to dress the character again
uint64_t g_last_ped = 0;          // ped of the last look applied
std::atomic<bool> g_self{false};
std::atomic<uint64_t> g_last_kit_ms{0}; // GetTickCount64 of that preview
std::atomic<uint32_t> g_last_kit{0}; // last kit of any kind put into a collection (the shop's preview)  // our own calls are running

int slot_of_hair(uint32_t kit)
{
    if (std::binary_search(std::begin(kJasonHair), std::end(kJasonHair), kit))
        return 0;
    if (std::binary_search(std::begin(kLuciaHair), std::end(kLuciaHair), kit))
        return 1;
    return -1;
}
const char* slot_name(int s) { return s == 0 ? "Jason" : s == 1 ? "Lucia" : "?"; }

template <typename... A>
void log(const char* fmt, A... a)
{
    if (!g_log)
        return;
    char line[220];
    std::snprintf(line, sizeof line, fmt, a...);
    g_log(line);
}

uint32_t model_of(uint64_t ped)
{
    if (!g_entity_model || !ped)
        return 0;
    const uint32_t m = g_entity_model(ped);
    return m ? m : g_entity_model(ped & 0xFFFFFFFFull);
}

uint64_t g_kept_ped[kKeptSlots] = {}; // ped handle the hairstyle was bought on (this session)

} // namespace

void hair_keeper_configure(bool enabled, const KeptHair (&kept)[kKeptSlots], void (*log_fn)(const std::string&))
{
    std::lock_guard<std::mutex> g(g_mutex);
    g_enabled = enabled;
    std::copy(std::begin(kept), std::end(kept), std::begin(g_kept));
    g_log = log_fn;
}

void hair_keeper_set_entity_model_fn(uint32_t (*fn)(uint64_t)) { g_entity_model = fn; }
void hair_keeper_set_insert_kit_fn(bool (*fn)(uint64_t, uint32_t)) { g_insert_kit = fn; }

void hair_keeper_barber_opened(uint32_t shop_type)
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (shop_type == kBarberJason)
        g_barber_slot = 0;
    else if (shop_type == kBarberLucia)
        g_barber_slot = 1;
}

void hair_keeper_on_insert(uint64_t* args, int32_t arg_count)
{
    if (g_self || arg_count < 2 || !args || static_cast<uint32_t>(args[1] >> 32) != kKitRefTag)
        return;
    const uint32_t kit = static_cast<uint32_t>(args[1]);
    g_last_kit.store(kit, std::memory_order_relaxed);
    g_last_kit_ms.store(GetTickCount64(), std::memory_order_relaxed);
    const int real_slot = slot_of_hair(kit);
    if (!is_virtual_hair(kit) && real_slot < 0)
        return;
    std::lock_guard<std::mutex> g(g_mutex);
    g_hair_since_apply = true;
    g_last_hair = kit;
    if (!g_restore || real_slot < 0)
        return;
    // The barber has read the inventory and now puts its hairstyle back on (leaving the chair): put the bought NPC
    // hairstyle of the character in instead. The barber has already taken the worn hairstyle out.
    g_restore = false;
    int slot = -1;
    for (int s = 0; s < kKeptSlots; ++s)
        if (g_kept[s].kit && g_kept_ped[s] && g_kept_ped[s] == g_last_ped)
            slot = s;
    if (slot < 0 && g_barber_slot >= 0 && g_kept[g_barber_slot].kit)
        slot = g_barber_slot;
    if (slot < 0 || !g_enabled)
        return;
    args[1] = (args[1] & 0xFFFFFFFF00000000ull) | g_kept[slot].kit;
    log("keeper: barber puts %08X back on %s, NPC hairstyle %08X instead", kit, slot_name(slot), g_kept[slot].kit);
}

void hair_keeper_on_copy_appearance(const uint64_t* args, int32_t arg_count)
{
    if (g_self || arg_count < 3 || !args)
        return;
    std::lock_guard<std::mutex> g(g_mutex);
    g_last_ped = args[0];
}

void hair_keeper_on_inventory_lookup()
{
    std::lock_guard<std::mutex> g(g_mutex);
    g_restore = true;
}

void hair_keeper_on_apply(const uint64_t* args, int32_t arg_count)
{
    if (g_self || arg_count < 3 || !args)
        return;
    std::lock_guard<std::mutex> g(g_mutex);
    g_last_ped = args[0];
    g_hair_since_apply = false;
}

void hair_keeper_on_purchase_check(const void* item_list, uint32_t error)
{
    if (!item_list)
        return;
    const auto* words = static_cast<const uint32_t*>(item_list);
    uint32_t npc = 0, real = 0;
    for (int i = 0; i < 32; ++i) {
        if (!npc && is_virtual_hair(words[i]))
            npc = words[i];
        if (!real && slot_of_hair(words[i]) >= 0)
            real = words[i];
    }
    std::lock_guard<std::mutex> g(g_mutex);
    // The list's layout is not known: if the NPC hairstyle is not found in it, a refused purchase while one is
    // previewed is taken as its purchase.
    if (!npc && error != 0 && is_virtual_hair(g_last_hair))
        npc = g_last_hair;
    if (!real && slot_of_hair(g_last_hair) >= 0)
        real = g_last_hair; // the list holds no item key: the previewed hairstyle is the one being bought
    if (!g_enabled || (!npc && !real))
        return;
    const int slot = npc ? g_barber_slot : slot_of_hair(real);
    if (slot < 0)
        return;
    KeptHair& k = g_kept[slot];
    if (npc) {
        k.kit = npc;
        if (const uint32_t m = model_of(g_last_ped))
            k.model = m;
        g_kept_ped[slot] = g_last_ped;
        g_changed = true;
        log("keeper: %s bought NPC hairstyle %08X (model %08X)", slot_name(slot), npc, k.model);
    } else {
        g_real_candidate = real; // bought once the inventory applies the purchase
    }
}

void hair_keeper_on_purchase_applied()
{
    std::lock_guard<std::mutex> g(g_mutex);
    const uint32_t real = g_real_candidate;
    g_real_candidate = 0;
    const int slot = real ? slot_of_hair(real) : -1;
    if (slot < 0 || !g_kept[slot].kit)
        return;
    log("keeper: %s bought real hairstyle %08X, NPC hairstyle %08X dropped", slot_name(slot), real, g_kept[slot].kit);
    g_kept[slot].kit = 0;
    g_changed = true;
}

void hair_keeper_tick(const vise::Host&, double) {}

uint32_t last_previewed_kit() { return g_last_kit.load(std::memory_order_relaxed); }

uint64_t ms_since_last_preview()
{
    const uint64_t at = g_last_kit_ms.load(std::memory_order_relaxed);
    return at ? GetTickCount64() - at : UINT64_MAX;
}

void hair_keeper_forget()
{
    std::lock_guard<std::mutex> g(g_mutex);
    for (KeptHair& k : g_kept)
        k.kit = 0;
    g_changed = true;
    if (g_log)
        g_log("keeper: kept NPC hairstyles forgotten");
}

bool hair_keeper_take_changed(KeptHair (&kept)[kKeptSlots])
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (!g_changed)
        return false;
    g_changed = false;
    std::copy(std::begin(g_kept), std::end(g_kept), std::begin(kept));
    return true;
}

} // namespace allstyles
