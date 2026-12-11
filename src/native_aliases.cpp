#include "native_aliases.hpp"
#include "mod_actions.hpp"

#include "hook_times.hpp"
#include "item_tables.hpp"

#include "alias_sites.hpp"
#include "game_calls.hpp"
#include "game_image.hpp"
#include "kept_styles.hpp"
#include "virtual_items.hpp"

#include <MinHook.h>
#include <windows.h>

#include <algorithm>
#include <array>
#include <string>
#include <cstdio>
#include <atomic>
#include <cstring>
#include <iterator>
#include <utility>

namespace extshops {
namespace {

constexpr size_t kSites = std::size(kAliasSites);
Handler g_orig[kSites] = {};
bool g_alias[kSites] = {}; // the first argument may be an item key

// Sites with extra work, found by name.
size_t g_fillout_item_info = SIZE_MAX;
size_t g_fillout_item_by_name = SIZE_MAX;
size_t g_insert_outfit_item = SIZE_MAX;
size_t g_validate_item_list = SIZE_MAX;
size_t g_apply_item_collection = SIZE_MAX;
size_t g_kit_props = SIZE_MAX;
size_t g_kit_exists = SIZE_MAX;
size_t g_fillout_ui_data = SIZE_MAX;
size_t g_add_to_ped = SIZE_MAX;
size_t g_apply_to_ped = SIZE_MAX;
size_t g_has_tag = SIZE_MAX;
size_t g_has_any_tag = SIZE_MAX;

// Tags the shop script asks an item for to pick the badge next to its name (one badge, in this order):
// "EXCLUSIVE", "ULTIMATE EDITION", "VINTAGE VICE CITY PACK". An NPC style would answer like the item it copies,
// a style of the other character with its own tags. Both answer "Ultimate Edition" only instead, and the text
// lookup shows the mod's badge for that label
// (native_hooks.cpp).
constexpr uint32_t kExclusiveTag = 0xE286433Du;
constexpr uint32_t kUltimateEditionTag = 0x52E8F0C7u;
constexpr uint32_t kVintagePackTag = 0x400BDAA6u;
bool (*g_purchase_fix)(uint32_t) = nullptr;
void (*g_dev_log)(const std::string&) = nullptr;

uint32_t low(uint64_t v) { return static_cast<uint32_t>(v); }
uint64_t with_low(uint64_t v, uint32_t key) { return (v & 0xFFFFFFFF00000000ull) | key; }

// Whether a script list of items (an array of item entries, or of references to them) holds the tile that takes
// the mod's styles off. Its layout is the script engine's, so the memory is read through the system (a wrong
// address fails instead of faulting) and searched for the tile's key.
bool block_holds_reset_item(uint64_t address, size_t bytes)
{
    if (address < 0x10000 || (address >> 47) != 0 || (address & 3) != 0)
        return false;
    uint32_t words[128];
    bytes = std::min(bytes, sizeof words);
    SIZE_T got = 0;
    if (!ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address), words, bytes, &got))
        return false;
    for (size_t i = 0; i < got / 4; ++i)
        if (is_reset_item(words[i]))
            return true;
    return false;
}

bool list_holds_reset_item(uint64_t list)
{
    if (block_holds_reset_item(list, 512))
        return true;
    uint64_t cells[32];
    SIZE_T got = 0;
    if (list < 0x10000 || (list >> 47) != 0 || (list & 7) != 0 ||
        !ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(list), cells, sizeof cells, &got))
        return false;
    for (size_t i = 0; i < got / 8; ++i)
        if (block_holds_reset_item(cells[i], 128))
            return true;
    return false;
}

// Calls the game's handler with `key` in place of the low half of argument 0.
void call_as(size_t site, NativeCallContext* c, uint32_t key)
{
    const uint64_t original = c->args[0];
    c->args[0] = with_low(original, key);
    g_orig[site](c);
    c->args[0] = original;
}

