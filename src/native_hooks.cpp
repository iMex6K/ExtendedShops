#include "native_hooks.hpp"

#include "game_image.hpp"
#include "hair_items.hpp"
#include "hair_keeper.hpp"
#include "native_trace.hpp"
#include "list_probe.hpp"
#include "virtual_hair.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"

#include <MinHook.h>

#include <algorithm>
#include <atomic>
#include <cstring>
#include <cstdio>
#include <iterator>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace allstyles {
namespace {

// What the game hands every native handler (as VISE's core defines it).
struct NativeCallContext {
    uint64_t* args;
    uint64_t* result;
    int32_t arg_count; // negative: the caller only asks for the native's hash
    int32_t reserved;
};
using Handler = void (*)(NativeCallContext*);

// Natives of build 1.0.2.1 (hash and handler RVA from VISE's natives.1.0.2.1.json).
struct NativeSite {
    const char* name;
    uint64_t hash;
    uint32_t rva;
};
constexpr NativeSite kIsSourceListItem{"ITEMDATABASE::_ITEMDATABASE_IS_SOURCE_LIST_ITEM", 0xD790C2F4B1F419C5ull,
                                       0x03E8E090u};
constexpr NativeSite kGetItemSourceList{"ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SOURCE_LIST", 0x8BFBFDE2CEE11699ull,
                                        0x03E8DC00u};
constexpr NativeSite kUnlockIsUnlocked{"UNLOCK::UNLOCK_IS_UNLOCKED", 0x49FBF18A3B499F38ull, 0x044CB870u};
constexpr NativeSite kUnlockIsVisible{"UNLOCK::UNLOCK_IS_VISIBLE", 0x8A50F6947A775EB4ull, 0x044CB930u};
constexpr NativeSite kUnlockFlagSet{"UNLOCK::UNLOCK_IS_UNLOCK_FLAG_SET", 0xF79734D90E203BC7ull, 0x044CB810u};
constexpr NativeSite kUnlockLootable{"UNLOCK::_UNLOCK_IS_LOOTABLE", 0xF99FAF219940E681ull, 0x044CB750u};
constexpr NativeSite kGetItemSetEntries{"ITEMDATABASE::_ITEMDATABASE_GET_ITEM_SET_ENTRIES", 0x5A40EA054C33F259ull,
                                        0x03E8DA00u};

StyleRules* g_rules = nullptr;
Handler g_orig_source_list = nullptr;
Handler g_orig_get_list = nullptr;
void (*g_log)(const std::string&) = nullptr;
Handler g_orig_unlocked = nullptr;
Handler g_orig_visible = nullptr;
Handler g_orig_flag_set = nullptr;
Handler g_orig_lootable = nullptr;
Handler g_orig_set_entries = nullptr;
bool g_minhook_ready = false;

bool answer(const NativeCallContext* c) { return (c->result[0] & 0xFF) != 0; }
uint32_t arg_u32(const NativeCallContext* c, int i) { return static_cast<uint32_t>(c->args[i]); }

// IS_SOURCE_LIST_ITEM(u32 item, u32 list, u32, u32, u32) -> bool
void detour_source_list(NativeCallContext* c)
{
    g_orig_source_list(c);
    if (c->arg_count < 2)
        return;
    const bool game = answer(c);
    probe_source_list_query(arg_u32(c, 1), arg_u32(c, 0), game);
    if (g_rules->on_source_list_query(arg_u32(c, 0), arg_u32(c, 1), game) != game)
        c->result[0] = 1;
}

// What GET_ITEM_SOURCE_LIST writes to its second argument (handler 0x143E9B900).
struct SourceListOut {
    uint32_t key;
    uint32_t pad;
    const ListEntry* entries;
    uint32_t count;
    uint32_t stride; // 8
};

// Research aid: every list a shop fetches, once, with its first items (AllStyles.log).
void log_list_once(uint32_t list, const SourceListOut* out)
{
    static std::mutex m;
    static std::unordered_set<uint32_t> seen;
    {
        std::lock_guard<std::mutex> g(m);
        if (seen.size() >= 600 || !seen.insert(list).second)
            return;
    }
    if (!g_log)
        return;
    char line[256];
    int n = std::snprintf(line, sizeof line, "list 0x%08X: %u items:", list, out->count);
    for (uint32_t i = 0; i < out->count && i < 6 && n > 0 && n < 200; ++i) {
        const uint32_t item = static_cast<uint32_t>(out->entries[i]);
        n += std::snprintf(line + n, sizeof line - n, " %08X%s", item, g_rules->is_style_item(item) ? "*" : "");
    }
    g_log(line);
}

// GET_ITEM_SOURCE_LIST(u32 list, SourceListOut* out, u32) -> bool
void detour_get_list(NativeCallContext* c)
{
    g_orig_get_list(c);
    if (c->arg_count < 2 || !answer(c) || !c->args[1])
        return;
    auto* out = reinterpret_cast<SourceListOut*>(c->args[1]);
    if (out->stride != sizeof(ListEntry) || !out->entries)
        return;
    const uint32_t list = arg_u32(c, 0);
    log_list_once(list, out);
    if (const std::vector<ListEntry>* longer = g_rules->on_source_list(list, out->entries, out->count)) {
        out->entries = longer->data();
        out->count = static_cast<uint32_t>(longer->size());
    }
}

// UNLOCK_IS_UNLOCKED / UNLOCK_IS_VISIBLE(u32 unlock_id, u32) -> bool
void force_unlock(const char* native, NativeCallContext* c);

void detour_unlocked(NativeCallContext* c)
{
    g_orig_unlocked(c);
    if (c->arg_count >= 1)
        probe_unlock_query(arg_u32(c, 0), answer(c));
    force_unlock("unlocked", c);
}

void force_unlock(const char* native, NativeCallContext* c)
{
    if (c->arg_count < 1)
        return;
    if (g_rules->on_unlock_query(arg_u32(c, 0), answer(c)))
        c->result[0] = 1;
    else if (!answer(c))
        probe_unlock_still_locked(native, arg_u32(c, 0));
}

void detour_visible(NativeCallContext* c)
{
    g_orig_visible(c);
    force_unlock("visible", c);
}

// UNLOCK_IS_UNLOCK_FLAG_SET / _UNLOCK_IS_LOOTABLE(u32 unlock_id, u32) -> bool: the other two lock reasons a
// shop checks (flags 8 and 16 of its lock test).
void detour_flag_set(NativeCallContext* c)
{
    g_orig_flag_set(c);
    force_unlock("flag_set", c);
}

void detour_lootable(NativeCallContext* c)
{
    g_orig_lootable(c);
    force_unlock("lootable", c);
}

// What GET_ITEM_SET_ENTRIES returns: a view of one node of a shop type's category tree (handler 0x143E9BF10).
struct SetEntry {
    uint32_t item;
    uint32_t fields[5];
};
static_assert(sizeof(SetEntry) == 24);
struct SetEntrySpan {
    const SetEntry* entries;
    uint32_t count;
    uint32_t stride; // 24
};

// Merged nodes stay alive for the whole session: scripts copy the entries but may keep the view a while.
std::mutex g_merged_mutex;
std::unordered_map<uint64_t, std::vector<SetEntry>> g_merged;
std::unordered_set<uint64_t> g_incomplete_lists;          // built while kit categories were missing
std::vector<std::vector<SetEntry>> g_retired_lists;        // replaced lists, kept alive for the game's spans

// GET_ITEM_SET_ENTRIES(u32 shop_type, u32 node, i32) -> span. With "other character's styles" on, a node also
// gets the entries of the same node of the other character's shop type (both trees share node keys). With NPC
// styles on, a barber's Hairstyle/Special node gets the NPC hairstyles, and every node of a style shop gets the NPC
// styles whose kit category one of its items has (NPC tattoos next to the tattoos of the same kind, and so on).
constexpr uint32_t kBarberJason = 0x50D3744Eu;
constexpr uint32_t kBarberLucia = 0x1546FB62u;
constexpr uint32_t kStyleShopTypes[] = {kBarberJason, kBarberLucia, 0x3C360116u, 0x5552F91Cu, 0x817A7937u};
constexpr uint32_t kHairstyleSpecialNode = 0x7A9FF002u; // Hairstyle / Special, in both barbers' trees

// MISC::_GET_KIT_CATEGORY(u32 kit) -> u32, asked straight from the game's handler and remembered.
Handler g_kit_category_handler = nullptr;
std::mutex g_category_mutex;
std::unordered_map<uint32_t, uint32_t> g_kit_categories;

uint32_t kit_category(uint32_t kit)
{
    if (!g_kit_category_handler)
        return 0;
    {
        std::lock_guard<std::mutex> g(g_category_mutex);
        const auto it = g_kit_categories.find(kit);
        if (it != g_kit_categories.end())
            return it->second;
    }
    uint64_t args[2] = {kit, 0};
    uint64_t res[4] = {};
    NativeCallContext c{args, res, 1, 0};
    g_kit_category_handler(&c);
    const uint32_t cat = static_cast<uint32_t>(res[0]);
    if (!cat)
        return 0; // not cached: the kit store may not be loaded yet
    std::lock_guard<std::mutex> g(g_category_mutex);
    g_kit_categories.emplace(kit, cat);
    return cat;
}

const AppearanceItem* appearance_item(uint32_t key)
{
    const auto* it = std::lower_bound(std::begin(kAppearanceItems), std::end(kAppearanceItems), key,
                                      [](const AppearanceItem& a, uint32_t k) { return a.hash < k; });
    return it != std::end(kAppearanceItems) && it->hash == key ? it : nullptr;
}

// Same kind of style for templates and shop lists: kit category, and for tattoos also the body zone (sub page),
// so an NPC back tattoo lands in the back list and borrows a back tattoo's item data (camera, pose).
uint64_t style_slot(uint32_t cat, const AppearanceItem* a)
{
    const bool zoned = a && a->group == StyleGroup::Tattoos;
    return (uint64_t(cat) << 8) | (zoned ? a->sub_page : 0xFFu);
}

// Z-ROX group and page of an item, for kinds whose pages tell the kinds apart (beards vs. beard colours ...).
// Tattoo pages do not match the shop's zones and piercings have no pages, so those go by kit category only.
uint32_t page_slot(const AppearanceItem* a)
{
    if (!a || a->group == StyleGroup::Tattoos || a->group == StyleGroup::Piercings)
        return 0;
    return 0x10000u | (static_cast<uint32_t>(a->group) << 8) | a->sub_page;
}

// Adds the NPC styles of the categories this node's items have; returns how many. Kit categories stream in late,
// so where they are not known yet (for the list's items or the NPC style), the Z-ROX group and page decide, and
// `incomplete` tells the caller to put the list together again next time.
// Shop lists whose items are not in the Z-ROX table (and whose kits the kit store often does not hold), with the
// Z-ROX pages of their kind. Node keys and labels from catalog_shop_sp and idb_shop_menu (barber, Facial Hair Style
// / Standard and Facial Hair Color).
struct NodeKind {
    uint32_t node;
    StyleGroup group;
    uint8_t pages[2];
};
constexpr NodeKind kNodeKinds[] = {
    {0x9D468CD0u, StyleGroup::FacialHair, {3, 5}}, // beards, moustaches
    {0x3F76EDD7u, StyleGroup::FacialHair, {4, 6}}, // beard colours, moustache colours
};

size_t add_npc_styles(std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have, size_t own, uint32_t node,
                      uint32_t studio, bool& incomplete)
{
    incomplete = false;
    std::unordered_map<uint32_t, SetEntry> page_model; // group/page -> first real entry of it
    for (size_t i = 0; i < own; ++i) {
        if (const uint32_t p = page_slot(appearance_item(merged[i].item)))
            page_model.emplace(p, merged[i]);
        if (!kit_category(merged[i].item))
            incomplete = true;
    }
    if (own)
        for (const NodeKind& k : kNodeKinds)
            if (k.node == node)
                for (uint8_t page : k.pages) {
                    const AppearanceItem a{0, k.group, page};
                    page_model.emplace(page_slot(&a), merged[0]);
                }
    // The node's tattoo zone: from those of its items the appearance table knows (all items of a node share it).
    const AppearanceItem* zone_item = nullptr;
    for (size_t i = 0; i < own && !zone_item; ++i) {
        const AppearanceItem* a = appearance_item(merged[i].item);
        if (a && a->group == StyleGroup::Tattoos)
            zone_item = a;
    }
    std::unordered_map<uint64_t, SetEntry> model_of; // style slot -> first real entry of it
    for (size_t i = 0; i < own; ++i) {
        const uint32_t cat = kit_category(merged[i].item);
        if (!cat)
            continue;
        const AppearanceItem* a = appearance_item(merged[i].item);
        model_of.emplace(style_slot(cat, a ? a : zone_item), merged[i]);
        model_of.emplace(style_slot(cat, nullptr), merged[i]); // for nodes whose zone is not known
    }
    if (model_of.empty() && page_model.empty())
        return 0;
    if (g_log) { // research: which kit categories a list has
        std::string cats;
        std::unordered_set<uint32_t> seen;
        for (size_t i = 0; i < own; ++i) {
            const uint32_t c = kit_category(merged[i].item);
            if (c && seen.insert(c).second) {
                char b[16];
                std::snprintf(b, sizeof b, " %08X", c);
                cats += b;
            }
        }
        g_log("  list categories:" + cats);
    }
    size_t added = 0;
    for (size_t i = 0; i < std::size(kVirtualStyleKits); ++i) {
        const uint32_t kit = kVirtualStyleKits[i].hash;
        const uint32_t cat = kit_category(kit);
        // The appearance table's zones of NPC tattoos do not match the shop's (no NPC tattoo has the back's
        // zone), so NPC styles go by kind only.
        const SetEntry* model = nullptr;
        if (cat) {
            const auto m = model_of.find(style_slot(cat, nullptr));
            if (m != model_of.end())
                model = &m->second;
        }
        if (!model && (!cat || model_of.empty())) {
            const auto p = page_model.find(page_slot(&kVirtualStyleKits[i]));
            if (p != page_model.end())
                model = &p->second;
        }
        if (!model || !have.insert(kit).second)
            continue;
        set_style_template(i, model->item);
        if (studio) // camera and pose of the list's own item of that kind (a nose piercing's for a nose piercing)
            set_pose_stand_in(studio, kit, model->item);
        SetEntry e = *model;
        e.item = kit;
        merged.push_back(e);
        ++added;
    }
    return added;
}

// Research: which NPC face tattoos (Z-ROX page 20) the game has loaded right now, with their kit category. They
// come only with certain NPCs (gang members), see research/npc_kits.cpp.
void log_face_tattoos()
{
    if (!g_log)
        return;
    static uint64_t last_ms = 0;
    const uint64_t now = GetTickCount64();
    if (now - last_ms < 5000)
        return;
    last_ms = now;
    std::string line;
    int n = 0;
    for (const AppearanceItem& v : kVirtualStyleKits) {
        if (v.group != StyleGroup::Tattoos || v.sub_page != 20)
            continue;
        ++n;
        if (const uint32_t cat = kit_category(v.hash)) {
            char b[32];
            std::snprintf(b, sizeof b, " %08X:%08X", v.hash, cat);
            line += b;
        }
    }
    g_log("face tattoos loaded (kit:category) of " + std::to_string(n) + ":" + (line.empty() ? " none" : line));
}

// Tattoo studios: Head & Neck and its "Signature" list. The NPC face tattoos have kit categories no studio list
// has, so they are added to that list by hand, but only when it is opened from Head & Neck (other zones may use
// the same node key).
constexpr uint32_t kHeadNeckNode = 0x3F83FAF0u;
constexpr uint32_t kHeadSignatureNode = 0x75BFC66Bu;
std::atomic<uint32_t> g_last_studio_node{0};

// NPC face tattoos the game has loaded right now (they come with certain NPCs, so this grows while playing).
std::vector<uint32_t> loaded_face_tattoos()
{
    std::vector<uint32_t> out;
    for (const AppearanceItem& v : kVirtualStyleKits)
        if (v.group == StyleGroup::Tattoos && v.sub_page == 20 && kit_category(v.hash))
            out.push_back(v.hash);
    return out;
}

// Adds the loaded face tattoos to a Head & Neck list; each borrows the list's first item (pose, camera, price).
size_t add_face_tattoos(uint32_t studio, std::vector<SetEntry>& merged, std::unordered_set<uint32_t>& have,
                        const std::vector<uint32_t>& faces)
{
    if (merged.empty())
        return 0;
    const SetEntry model = merged.front();
    size_t added = 0;
    for (uint32_t kit : faces) {
        if (!have.insert(kit).second)
            continue;
        set_style_template_by_kit(kit, model.item);
        set_pose_stand_in(studio, kit, model.item);
        SetEntry e = model;
        e.item = kit;
        merged.push_back(e);
        ++added;
    }
    return added;
}

void detour_set_entries(NativeCallContext* c)
{
    g_orig_set_entries(c);
    if (c->arg_count < 2 || !c->result)
        return;
    auto* span = reinterpret_cast<SetEntrySpan*>(c->result);
    if (span->stride != sizeof(SetEntry))
        return;
    const uint32_t type = arg_u32(c, 0);
    const uint32_t node = arg_u32(c, 1);
    const uint32_t partner = g_rules->partner_type(type);
    const bool barber = type == kBarberJason || type == kBarberLucia;
    if (barber)
        hair_keeper_barber_opened(type);
    const bool tattoo_studio = type == 0x3C360116u || type == 0x5552F91Cu;
    bool face_list = false;
    if (tattoo_studio) {
        set_current_studio(type);
        log_face_tattoos();
        face_list = node == kHeadSignatureNode && g_last_studio_node.load() == kHeadNeckNode;
        g_last_studio_node.store(node);
    }
    else if (std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), type) != std::end(kStyleShopTypes))
        set_current_studio(0);
    const bool style_shop = std::find(std::begin(kStyleShopTypes), std::end(kStyleShopTypes), type) !=
                            std::end(kStyleShopTypes);
    const bool npc = style_shop && g_rules->settings().enabled && g_rules->settings().npc_hair && span->entries &&
                     span->count > 0;
    const bool npc_hair = npc && barber && node == kHairstyleSpecialNode;
    if (npc_hair)
        set_hair_template(span->entries[0].item); // this barber's own Special hairstyle stands in
    face_list = face_list && npc;
    if (!partner && !npc)
        return;
    const uint64_t key = ((static_cast<uint64_t>(type) << 32) | node) ^ (partner ? 0x8000000000000000ull : 0) ^
                         (npc ? 0x4000000000000000ull : 0) ^ (face_list ? 0x2000000000000000ull : 0);
    const std::vector<uint32_t> faces = face_list ? loaded_face_tattoos() : std::vector<uint32_t>{};
    std::lock_guard<std::mutex> g(g_merged_mutex);
    auto it = g_merged.find(key);
    if (it != g_merged.end()) {
        // Put together again when kit data was missing last time, or more face tattoos have loaded since. The old
        // list stays allocated: the game may still read the span it was given.
        static std::unordered_map<uint64_t, int> rebuilds;
        bool rebuild = g_incomplete_lists.count(key) != 0 && ++rebuilds[key] <= 20;
        if (face_list) {
            static std::unordered_map<uint64_t, size_t> face_counts;
            size_t& known = face_counts[key];
            if (faces.size() != known) {
                known = faces.size();
                rebuild = true;
            }
        }
        if (rebuild) {
            g_retired_lists.push_back(std::move(it->second));
            g_merged.erase(it);
            it = g_merged.end();
        }
    }
    if (it == g_merged.end()) {
        std::vector<SetEntry> merged(span->entries, span->entries + (span->entries ? span->count : 0));
        std::unordered_set<uint32_t> have;
        for (const SetEntry& e : merged)
            have.insert(e.item);
        if (partner) {
            uint64_t args[3] = {partner, node, c->arg_count > 2 ? c->args[2] : 0};
            uint64_t res[4] = {};
            NativeCallContext pc{args, res, 3, 0};
            g_orig_set_entries(&pc);
            const auto* other = reinterpret_cast<const SetEntrySpan*>(res);
            const bool studio = type == 0x3C360116u || type == 0x5552F91Cu; // tattoo studios (Lucia, Jason)
            if (other->entries && other->stride == sizeof(SetEntry))
                for (uint32_t i = 0; i < other->count; ++i)
                    if (have.insert(other->entries[i].item).second) {
                        merged.push_back(other->entries[i]);
                        if (studio && span->entries && span->count > 0) {
                            // Pose: an own tattoo of the same position if there is one, else the list's first.
                            uint32_t own_item = span->entries[0].item;
                            const uint32_t cat = kit_category(other->entries[i].item);
                            for (uint32_t k = 0; cat && k < span->count; ++k)
                                if (kit_category(span->entries[k].item) == cat) {
                                    own_item = span->entries[k].item;
                                    break;
                                }
                            set_pose_stand_in(type, other->entries[i].item, own_item);
                        }
                    }
        }
        const size_t own = merged.size();
        size_t hair_count = 0;
        if (npc_hair) {
            const SetEntry model = span->entries[0];
            for (uint32_t kit : kVirtualHairKits)
                if (have.insert(kit).second) {
                    SetEntry e = model;
                    e.item = kit;
                    merged.push_back(e);
                    ++hair_count;
                }
        }
        bool incomplete = false;
        size_t style_count = npc ? add_npc_styles(merged, have, own, node, tattoo_studio ? type : 0, incomplete) : 0;
        if (incomplete)
            g_incomplete_lists.insert(key);
        else
            g_incomplete_lists.erase(key);
        if (face_list)
            style_count += add_face_tattoos(type, merged, have, faces);
        it = g_merged.emplace(key, std::move(merged)).first;
        if (g_log) {
            char line[220];
            std::snprintf(line, sizeof line,
                          "node %08X of %08X: %u own -> %zu (other character %s, NPC hair %zu, other NPC styles %zu)",
                          node, type, span->count, it->second.size(), partner ? "on" : "off", hair_count, style_count);
            g_log(line);
        }
    }
    if (!it->second.empty()) {
        span->entries = it->second.data();
        span->count = static_cast<uint32_t>(it->second.size());
    }
}

