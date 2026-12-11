#include "game_calls.hpp"

#include "game_image.hpp"

#include <vise.hpp>

#include <cstring>
#include <iterator>
#include <mutex>
#include <unordered_map>

namespace extshops {
namespace {

enum Call : size_t {
    kKitCategory,
    kRequestCollection,
    kCopyOutfit,
    kInsertItem,
    kRemoveItem,
    kGetAppearance,
    kRequestLoaded,
    kApplyRequest,
    kReleaseCollection,
    kCallCount
};

constexpr NativeSite kSites[kCallCount] = {
    {"MISC::_GET_KIT_CATEGORY", 0xDD880D8F2B9452E2ull, 0x03E862D0u},
    {"MISC::_REQUEST_OUTFIT_COLLECTION", 0xF3C87E2F9F2FF6B1ull, 0x03E8F4A0u},
    {"MISC::_COPY_PED_OUTFIT_TO_COLLECTION", 0xB50C7619AE6B8700ull, 0x03E83710u},
    {"MISC::_INSERT_OUTFIT_COLLECTION_ITEM", 0x702229C7017811F7ull, 0x03E82810u},
    {"MISC::_REMOVE_OUTFIT_COLLECTION_ITEM", 0x015459341C6A1F83ull, 0x03E8F0B0u},
    {"MISC::_GET_APPEARANCE_OF_OUTFIT_COLLECTION", 0xAFA09F8BEEEE7FB7ull, 0x03E84BB0u},
    {"MISC::_HAS_OUTFIT_REQUEST_LOADED", 0xFCB8DFE9665755DBull, 0x03E89020u},
    {"INVENTORY::_APPLY_INVENTORY_ITEM_TO_PED", 0x33E80177B03DA5B6ull, 0x03E82A30u},
    {"MISC::_RELEASE_OUTFIT_COLLECTION", 0x8D7FC24751107432ull, 0x03E8EE50u},
};
Handler g_handlers[kCallCount] = {};

// Loading an outfit collection's look: VISE::_LOAD_OUTFIT_COLLECTION (VISE 0.4.0 and newer), which finds the game's
// function by its code and switches itself off after a fault.
// On an older VISE the mod calls that game function itself: (collection, owner, on loaded, on failed) -> taken. The
// two callbacks are 32-byte delegates the game copies (all zero = none); owner 6 is what the game's scripts pass.
// Found and documented by the VISE project (MIT); checked by its code here.
constexpr char kViseCollectionLoad[] = "VISE::_LOAD_OUTFIT_COLLECTION";
const vise_host_api_v1* g_host = nullptr;
uint64_t g_vise_collection_load = 0;
constexpr uint32_t kCollectionLoadRva = 0x027993D0u;
constexpr uint8_t kCollectionLoadCode[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC,
                                           0x98, 0x00, 0x00, 0x00, 0x89, 0xCE, 0x48, 0x8D, 0x0D};
constexpr uint8_t kCollectionLoadOwner = 6;
using CollectionLoadFn = bool (*)(uint32_t collection, uint8_t owner, const void* on_loaded, const void* on_failed);
CollectionLoadFn g_collection_load = nullptr;

std::mutex g_category_mutex;
std::unordered_map<uint32_t, uint32_t> g_kit_categories;

// Calls a handler with up to 6 argument cells; the result cells are returned in `res`.
bool call(Call which, std::initializer_list<uint64_t> args, uint64_t (&res)[4])
{
    const Handler h = g_handlers[which];
    std::memset(res, 0, sizeof res);
    if (!h || args.size() > 6)
        return false;
    uint64_t a[6] = {};
    std::copy(args.begin(), args.end(), a);
    NativeCallContext c{a, res, static_cast<int32_t>(args.size()), 0};
    h(&c);
    return true;
}

bool call_bool(Call which, std::initializer_list<uint64_t> args)
{
    uint64_t res[4];
    return call(which, args, res) && (res[0] & 0xFF) != 0;
}

// The inventory natives the shops' "remove the mod's styles" tile uses. Not needed for anything else, so a build
// they do not match only loses that part.
enum InventoryCall : size_t { kItemQuantity, kGuidOfItem, kIsEquipped, kEquipByGuid, kIsMirroring, kRemoveKitFromPed, kInventoryCallCount };
constexpr NativeSite kInventorySites[kInventoryCallCount] = {
    {"INVENTORY::_INVENTORY_GET_ITEM_QUANTITY_WITH_ITEMID", 0x0368842118780FA2ull, 0x03E8A820u},
    {"INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID", 0xE7A37576779202C1ull, 0x03E8A200u},
    {"INVENTORY::INVENTORY_IS_INVENTORY_ITEM_EQUIPPED", 0x816B3FF0E9A2B799ull, 0x03E8A940u},
    {"INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID", 0x7AD89F2F8CBCEE1Dull, 0x03E89DC0u},
    {"INVENTORY::INVENTORY_IS_PLAYER_INVENTORY_MIRRORING_TRANSACTIONS", 0x5D62B2105F6B4819ull, 0x03E8AB80u},
    {"PED::_REMOVE_OUTFIT_KIT_FROM_PED", 0xD91AA37E72B91618ull, 0x03E8F1D0u},
};
// "Any slot" for INVENTORY_GET_GUID_FROM_ITEMID; with an empty parent guid the whole inventory is searched.
constexpr uint32_t kAnySlot = 0xA1212100u;
Handler g_inventory_handlers[kInventoryCallCount] = {};

bool call_inventory(InventoryCall which, std::initializer_list<uint64_t> args, uint64_t (&res)[4])
{
    std::memset(res, 0, sizeof res);
    if (!inventory_calls_ready() || args.size() > 6)
        return false;
    uint64_t a[6] = {};
    std::copy(args.begin(), args.end(), a);
    NativeCallContext c{a, res, static_cast<int32_t>(args.size()), 0};
    g_inventory_handlers[which](&c);
    return true;
}

} // namespace

bool inventory_calls_ready()
{
    for (const Handler h : g_inventory_handlers)
        if (!h)
            return false;
    return true;
}

uint32_t inventory_item_count(uint32_t inventory, uint32_t item)
{
    uint64_t res[4];
    return call_inventory(kItemQuantity, {inventory, item, 1}, res) ? static_cast<uint32_t>(res[0]) : 0;
}

// The guid of the first item with this key anywhere in the inventory.
bool guid_of_item(uint32_t inventory, uint32_t item, uint64_t (&guid)[2])
{
    uint64_t parent[2] = {0, 0};
    uint64_t res[4];
    guid[0] = guid[1] = 0;
    return call_inventory(kGuidOfItem,
                          {inventory, reinterpret_cast<uint64_t>(&parent[0]), item, kAnySlot,
                           reinterpret_cast<uint64_t>(&guid[0])},
                          res) &&
           (res[0] & 0xFF) != 0 && (guid[0] != 0 || guid[1] != 0);
}

// The item object's "equipped" bit (byte +0x44, bit 0: what the game's own equip function 0x3EABAB0 compares),
// read the way that function finds the object: inventory object, id from the guid, item by id.
// -1: not found. INVENTORY_IS_INVENTORY_ITEM_EQUIPPED answers something else (a slot, not a yes or no).
int inventory_item_equipped(uint32_t inventory, uint32_t item)
{
    constexpr uintptr_t kManagerPtr = 0x0A922BD8, kInventoryOf = 0x00B44D50, kIdInit = 0x050E1440,
                        kIdOfGuid = 0x010FF7B0, kItemOfId = 0x054164A0;
    const uintptr_t base = find_game_image();
    uint64_t guid[2];
    if (!base || !guid_of_item(inventory, item, guid))
        return -1;
    void* manager = *reinterpret_cast<void**>(base + kManagerPtr);
    auto* inv = manager ? reinterpret_cast<uint8_t* (*)(void*, uint32_t)>(base + kInventoryOf)(manager, inventory) : nullptr;
    if (!inv)
        return -1;
    uint64_t id[2] = {0, 0};
    reinterpret_cast<void (*)(uint64_t*, uint32_t)>(base + kIdInit)(id, 0);
    reinterpret_cast<void (*)(const uint64_t*, uint64_t*)>(base + kIdOfGuid)(guid, id);
    uint8_t* list = *reinterpret_cast<uint8_t**>(inv + 0x10);
    const uint8_t* found =
        list ? reinterpret_cast<const uint8_t* (*)(uint32_t, void*, const uint64_t*)>(base + kItemOfId)(
                   *reinterpret_cast<uint32_t*>(list + 0x60), *reinterpret_cast<void**>(list + 0x68), id) :
               nullptr;
    return found ? found[0x44] & 1 : -1;
}

bool inventory_item_worn(uint32_t inventory, uint32_t item) { return inventory_item_equipped(inventory, item) == 1; }

// A style stays in the inventory for good (the game's removal takes other kinds of items only); what the game does
// with one is equip it or not: _INVENTORY_EQUIP_ITEM_WITH_GUID(inventory, guid*, equipped, reason) -> request.
TakeOff take_off_inventory_item(uint32_t inventory, uint32_t item, int64_t* game_answer)
{
    constexpr uint32_t kUnequipReason = 0x5FC0CEBBu; // the script's unequip action carries this
    if (game_answer)
        *game_answer = -1;
    if (!inventory_calls_ready())
        return TakeOff::CallsMissing;
    uint64_t guid[2], res[4];
    if (!guid_of_item(inventory, item, guid))
        return TakeOff::NotFound;
    if (inventory_item_equipped(inventory, item) == 0)
        return TakeOff::NotWorn;
    if (!call_inventory(kEquipByGuid, {inventory, reinterpret_cast<uint64_t>(&guid[0]), 0, kUnequipReason}, res))
        return TakeOff::CallsMissing;
    if (game_answer)
        *game_answer = static_cast<int64_t>(static_cast<int32_t>(res[0]));
    return TakeOff::Asked;
}

bool remove_kit_from_ped(EntityHandle ped, uint32_t kit)
{
    uint64_t res[4];
    return kit && call_inventory(kRemoveKitFromPed, {ped.lo, ped.hi, kit}, res);
}

bool inventory_mirrors_transactions()
{
    uint64_t res[4];
    return call_inventory(kIsMirroring, {}, res) && (res[0] & 0xFF) != 0;
}

bool put_on_inventory_item(uint32_t inventory, uint32_t item, int64_t* game_answer)
{
    constexpr uint32_t kEquipReason = 0xC2BB4AFAu; // the script's own equip call passes this
    if (game_answer)
        *game_answer = -1;
    uint64_t guid[2], res[4];
    if (!inventory_calls_ready() || !guid_of_item(inventory, item, guid) ||
        !call_inventory(kEquipByGuid, {inventory, reinterpret_cast<uint64_t>(&guid[0]), 1, kEquipReason}, res))
        return false;
    if (game_answer)
        *game_answer = static_cast<int64_t>(static_cast<int32_t>(res[0]));
    return true;
}

bool resolve_game_calls(uintptr_t image_base, std::string& details)
{
    for (size_t i = 0; i < kInventoryCallCount; ++i) {
        const uintptr_t at = image_base + kInventorySites[i].rva;
        if (is_native_handler(at, kInventorySites[i].hash))
            g_inventory_handlers[i] = reinterpret_cast<Handler>(at);
        else
            details += std::string(kInventorySites[i].name) + ": handler does not match this game build\n";
    }
    bool all = true;
    for (size_t i = 0; i < kCallCount; ++i) {
        const uintptr_t at = image_base + kSites[i].rva;
        if (is_native_handler(at, kSites[i].hash)) {
            g_handlers[i] = reinterpret_cast<Handler>(at);
        } else {
            details += std::string(kSites[i].name) + ": handler does not match this game build\n";
            all = false;
        }
    }
    g_vise_collection_load = 0;
    if (g_host && vise::Host(g_host).resolve_native_name(kViseCollectionLoad, &g_vise_collection_load) != VISE_OK)
        g_vise_collection_load = 0;
    const void* load = reinterpret_cast<const void*>(image_base + kCollectionLoadRva);
    if (std::memcmp(load, kCollectionLoadCode, sizeof kCollectionLoadCode) == 0)
        g_collection_load = reinterpret_cast<CollectionLoadFn>(image_base + kCollectionLoadRva);
    if (g_vise_collection_load) {
        details += "outfit collection load: VISE::_LOAD_OUTFIT_COLLECTION\n";
    } else if (g_collection_load) {
        details += "outfit collection load: the game's function (this VISE has no VISE::_LOAD_OUTFIT_COLLECTION)\n";
    } else {
        details += "outfit collection load: not offered by VISE, and the code does not match this game build\n";
        all = false;
    }
    return all;
}

uint32_t kit_category(uint32_t kit)
{
    {
        std::lock_guard<std::mutex> g(g_category_mutex);
        const auto it = g_kit_categories.find(kit);
        if (it != g_kit_categories.end())
            return it->second;
    }
    uint64_t res[4];
    if (!call(kKitCategory, {kit}, res))
        return 0;
    const uint32_t cat = static_cast<uint32_t>(res[0]);
    if (!cat)
        return 0; // not remembered: the kit store may not have it yet
    std::lock_guard<std::mutex> g(g_category_mutex);
    g_kit_categories.emplace(kit, cat);
    return cat;
}

uint32_t request_outfit_collection()
{
    uint64_t res[4];
    return call(kRequestCollection, {}, res) ? static_cast<uint32_t>(res[0]) : 0;
}

bool copy_ped_to_collection(EntityHandle ped, uint32_t coll)
{
    return call_bool(kCopyOutfit, {ped.lo, ped.hi, coll});
}

bool insert_kit(uint32_t coll, uint32_t kit)
{
    return kit && call_bool(kInsertItem, {coll, (uint64_t(kKitRefTag) << 32) | kit});
}

bool remove_collection_item(uint32_t coll, uint32_t item) { return call_bool(kRemoveItem, {coll, item}); }

void set_game_calls_host(const vise_host_api_v1* host) { g_host = host; }

bool load_outfit_collection(uint32_t coll)
{
    if (g_vise_collection_load) {
        vise_native_ctx_v1 c{};
        c.size = sizeof c;
        c.arg_count = 1;
        c.args[0] = coll;
        if (vise::Host(g_host).invoke_native(g_vise_collection_load, &c) == VISE_OK)
            return (c.returns[0] & 0xFF) != 0;
        // Not callable right now (no script thread): the game's function below needs none.
    }
    if (!g_collection_load)
        return false;
    alignas(32) const unsigned char on_loaded[32]{};
    alignas(32) const unsigned char on_failed[32]{};
    return g_collection_load(coll, kCollectionLoadOwner, on_loaded, on_failed);
}

OutfitRequest outfit_request(uint32_t coll)
{
    uint64_t res[4];
    if (!call(kGetAppearance, {coll}, res))
        return {};
    return {res[0], res[1] & 0xFFFFFFFFull};
}

bool outfit_request_loaded(const OutfitRequest& r) { return call_bool(kRequestLoaded, {r.lo, r.hi}); }

bool apply_outfit_request(EntityHandle ped, const OutfitRequest& r)
{
    return call_bool(kApplyRequest, {ped.lo, ped.hi, r.lo, r.hi, 0});
}

void release_outfit_collection(uint32_t coll)
{
    uint64_t res[4];
    call(kReleaseCollection, {coll}, res);
}

bool kit_in_store_now(uint32_t kit)
{
    uint64_t res[4];
    return call(kKitCategory, {kit}, res) && static_cast<uint32_t>(res[0]) != 0;
}

bool outfit_calls_ready()
{
    for (size_t i = kRequestCollection; i < kCallCount; ++i)
        if (!g_handlers[i])
            return false;
    return g_vise_collection_load || g_collection_load != nullptr;
}

} // namespace extshops