void call_with_alias(size_t site, NativeCallContext* c)
{
    if (c->arg_count < 1 || !c->args) {
        g_orig[site](c);
        return;
    }
    const uint32_t key = low(c->args[0]);
    if (g_dev_log && is_reset_item(key)) {
        // Research: what the menu asks about the tile that takes the mod's styles off (it does not show it yet).
        static std::atomic<uint64_t> seen[4]{};
        const uint64_t bit = 1ull << (site % 64);
        if (!(seen[(site / 64) % 4].fetch_or(bit) & bit))
            g_dev_log(std::string("dev: remove tile asked of ") + kAliasSites[site].name + ", " +
                      std::to_string(c->arg_count) + " arguments");
    }
    if (site == g_kit_props) {
        // The studio reads a tattoo's pose (lying on the belly for the back ...) from its kit properties. The other
        // character's tattoos and NPC styles borrow them from an own item of the same list, NPC tattoos without
        // one from their template.
        if (const uint32_t own = pose_stand_in(key)) {
            call_as(site, c, own);
            return;
        }
        const uint32_t tmpl = is_virtual_tattoo(key) ? virtual_template(key) : 0;
        if (tmpl)
            call_as(site, c, tmpl);
        else
            g_orig[site](c);
        return;
    }
    if (g_dev_log && (site == g_has_tag || site == g_has_any_tag)) {
        static std::atomic<int> shown{0};
        static std::atomic<uint64_t> last{0};
        const uint64_t what = (uint64_t(key) << 32) | (site == g_has_tag && c->arg_count >= 2 ? low(c->args[1]) : 1);
        const bool badge_tag = site == g_has_any_tag || low(c->args[1]) == kExclusiveTag;
        if (badge_tag && last.exchange(what) != what && shown.fetch_add(1) < 80) {
            char line[160];
            std::snprintf(line, sizeof line, "dev: %s asked of %08X (%s), %d arguments, argument 1 = %016llX",
                          site == g_has_tag ? "exclusive tag" : "any tag", key,
                          is_virtual_item(key) ? "NPC style" : is_other_characters_style_here(key) ? "other character's" : "game item", static_cast<int>(c->arg_count),
                          c->arg_count >= 2 ? static_cast<unsigned long long>(c->args[1]) : 0ull);
            g_dev_log(line);
        }
    }
    // ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_TAG(item, tag, 0) -> bool
    const bool mods = site == g_has_tag && (is_virtual_item(key) || is_other_characters_style_here(key));
    if (mods && c->arg_count >= 2 && c->result) {
        const uint32_t tag = low(c->args[1]);
        if (tag == kUltimateEditionTag || tag == kExclusiveTag || tag == kVintagePackTag) {
            c->result[0] = tag == kUltimateEditionTag ? 1 : 0;
            return;
        }
    }
    // Once an NPC style has UI data of its own (its name), the game answers for it itself.
    if (site == g_fillout_ui_data && npc_style_has_own_ui_data(key)) {
        g_orig[site](c);
        return;
    }
    const uint32_t tmpl = g_alias[site] && is_virtual_item(key) ? virtual_template(key) : 0;
    if (!tmpl) {
        if (g_dev_log && is_reset_item(key)) {
            static std::atomic<int> lines{0};
            g_orig[site](c);
            if (lines.fetch_add(1) < 60)
                g_dev_log(std::string("dev: remove tile: ") + kAliasSites[site].name + " left to the game -> " +
                          (c->result ? std::to_string(c->result[0]) : "no result"));
            return;
        }
        g_orig[site](c);
        return;
    }
    call_as(site, c, tmpl);
    if (g_dev_log && is_reset_item(key)) {
        static std::atomic<int> lines{0};
        if (lines.fetch_add(1) < 60)
            g_dev_log(std::string("dev: remove tile: ") + kAliasSites[site].name + " answered as item " +
                      std::to_string(tmpl) + " -> " + (c->result ? std::to_string(c->result[0]) : "no result"));
    }
    // Item info: cell 0 = sub-category << 32 | key, cell 3 = kit. Hand back the virtual key in both.
    if ((site == g_fillout_item_info || site == g_fillout_item_by_name) && c->arg_count >= 2 && c->args[1]) {
        auto* cells = reinterpret_cast<uint64_t*>(c->args[1]);
        if (low(cells[0]) == tmpl)
            cells[0] = with_low(cells[0], key);
        if (site == g_fillout_item_info && low(cells[3]) == tmpl)
            cells[3] = with_low(cells[3], key);
    }
}