// ENTITY::GET_ENTITY_MODEL(entity) -> u32, asked straight from the game's handler.
Handler g_entity_model_handler = nullptr;
uint32_t entity_model(uint64_t entity)
{
    if (!g_entity_model_handler)
        return 0;
    uint64_t args[2] = {entity, 0};
    uint64_t res[4] = {};
    NativeCallContext c{args, res, 1, 0};
    g_entity_model_handler(&c);
    return static_cast<uint32_t>(res[0]);
}

// MISC::_INSERT_OUTFIT_COLLECTION_ITEM(collection, 0x44E21C90 << 32 | kit) -> bool, through the game's handler.
Handler g_insert_item_handler = nullptr;
bool insert_kit(uint64_t collection, uint32_t kit)
{
    if (!g_insert_item_handler)
        return false;

    uint64_t args[2] = {collection, (0x44E21C90ull << 32) | kit};
    uint64_t res[4] = {};
    NativeCallContext c{args, res, 2, 0};
    g_insert_item_handler(&c);
    return (res[0] & 0xFF) != 0;
}

// A purchase the game refuses in _INVENTORY_VALIDATE_ITEM_LIST (pack and edition styles): let it go ahead when the
// item list holds a real style item. The list's layout is not known, so its first words are searched for one. NPC
// styles are left refused: the inventory cannot hold an item the database does not know (hair_keeper.hpp keeps
// NPC hairstyles instead).
bool validate_item_list_fix(const void* list, uint32_t error)
{
    const RuleSettings& s = g_rules->settings();
    if (!list || !s.enabled || !s.unlock_locked_styles)
        return false;
    // The list holds no item key (only pointers), so the item being bought is the one the shop previews.
    const uint32_t item = last_previewed_kit();
    const bool npc = item && is_virtual_item(item);
    const bool allow = item && g_rules->is_style_item(item) &&
                       (!npc || s.force_npc_purchase || s.book_npc_hair);
    if (g_log) {
        char line[160];
        std::snprintf(line, sizeof line, "purchase check %08X for previewed %08X -> %s", error, item,
                      allow ? "allowed" : "left refused");
        g_log(line);
    }
    return allow;
}

// The game's transaction check "is this unlock flag satisfied" (item or required unlock, flag byte, transaction).
// Both refusals of pack and edition styles come from here: B1362542 when the bought item itself is not unlocked for
// purchase, 1AE73071 when a required unlock (the pack or edition) is missing. _INVENTORY_APPLY_ITEM_COLLECTION runs
// the same check again, so forcing only the VALIDATE result books nothing. While a style shop previews a real style
// item (last preview at most kPurchaseWindowMs ago), a refusal is turned into a pass.
constexpr uint32_t kUnlockCheckRva = 0x02EC3CA0u;
constexpr uint8_t kUnlockCheckPrologue[] = {0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x98, 0x00, 0x00, 0x00};
constexpr uint64_t kPurchaseWindowMs = 120000;
using UnlockCheckFn = bool (*)(uint32_t id, const uint8_t* flag, void* transaction);
UnlockCheckFn g_orig_unlock_check = nullptr;
std::atomic<uint32_t> g_unlock_logged{0};

bool detour_unlock_check(uint32_t id, const uint8_t* flag, void* transaction)
{
    const bool ok = g_orig_unlock_check(id, flag, transaction);
    if (ok || !g_rules)
        return ok;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.unlock_locked_styles)
        return ok;
    // A booked NPC style carries the "not unlocked" flag of the real item it copies. The game checks it again when
    // a save is loaded and drops the item, so for NPC styles it always passes.
    if (s.book_npc_hair && is_virtual_item(id)) {
        static std::atomic<uint32_t> logged{0};
        if (g_log && ms_since_last_preview() > kPurchaseWindowMs && logged.fetch_add(1) < 50) {
            char line[120];
            std::snprintf(line, sizeof line, "unlock check of NPC style %08X (flag %u) refused -> passed", id,
                          flag ? *flag : 0u);
            g_log(line);
        }
        return true;
    }
    if (ms_since_last_preview() > kPurchaseWindowMs)
        return ok;
    const uint32_t item = last_previewed_kit();
    const bool npc = item && is_virtual_item(item);
    if (!item || !g_rules->is_style_item(item) ||
        (npc && !s.force_npc_purchase && !s.book_npc_hair))
        return ok;
    if (g_log && g_unlock_logged.fetch_add(1, std::memory_order_relaxed) < 200) {
        char line[160];
        std::snprintf(line, sizeof line, "unlock check %08X (flag %u) refused while %08X is previewed -> passed", id,
                      flag ? *flag : 0u, item);
        g_log(line);
    }
    return true;
}