// Who called a native: null for the game itself and for this mod, else the calling module's file name (another
// mod, or VISE on behalf of a script or plugin).
uintptr_t g_game_from = 0, g_game_to = 0;
const char* other_caller(void* return_address)
{
    const auto at = reinterpret_cast<uintptr_t>(return_address);
    if (at >= g_game_from && at < g_game_to)
        return nullptr;
    HMODULE caller = nullptr, self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       static_cast<LPCWSTR>(return_address), &caller);
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&other_caller), &self);
    if (caller == self)
        return nullptr;
    static thread_local char name[64];
    char path[MAX_PATH] = "";
    if (!caller || !GetModuleFileNameA(caller, path, sizeof path))
        return "code outside any module";
    const char* file = std::strrchr(path, '\\');
    std::snprintf(name, sizeof name, "%s", file ? file + 1 : path);
    return name;
}

template <size_t I>
void detour(NativeCallContext* c)
{
    void* const caller = __builtin_return_address(0);
    const HookTimer timer(Timed::ItemNatives);
    if (I == g_insert_outfit_item && c->arg_count >= 2 && c->args && (c->args[1] >> 32) == kKitRefTag)
        on_preview_kit(low(c->args[1]));
    // The tile that takes the mod's styles off has no kit: its preview is the look without the kept NPC styles.
    if (I == g_insert_outfit_item && c->arg_count >= 2 && c->args && (c->args[1] >> 32) == kKitRefTag &&
        is_reset_item(low(c->args[1]))) {
        on_preview_without_kept(low(c->args[0]));
        if (c->result)
            c->result[0] = 1;
        return;
    }
    // MISC::_DOES_KIT_EXIST(0, kit) -> bool. The shops list an item only when its kit (or an outfit of that name)
    // exists (shop script, item part of the menu's tree walk). The tile that takes the mod's styles off has none.
    if (I == g_kit_exists) {
        if (c->arg_count >= 2 && c->args && c->result && is_reset_item(low(c->args[1]))) {
            c->result[0] = 1;
            static std::atomic<int> lines{0};
            if (g_dev_log && lines.fetch_add(1) < 10)
                g_dev_log("dev: remove tile: its kit was asked for and answered as there");
            return;
        }
        g_orig[I](c);
        return;
    }
    if (I == g_validate_item_list && c->arg_count >= 2 && c->args)
        on_inventory_seen(low(c->args[0]));
    const bool tile_shown = I == g_validate_item_list && c->arg_count >= 2 && c->result &&
                            is_reset_item(last_previewed_kit()) && ms_since_last_preview() < 120000;
    const bool tile_listed = tile_shown && list_holds_reset_item(c->args[1]);
    if (tile_shown && g_dev_log) {
        static std::atomic<int> lines{0};
        if (lines.fetch_add(1) < 30)
            g_dev_log(std::string("dev: remove tile: a list was checked ") + std::to_string(ms_since_last_preview()) +
                      " ms after its preview, " + (tile_listed ? "it holds the tile" : "without the tile"));
    }
    // A check within a moment of the highlighting is the menu's own, nobody buys that fast.
    if (tile_listed && ms_since_last_preview() >= 700) {
        // Buying it: the mod does the work, the game books and charges nothing (any error ends the purchase). The
        // game validates other lists too while the tile is highlighted, so the list has to hold the tile.
        if (g_dev_log)
            g_dev_log("dev: remove tile: a list that holds it was handed in for a purchase");
        kept_styles_remove_all();
        c->result[0] = 1;
        on_purchase_checked(1);
        return;
    }
    call_with_alias(I, c);
    if (I == g_insert_outfit_item && c->arg_count >= 2 && c->args && (c->args[1] >> 32) == kKitRefTag)
        on_preview_collection(low(c->args[0]), low(c->args[1]));
    if (I == g_validate_item_list && c->arg_count >= 2 && c->result) {
        // INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST(inventory, item list*) -> error code, 0 = fine. Asked right before
        // a purchase; refuses pack and edition styles and NPC styles.
        const uint32_t error = low(c->result[0]);
        if (error != 0 && g_purchase_fix && g_purchase_fix(error))
            c->result[0] = 0;
        on_purchase_checked(low(c->result[0]));
    }
    if (I == g_apply_item_collection && c->arg_count >= 1 && c->result)
        on_purchase_applied(c->result[0] != 0);
    // The game puts a look on a ped (dressing from the inventory after a shop, wardrobe or cut-scene ...).
    if ((I == g_add_to_ped || I == g_apply_to_ped) && c->arg_count >= 2 && c->args)
        on_ped_dressed(c->args[0], c->args[1], other_caller(caller));
}

template <size_t... I>
constexpr auto make_detours(std::index_sequence<I...>)
{
    return std::array<Handler, sizeof...(I)>{&detour<I>...};
}

bool starts_with(const char* s, const char* prefix) { return std::strncmp(s, prefix, std::strlen(prefix)) == 0; }

} // namespace

int install_alias_hooks(uintptr_t base, std::string& details)
{
    static const auto detours = make_detours(std::make_index_sequence<kSites>{});
    {
        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        g_game_from = base;
        g_game_to = base + nt->OptionalHeader.SizeOfImage;
    }
    int hooked = 0;
    for (size_t i = 0; i < kSites; ++i) {
        const char* name = kAliasSites[i].name;
        g_alias[i] = starts_with(name, "ITEMDATABASE::") || starts_with(name, "INVENTORY::") ||
                     starts_with(name, "UNLOCK::");
        if (std::strcmp(name, "ITEMDATABASE::ITEMDATABASE_FILLOUT_ITEM_INFO") == 0)
            g_fillout_item_info = i;
        else if (std::strcmp(name, "ITEMDATABASE::ITEMDATABASE_FILLOUT_ITEM_BY_NAME") == 0)
            g_fillout_item_by_name = i;
        else if (std::strcmp(name, "MISC::_INSERT_OUTFIT_COLLECTION_ITEM") == 0)
            g_insert_outfit_item = i;
        else if (std::strcmp(name, "MISC::_GET_KIT_PROPERTY_VALUES") == 0)
            g_kit_props = i;
        else if (std::strcmp(name, "MISC::_DOES_KIT_EXIST") == 0)
            g_kit_exists = i;
        else if (std::strcmp(name, "INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST") == 0)
            g_validate_item_list = i;
        else if (std::strcmp(name, "INVENTORY::_INVENTORY_APPLY_ITEM_COLLECTION") == 0)
            g_apply_item_collection = i;
        else if (std::strcmp(name, "ITEMDATABASE::_ITEMDATABASE_FILLOUT_UI_DATA") == 0)
            g_fillout_ui_data = i;
        else if (std::strcmp(name, "ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_TAG") == 0)
            g_has_tag = i;
        else if (std::strcmp(name, "ITEMDATABASE::_ITEMDATABASE_DOES_ITEM_HAVE_ANY_TAG") == 0)
            g_has_any_tag = i;
        else if (std::strcmp(name, "INVENTORY::_ADD_INVENTORY_ITEM_TO_PED") == 0)
            g_add_to_ped = i;
        else if (std::strcmp(name, "INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED") == 0)
            g_apply_to_ped = i;
        const uintptr_t target = base + kAliasSites[i].rva;
        if (!is_native_handler(target, kAliasSites[i].hash))
            continue;
        void* trampoline = nullptr;
        if (MH_CreateHook(reinterpret_cast<void*>(target), reinterpret_cast<void*>(detours[i]), &trampoline) != MH_OK)
            continue;
        g_orig[i] = reinterpret_cast<Handler>(trampoline);
        if (MH_QueueEnableHook(reinterpret_cast<void*>(target)) == MH_OK)
            ++hooked;
    }
    details += "item natives: " + std::to_string(hooked) + " of " + std::to_string(kSites) + " hooked\n";
    return hooked;
}

void set_purchase_check_fix(bool (*fix)(uint32_t)) { g_purchase_fix = fix; }
void set_alias_developer_log(void (*log)(const std::string&)) { g_dev_log = log; }

} // namespace extshops