bool hook_unlock_check(uintptr_t base, std::string& details)
{
    void* target = reinterpret_cast<void*>(base + kUnlockCheckRva);
    if (std::memcmp(target, kUnlockCheckPrologue, sizeof kUnlockCheckPrologue) != 0) {
        details += "transaction unlock check: code does not match this game build, left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(&detour_unlock_check), &trampoline);
    if (st == MH_OK) {
        g_orig_unlock_check = reinterpret_cast<UnlockCheckFn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string("transaction unlock check: ") + (st == MH_OK ? "hooked" : MH_StatusToString(st)) + "\n";
    return st == MH_OK;
}

// The game's "is this unlock flag set" test (unlock set, id, flag bits) behind the transaction check above and 23
// more callers. An id the unlock set does not hold counts as locked, and NPC styles are in no unlock set, so the
// game drops a bought NPC style again (seen after loading a save). With book_npc_hair NPC styles count as unlocked.
// Callers are logged once each for research.
constexpr uint32_t kUnlockFlagTestRva = 0x006132B0u;
constexpr uint8_t kUnlockFlagTestPrologue[] = {0x53, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x79, 0x04, 0x00, 0x44, 0x89, 0xC3};
using UnlockFlagTestFn = bool (*)(const void* set, uint32_t id, uint8_t flags);
UnlockFlagTestFn g_orig_unlock_flag_test = nullptr;
uintptr_t g_game_base = 0;

bool detour_unlock_flag_test(const void* set, uint32_t id, uint8_t flags)
{
    const bool ok = g_orig_unlock_flag_test(set, id, flags);
    if (ok || !g_rules || !is_virtual_item(id))
        return ok;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.book_npc_hair)
        return ok;
    if (g_log) {
        static std::mutex m;
        static std::unordered_set<uintptr_t> callers;
        const uintptr_t caller = reinterpret_cast<uintptr_t>(__builtin_return_address(0)) - g_game_base;
        std::lock_guard<std::mutex> g(m);
        if (callers.size() < 64 && callers.insert(caller).second) {
            char line[120];
            std::snprintf(line, sizeof line, "unlock flag test of NPC style %08X (flags %02X) from %08llX -> passed", id,
                          flags, static_cast<unsigned long long>(caller));
            g_log(line);
        }
    }
    return true;
}

bool hook_unlock_flag_test(uintptr_t base, std::string& details)
{
    g_game_base = base;
    void* target = reinterpret_cast<void*>(base + kUnlockFlagTestRva);
    if (std::memcmp(target, kUnlockFlagTestPrologue, sizeof kUnlockFlagTestPrologue) != 0) {
        details += "unlock flag test: code does not match this game build, left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(&detour_unlock_flag_test), &trampoline);
    if (st == MH_OK) {
        g_orig_unlock_flag_test = reinterpret_cast<UnlockFlagTestFn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string("unlock flag test: ") + (st == MH_OK ? "hooked" : MH_StatusToString(st)) + "\n";
    return st == MH_OK;
}

// The item database lookup the transaction and inventory code use (database, item key -> record or null). NPC
// hairstyles have no record, so their purchase stops here. With book_npc_hair the lookup lends them the record of
// their template hairstyle: the inventory then books the NPC key itself, and since kit hash == item key the game
// dresses the NPC hair kit from the inventory like any bought hairstyle.
constexpr uint32_t kItemLookupRva = 0x033397F0u;
constexpr uint8_t kItemLookupPrologue[] = {0x56, 0x48, 0x85, 0xC9, 0x74, 0x59, 0x44, 0x0F, 0xB7, 0x41, 0x20};
using ItemLookupFn = const void* (*)(const void* db, uint32_t key);
ItemLookupFn g_orig_item_lookup = nullptr;
std::atomic<uint32_t> g_lookup_logged{0};

const void* detour_item_lookup(const void* db, uint32_t key)
{
    const void* record = g_orig_item_lookup(db, key);
    if (record || !db || !g_rules)
        return record;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_hair || !s.book_npc_hair || !is_virtual_item(key))
        return record;
    const uint32_t tmpl = virtual_template(key);
    if (!tmpl || tmpl == key)
        return record;
    record = g_orig_item_lookup(db, tmpl);
    if (g_log && g_lookup_logged.fetch_add(1, std::memory_order_relaxed) < 100) {
        char line[160];
        std::snprintf(line, sizeof line, "item lookup: NPC style %08X borrows the record of %08X%s", key, tmpl,
                      record ? "" : " (template missing)");
        g_log(line);
    }
    return record;
}

bool hook_item_lookup(uintptr_t base, std::string& details)
{
    void* target = reinterpret_cast<void*>(base + kItemLookupRva);
    if (std::memcmp(target, kItemLookupPrologue, sizeof kItemLookupPrologue) != 0) {
        details += "item database lookup: code does not match this game build, left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(target, reinterpret_cast<void*>(&detour_item_lookup), &trampoline);
    if (st == MH_OK) {
        g_orig_item_lookup = reinterpret_cast<ItemLookupFn>(trampoline);
        st = MH_QueueEnableHook(target);
    }
    details += std::string("item database lookup: ") + (st == MH_OK ? "hooked" : MH_StatusToString(st)) + "\n";
    return st == MH_OK;
}

bool hook(uintptr_t base, const NativeSite& site, void* detour, Handler* original, std::string& details)
{
    const uintptr_t target = base + site.rva;
    if (!is_native_handler(target, site.hash)) {
        details += std::string(site.name) + ": handler does not match this game build, left alone\n";
        return false;
    }
    void* trampoline = nullptr;
    MH_STATUS st = MH_CreateHook(reinterpret_cast<void*>(target), detour, &trampoline);
    if (st == MH_OK) {
        *original = reinterpret_cast<Handler>(trampoline);
        st = MH_QueueEnableHook(reinterpret_cast<void*>(target));
    }
    if (st != MH_OK) {
        details += std::string(site.name) + ": hook failed (" + MH_StatusToString(st) + ")\n";
        return false;
    }
    details += std::string(site.name) + ": hooked\n";
    return true;
}

} // namespace

HookReport install_hooks(uintptr_t image_base, StyleRules& rules, void (*log)(const std::string&))
{
    HookReport r;
    g_rules = &rules;
    g_log = log;
    if (!g_minhook_ready) {
        const MH_STATUS st = MH_Initialize();
        if (st != MH_OK && st != MH_ERROR_ALREADY_INITIALIZED) {
            r.details = std::string("MinHook init failed: ") + MH_StatusToString(st) + "\n";
            return r;
        }
        g_minhook_ready = true;
    }
    r.wanted = 9;
    set_validate_item_list_fix(&validate_item_list_fix);
    {
        constexpr uint64_t kGetEntityModelHash = 0x6DEF2C9A2589560Cull; // ENTITY::GET_ENTITY_MODEL
        const uintptr_t h = image_base + 0x03C0A460u;
        if (is_native_handler(h, kGetEntityModelHash)) {
            g_entity_model_handler = reinterpret_cast<Handler>(h);
            hair_keeper_set_entity_model_fn(&entity_model);
        } else {
            r.details += "ENTITY::GET_ENTITY_MODEL: handler does not match\n";
        }
        constexpr uint64_t kInsertItemHash = 0x702229C7017811F7ull; // MISC::_INSERT_OUTFIT_COLLECTION_ITEM
        const uintptr_t ins = image_base + 0x03E82810u;
        if (is_native_handler(ins, kInsertItemHash)) {
            g_insert_item_handler = reinterpret_cast<Handler>(ins);
            hair_keeper_set_insert_kit_fn(&insert_kit);
        } else {
            r.details += "MISC::_INSERT_OUTFIT_COLLECTION_ITEM: handler does not match, NPC hairstyles are not kept\n";
        }
    }
    {
        constexpr uint64_t kGetKitCategoryHash = 0xDD880D8F2B9452E2ull; // MISC::_GET_KIT_CATEGORY
        const uintptr_t h = image_base + 0x03E862D0u;
        if (is_native_handler(h, kGetKitCategoryHash))
            g_kit_category_handler = reinterpret_cast<Handler>(h);
        else
            r.details += "MISC::_GET_KIT_CATEGORY: handler does not match, NPC styles other than hair stay off\n";
    }
    r.installed += hook(image_base, kGetItemSourceList, reinterpret_cast<void*>(&detour_get_list), &g_orig_get_list,
                        r.details);
    r.installed += hook(image_base, kIsSourceListItem, reinterpret_cast<void*>(&detour_source_list),
                        &g_orig_source_list, r.details);
    r.installed += hook(image_base, kUnlockIsUnlocked, reinterpret_cast<void*>(&detour_unlocked),
                        &g_orig_unlocked, r.details);
    r.installed += hook(image_base, kUnlockIsVisible, reinterpret_cast<void*>(&detour_visible), &g_orig_visible,
                        r.details);
    r.installed += hook(image_base, kUnlockFlagSet, reinterpret_cast<void*>(&detour_flag_set), &g_orig_flag_set,
                        r.details);
    r.installed += hook(image_base, kUnlockLootable, reinterpret_cast<void*>(&detour_lootable), &g_orig_lootable,
                        r.details);
    r.installed += hook_unlock_check(image_base, r.details);
    r.installed += hook_unlock_flag_test(image_base, r.details);
    r.installed += hook_item_lookup(image_base, r.details);
    r.installed += hook(image_base, kGetItemSetEntries, reinterpret_cast<void*>(&detour_set_entries),
                        &g_orig_set_entries, r.details);
    const MH_STATUS applied = MH_ApplyQueued(); // one thread suspension for all hooks
    if (applied != MH_OK) {
        r.details += std::string("enabling the hooks failed: ") + MH_StatusToString(applied) + "\n";
        r.installed = 0;
    }
    return r;
}

namespace {

// Item tables keyed by item key (sorted arrays of fixed-size entries, the key in the first 4 bytes, {entries*,
// u16 count}). NPC hairstyles are missing in all of them; extend_item_database() adds a copy of the template
// hairstyle's entry for each of them, with every template key inside the copy changed to the NPC key.
//  - object A (pointer at 0xABB9AA8, read at 0x2ED2479): +0x18 items (64-byte entries, transaction lookup
//    0x33397F0), +0x30 item extras (40-byte entries, the purchase step refuses with F535BF14 without one)
//  - object B (pointer at 0xABB75A0, read at 0x20A075A): +0x58 item definitions (0x68-byte entries, lookup
//    0xB1ED80 with 130 callers: the ITEMDATABASE natives, inventory and dressing code)
struct DbTable {
    uint32_t global_rva;  // where the pointer to the object is
    uint32_t check_rva;   // an instruction that reads that pointer (checks the game build)
    uint8_t check[7];
    size_t ptr_off;
    size_t count_off;
    size_t stride;
    const char* name;
};
constexpr DbTable kDbTables[] = {
    {0x0ABB9AA8u, 0x02ED2479u, {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07}, 0x18, 0x20, 64, "A items"},
    {0x0ABB9AA8u, 0x02ED2479u, {0x48, 0x8B, 0x0D, 0x28, 0x76, 0xCE, 0x07}, 0x30, 0x38, 40, "A item extras"},
    {0x0ABB75A0u, 0x020A075Au, {0x48, 0x8B, 0x0D, 0x3F, 0x6E, 0xB1, 0x08}, 0x58, 0x60, 0x68, "B item definitions"},
};

struct TableState {
    int verified = 0; // 0 unknown, 1 ok, -1 build mismatch
    const uint8_t* db = nullptr;
    const uint8_t* array = nullptr; // our array (or the game's, when nothing had to be added)
    size_t pairs = 0;               // how many NPC styles with a template were known then
    bool failed = false;
};
TableState g_tables[std::size(kDbTables)];
uint64_t g_key_fields = 0; // bit per u32 field of an entry that held the template key (log)

bool readable(const void* p, size_t n)
{
    auto at = reinterpret_cast<uintptr_t>(p);
    const uintptr_t end = at + n;
    if (!p || end < at)
        return false;
    while (at < end) {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery(reinterpret_cast<const void*>(at), &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
            (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) || !mbi.Protect)
            return false;
        at = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    }
    return true;
}

const uint8_t* find_entry(const uint8_t* arr, size_t n, size_t stride, uint32_t key)
{
    size_t lo = 0, hi = n;
    while (lo < hi) {
        const size_t mid = (lo + hi) / 2;
        const uint32_t k = *reinterpret_cast<const uint32_t*>(arr + mid * stride);
        if (k == key)
            return arr + mid * stride;
        if (k < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    return nullptr;
}

bool sorted(const uint8_t* arr, size_t n, size_t stride)
{
    for (size_t i = 1; i < n; ++i)
        if (*reinterpret_cast<const uint32_t*>(arr + (i - 1) * stride) >=
            *reinterpret_cast<const uint32_t*>(arr + i * stride))
            return false;
    return true;
}

// Returns the array in use afterwards (ours or, when nothing was missing, the game's), nullptr on failure.
const uint8_t* extend_table(uint8_t* db, const DbTable& t, const std::vector<VirtualPair>& pairs, std::string& why)
{
    uint8_t*& arr = *reinterpret_cast<uint8_t**>(db + t.ptr_off);
    uint16_t& count = *reinterpret_cast<uint16_t*>(db + t.count_off);
    const size_t n = count;
    if (!arr || !n || !readable(arr, n * t.stride)) {
        why = "table not readable";
        return nullptr;
    }
    if (!sorted(arr, n, t.stride)) {
        why = "table not sorted by key (layout differs)";
        return nullptr;
    }
    // pairs is sorted by key; keep those missing here whose template is here.
    std::vector<VirtualPair> add;
    std::vector<const uint8_t*> src;
    size_t no_template = 0;
    for (const VirtualPair& p : pairs) {
        if (find_entry(arr, n, t.stride, p.key))
            continue;
        const uint8_t* e = find_entry(arr, n, t.stride, p.tmpl);
        if (!e) {
            ++no_template;
            continue;
        }
        add.push_back(p);
        src.push_back(e);
    }
    if (no_template) {
        char w[64];
        std::snprintf(w, sizeof w, "%zu templates not in table", no_template);
        why = w;
    }
    if (add.empty())
        return arr;
    if (n + add.size() > 0xFFFF) {
        why = "table full";
        return nullptr;
    }
    const size_t total = n + add.size();
    auto* out = static_cast<uint8_t*>(_aligned_malloc(total * t.stride, 64)); // never freed: the game keeps it
    if (!out) {
        why = "out of memory";
        return nullptr;
    }
    size_t i = 0, j = 0, o = 0;
    while (i < n || j < add.size()) {
        const uint32_t ki = i < n ? *reinterpret_cast<const uint32_t*>(arr + i * t.stride) : UINT32_MAX;
        uint8_t* e = out + o * t.stride;
        if (j < add.size() && (i >= n || add[j].key < ki)) {
            std::memcpy(e, src[j], t.stride);
            for (size_t b = 0; b + sizeof(uint32_t) <= t.stride; b += sizeof(uint32_t))
                if (std::memcmp(e + b, &add[j].tmpl, sizeof(uint32_t)) == 0) {
                    std::memcpy(e + b, &add[j].key, sizeof(uint32_t));
                    g_key_fields |= 1ull << (b / 4);
                }
            ++j;
        } else {
            std::memcpy(e, arr + i * t.stride, t.stride);
            ++i;
        }
        ++o;
    }
    // Pointer first, then the larger count: a reader in between sees the old count on the new (longer) array.
    reinterpret_cast<std::atomic<uint8_t*>&>(arr).store(out, std::memory_order_release);
    reinterpret_cast<std::atomic<uint16_t>&>(count).store(static_cast<uint16_t>(total), std::memory_order_release);
    return out;
}

void log_template_entry(const DbTable& t, const uint8_t* db, uint32_t tmpl)
{
    if (!g_log)
        return;
    const uint8_t* arr = *reinterpret_cast<uint8_t* const*>(db + t.ptr_off);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + t.count_off);
    const uint8_t* e = arr && readable(arr, n * t.stride) ? find_entry(arr, n, t.stride, tmpl) : nullptr;
    if (!e)
        return;
    g_log(std::string("template entry ") + t.name + ": " + hex_dump(e, t.stride));
    for (size_t f = 0; f + 8 <= t.stride; f += 8) {
        const void* ptr = *reinterpret_cast<void* const*>(e + f);
        if (!readable(ptr, 256))
            continue;
        std::string where;
        for (size_t b = 0; b + 4 <= 256; b += 4)
            if (std::memcmp(static_cast<const uint8_t*>(ptr) + b, &tmpl, 4) == 0) {
                char w[16];
                std::snprintf(w, sizeof w, " +%zX", b);
                where += w;
            }
        char h[96];
        std::snprintf(h, sizeof h, "  +%02zX -> %s: ", f, where.empty() ? "no key" : ("key at" + where).c_str());
        g_log(h + hex_dump(ptr, 128));
    }
}

bool g_templates_worked_out = false;
std::mutex g_extend_mutex;
const wchar_t* g_kit_dump_path = nullptr;
uint64_t g_first_try_ms = 0;

// For every NPC style: a real style item of the same kind (kit category, tattoos also the same zone) that is in
// the item definitions table. Returns how many NPC styles got one (0 while the kit data is not loaded).
// Research: every kit in the game's kit store (store 0, the one MISC::_GET_KIT_CATEGORY reads) with its
// category, to find NPC styles the Z-ROX table does not list (e.g. gang face tattoos). Store array at RVA
// 0xAB566C0 (0x30 bytes per store): +0x10 records (0x58 bytes, category at +0x18), +0x18 group count,
// +0x20 groups (0xD0 bytes: 16 control bytes, 16 slots {u32 hash, u32 record index, u32}), +0x28 ready.
constexpr uintptr_t kKitStoresRva = 0xAB566C0;
constexpr uint8_t kKitLookupCheck[] = {0x0F, 0xB6, 0xC1, 0x48, 0x8D, 0x0C, 0x40, 0xC1, 0xE1, 0x04, 0x48, 0x03, 0x0D};
constexpr uintptr_t kKitLookupRva = 0x65FB0;

void dump_kit_store(uintptr_t image_base, const wchar_t* path)
{
    if (std::memcmp(reinterpret_cast<const void*>(image_base + kKitLookupRva), kKitLookupCheck,
                    sizeof kKitLookupCheck) != 0) {
        if (g_log) g_log("kit store dump: unknown game build, skipped");
        return;
    }
    auto* stores = *reinterpret_cast<uint8_t**>(image_base + kKitStoresRva);
    if (!stores || !readable(stores, 0x30))
        return;
    const DbTable& t = kDbTables[2];
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    const uint8_t* arr = db ? *reinterpret_cast<uint8_t* const*>(db + t.ptr_off) : nullptr;
    const size_t n = db ? *reinterpret_cast<const uint16_t*>(db + t.count_off) : 0;
    // Categories that hold real style items, by group.
    std::unordered_map<uint32_t, int> style_cat;
    for (const AppearanceItem& a : kAppearanceItems)
        if (const uint32_t c = kit_category(a.hash))
            style_cat.emplace(c, static_cast<int>(a.group));
    for (const AppearanceItem& a : kVirtualStyleKits)
        if (const uint32_t c = kit_category(a.hash))
            style_cat.emplace(c, static_cast<int>(a.group));
    FILE* f = _wfopen(path, L"w");
    if (!f)
        return;
    std::fprintf(f, "# store kit category item known group (group = style group of the category, -1 none)\n");
    size_t kits = 0, unknown_style = 0;
    std::string per_store;
    for (int st = 0; st < 32; ++st) {
        const uint8_t* store = stores + st * 0x30;
        if (!readable(store, 0x30) || store[0x28] != 1)
            break;
        const uint8_t* records = *reinterpret_cast<uint8_t* const*>(store + 0x10);
        const uint32_t groups = *reinterpret_cast<const uint32_t*>(store + 0x18);
        const uint8_t* ctrl = *reinterpret_cast<uint8_t* const*>(store + 0x20);
        if (!records || !ctrl || !groups || groups > (1u << 20) || !readable(ctrl, size_t(groups) * 0xD0))
            break;
        size_t in_store = 0;
        for (uint32_t g = 0; g < groups; ++g) {
            const uint8_t* grp = ctrl + size_t(g) * 0xD0;
            for (int i = 0; i < 16; ++i) {
                if (grp[i] & 0x80)
                    continue;
                const uint8_t* slot = grp + 0x10 + i * 12;
                const uint32_t hash = *reinterpret_cast<const uint32_t*>(slot);
                const uint32_t idx = *reinterpret_cast<const uint32_t*>(slot + 4);
                const uint8_t* rec = records + size_t(idx) * 0x58;
                if (!readable(rec, 0x58))
                    continue;
                const uint32_t cat = *reinterpret_cast<const uint32_t*>(rec + 0x18);
                const bool item = arr && find_entry(arr, n, t.stride, hash);
                const bool known = item || is_virtual_item(hash);
                const auto sc = style_cat.find(cat);
                const int grp_of = sc == style_cat.end() ? -1 : sc->second;
                std::fprintf(f, "%d %08X %08X %d %d %d\n", st, hash, cat, item ? 1 : 0, known ? 1 : 0, grp_of);
                ++kits;
                ++in_store;
                if (!known && grp_of >= 0)
                    ++unknown_style;
            }
        }
        per_store += " " + std::to_string(in_store);
    }
    std::fclose(f);
    if (g_log)
        g_log("kit stores:" + per_store + " = " + std::to_string(kits) + " kits, " + std::to_string(unknown_style) +
              " in style categories without item or NPC entry (AllStyles_kits.txt)");
}

// Picks a real item as template for every NPC style. Best: a real item of the same kit category (same body
// position, so tattoo poses fit). Otherwise one of the same group and page, then of the same group, so every
// NPC style gets an item record and can be bought. Returns how many matched by kit category.
size_t work_out_style_templates(uintptr_t image_base, size_t& total, bool categories)
{
    total = 0;
    const DbTable& t = kDbTables[2]; // B item definitions
    auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
    if (!db || !readable(db, t.count_off + 2))
        return 0;
    const uint8_t* arr = *reinterpret_cast<uint8_t* const*>(db + t.ptr_off);
    const size_t n = *reinterpret_cast<const uint16_t*>(db + t.count_off);
    if (!arr || !n || !readable(arr, n * t.stride))
        return 0;
    std::unordered_map<uint32_t, uint32_t> by_category;
    std::unordered_map<uint32_t, uint32_t> by_page;  // group << 8 | sub_page
    std::unordered_map<uint32_t, uint32_t> by_group;
    std::unordered_map<uint32_t, uint32_t> by_shop_page; // group << 8 | sub_page -> shop item named for that page
    for (const AppearanceItem& a : kExtraTemplateItems) // piercings' extras are one per kit category instead
        if (a.group != StyleGroup::Piercings && find_entry(arr, n, t.stride, a.hash))
            by_shop_page.emplace((static_cast<uint32_t>(a.group) << 8) | a.sub_page, a.hash);
    auto candidates = [](auto&& fn) {
        for (const AppearanceItem& a : kAppearanceItems)
            fn(a);
        for (const AppearanceItem& a : kExtraTemplateItems)
            fn(a);
    };
    candidates([&](const AppearanceItem& a) {
        if (is_virtual_item(a.hash) || !find_entry(arr, n, t.stride, a.hash))
            return;
        const uint32_t g = static_cast<uint32_t>(a.group);
        by_page.emplace((g << 8) | a.sub_page, a.hash);
        by_group.emplace(g, a.hash);
        if (const uint32_t cat = categories ? kit_category(a.hash) : 0)
            by_category.emplace(cat, a.hash);
    });
    if (by_group.empty())
        return 0;
    size_t by_cat = 0;
    for (size_t i = 0; i < std::size(kVirtualStyleKits); ++i) {
        const AppearanceItem& v = kVirtualStyleKits[i];
        const uint32_t g = static_cast<uint32_t>(v.group);
        // A shop item named for the page comes first: the shop menu only shows items whose record belongs to the
        // list (face tattoos, beards).
        const auto sp = by_shop_page.find((g << 8) | v.sub_page);
        uint32_t tmpl = sp != by_shop_page.end() ? sp->second : 0;
        if (const uint32_t cat = !tmpl && categories ? kit_category(v.hash) : 0) {
            const auto c = by_category.find(cat);
            if (c != by_category.end()) {
                tmpl = c->second;
                ++by_cat;
            }
        }
        if (!tmpl) {
            const auto p = by_page.find((g << 8) | v.sub_page);
            tmpl = p != by_page.end() ? p->second : 0;
        }
        if (!tmpl) {
            const auto q = by_group.find(g);
            tmpl = q != by_group.end() ? q->second : 0;
        }
        if (tmpl) {
            force_style_template(i, tmpl);
            ++total;
        }
    }
    return by_cat;
}

// Copies the NPC styles into the item tables (see extend_table). Called early by the start thread and from the
// tick; does each table once per session.
bool extend_tables(uintptr_t image_base)
{
    std::lock_guard<std::mutex> lock(g_extend_mutex);
    bool all_done = true;
    const std::vector<VirtualPair> pairs = known_virtual_pairs();
    if (pairs.empty())
        return false;
    for (size_t k = 0; k < std::size(kDbTables); ++k) {
        const DbTable& t = kDbTables[k];
        TableState& st = g_tables[k];
        if (st.verified == 0)
            st.verified = std::memcmp(reinterpret_cast<const void*>(image_base + t.check_rva), t.check,
                                      sizeof t.check) == 0 ? 1 : -1;
        if (st.verified < 0)
            continue;
        auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
        if (!db || !readable(db, t.count_off + 2))
            continue;
        // Once per session only: inserting entries later, while the game runs, shifts entries that game code may
        // be holding on to (froze the game once). Only a table the game rebuilt itself is done again.
        const uint8_t* now = *reinterpret_cast<uint8_t* const*>(db + t.ptr_off);
        if (db == st.db && (now == st.array || st.failed))
            continue;
        const uint16_t before = *reinterpret_cast<const uint16_t*>(db + t.count_off);
        if (!st.db && now && readable(now, size_t(before) * t.stride)) {
            // A copy of AllStyles loaded earlier in this session (before an update) already extended it: leave it.
            bool extended = false;
            for (size_t p = 0; p < pairs.size() && !extended; p += 16)
                extended = find_entry(now, before, t.stride, pairs[p].key) != nullptr;
            if (extended) {
                st.db = db;
                st.array = now;
                st.pairs = pairs.size();
                if (g_log)
                    g_log(std::string("item database ") + t.name + ": already extended earlier in this session");
                continue;
            }
        }
        if (!st.db)
            log_template_entry(t, db, pairs.front().tmpl);
        g_key_fields = 0;
        std::string why;
        const uint8_t* a = extend_table(db, t, pairs, why);
        st.db = db;
        st.pairs = pairs.size();
        st.array = a;
        st.failed = !a;
        if (g_log) {
            char line[260];
            std::snprintf(line, sizeof line, "item database %s: %u -> %u entries (%zu NPC styles known, key fields %llX)%s%s",
                          t.name, before, *reinterpret_cast<const uint16_t*>(db + t.count_off), pairs.size(),
                          static_cast<unsigned long long>(g_key_fields), a ? (why.empty() ? "" : ", ") : " FAILED: ",
                          why.c_str());
            g_log(line);
        }
    }
    for (const TableState& st : g_tables)
        if (st.verified > 0 && !st.db)
            all_done = false;
    return all_done;
}

// Start thread: a saved game is loaded (and its inventory checked against the item tables) before the first
// plugin tick runs, so bought NPC styles were dropped (bald Jason after loading). This thread extends the tables
// as soon as the game has built them, with templates by group (the kit categories are not loaded yet); the tick
// later refines the templates by kit category, which only the shop preview and pose use.
std::atomic<bool> g_early_stop{false};
HANDLE g_early_thread = nullptr;

DWORD WINAPI early_extension_thread(void* param)
{
    const uintptr_t image_base = reinterpret_cast<uintptr_t>(param);
    const DbTable& t = kDbTables[2];
    if (std::memcmp(reinterpret_cast<const void*>(image_base + t.check_rva), t.check, sizeof t.check) != 0)
        return 0;
    uint16_t last = 0;
    int steady = 0;
    for (int i = 0; i < 1800 && !g_early_stop.load(); ++i, Sleep(100)) { // up to 3 minutes
        auto* db = *reinterpret_cast<uint8_t**>(image_base + t.global_rva);
        if (!db || !readable(db, t.count_off + 2))
            continue;
        const uint16_t n = *reinterpret_cast<const uint16_t*>(db + t.count_off);
        steady = (n == last && n > 1000) ? steady + 1 : 0;
        last = n;
        if (steady < 5)
            continue;
        size_t total = 0;
        work_out_style_templates(image_base, total, false);
        if (total == 0)
            continue;
        if (g_log)
            g_log("start: NPC style templates by group: " + std::to_string(total) + " of " +
                  std::to_string(std::size(kVirtualStyleKits)));
        extend_tables(image_base);
        return 0;
    }
    return 0;
}

} // namespace

void start_early_extension(uintptr_t image_base)
{
    if (!g_rules || !image_base || g_early_thread)
        return;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_hair || !s.book_npc_hair)
        return;
    g_early_stop = false;
    g_early_thread = CreateThread(nullptr, 0, &early_extension_thread, reinterpret_cast<void*>(image_base), 0, nullptr);
}

void stop_early_extension()
{
    if (!g_early_thread)
        return;
    g_early_stop = true;
    WaitForSingleObject(g_early_thread, 3000);
    CloseHandle(g_early_thread);
    g_early_thread = nullptr;
}

namespace {

} // namespace

void set_kit_dump_path(const wchar_t* path)
{
    g_kit_dump_path = path;
}

void extend_item_database(uintptr_t image_base)
{
    if (!g_rules || !image_base)
        return;
    const RuleSettings& s = g_rules->settings();
    if (!s.enabled || !s.npc_hair || !s.book_npc_hair)
        return;
    if (!g_templates_worked_out) {
        if (!g_first_try_ms)
            g_first_try_ms = GetTickCount64();
        // The kit data streams in during the first seconds: wait until the kit-category matches stop growing.
        static size_t last_by_cat = SIZE_MAX;
        static int steady = 0;
        size_t total = 0;
        const size_t by_cat = work_out_style_templates(image_base, total, true);
        const bool timed_out = GetTickCount64() - g_first_try_ms >= 30000;
        steady = (by_cat == last_by_cat && by_cat > 0) ? steady + 1 : 0;
        last_by_cat = by_cat;
        if (steady < 3 && !timed_out)
            return;
        g_templates_worked_out = true;
        if (g_log)
            g_log("NPC style templates worked out from the game data: " + std::to_string(total) + " of " +
                  std::to_string(std::size(kVirtualStyleKits)) + " (" + std::to_string(by_cat) +
                  " by kit category)");
        if (g_kit_dump_path)
            dump_kit_store(image_base, g_kit_dump_path);
    }
    static bool cats_logged = false;
    if (!cats_logged && g_log) { // research: kit categories of the NPC tattoos
        cats_logged = true;
        std::unordered_map<uint32_t, int> count;
        for (const AppearanceItem& v : kVirtualStyleKits)
            if (v.group == StyleGroup::Tattoos)
                ++count[kit_category(v.hash)];
        std::string line = "NPC tattoo kit categories:";
        for (const auto& [c, n] : count) {
            char b[32];
            std::snprintf(b, sizeof b, " %08X x%d", c, n);
            line += b;
        }
        g_log(line);
    }
    static bool hair_entries_logged = false;
    if (!hair_entries_logged && g_log) { // research: what makes a hair item Jason's or Lucia's
        hair_entries_logged = true;
        const uint32_t keys[] = {0x0DD7D3D0u, 0x4C4ECAE2u, 0x02A9C05Cu, 0x89A8D826u, 0x0099FBBCu};
        for (size_t k = 0; k < std::size(kDbTables); ++k) {
            auto* db = *reinterpret_cast<uint8_t**>(image_base + kDbTables[k].global_rva);
            if (!db || !readable(db, kDbTables[k].count_off + 2))
                continue;
            for (uint32_t key : keys) {
                char h[32];
                std::snprintf(h, sizeof h, "hair item %08X:", key);
                g_log(h);
                log_template_entry(kDbTables[k], db, key);
            }
        }
    }
    extend_tables(image_base);
}

void remove_hooks()
{
    if (!g_minhook_ready)
        return;
    // Only disabled: a game thread may still be inside a trampoline or one of our detours, so neither the
    // trampolines nor this module are freed (the module pins itself, see plugin_main.cpp).
    MH_DisableHook(MH_ALL_HOOKS);
}

} // namespace allstyles
