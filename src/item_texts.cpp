#include "safe_lock.hpp"
#include "item_texts.hpp"
#include "mod_actions.hpp"

#include "appearance_items.hpp"
#include "shop_tabs.hpp"
#include "hair_duplicates.hpp"
#include "virtual_hair.hpp"
#include "virtual_styles.hpp"

#include <algorithm>
#include <cctype>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <mutex>
#include <vector>

namespace extshops {
namespace {

// Labels of our own: mixed from the style's key so they do not fall on a game label. If one ever does, the game's
// text wins (the lookup hook only answers what the game does not know).
constexpr uint32_t kModNameLabel = 0xE57D5A0Bu;
constexpr uint32_t kBadgeLabel = 0xE57D5A0Cu;
constexpr uint32_t kPartOfLabel = 0xE57D5A0Du;
constexpr uint32_t kFreeWithLabel = 0xE57D5A0Eu;
constexpr uint32_t mix(uint32_t key)
{
    uint32_t h = key ^ 0x45585348u; // "EXSH"
    h *= 0x9E3779B1u;
    h ^= h >> 15;
    h *= 0x85EBCA77u;
    h ^= h >> 13;
    return h ? h : 1;
}

struct OwnText {
    uint32_t label;
    std::string words;
    TextEntry entry;
};
std::vector<OwnText> g_texts; // sorted by label; built once, never resized afterwards (the game holds pointers)
std::atomic<const void*> g_vtable{nullptr};
std::atomic<bool> g_ready{false};

// Texts added after the table above was built (tab titles that depend on the game's shop tree). A fixed block,
// filled front to back: the game may hold a pointer to an entry.
constexpr size_t kMostLateTexts = 96;
OwnText g_late_texts[kMostLateTexts];
std::atomic<size_t> g_late_count{0};
SafeMutex g_late_mutex;

OwnText* late_text(uint32_t label)
{
    const size_t n = g_late_count.load(std::memory_order_acquire);
    for (size_t i = 0; i < n; ++i)
        if (g_late_texts[i].label == label)
            return &g_late_texts[i];
    return nullptr;
}

const char* kind_name(StyleGroup group, uint8_t sub_page)
{
    switch (group) {
    case StyleGroup::Hair:
        return sub_page == 1 ? "NPC Hair Colour" : "NPC Hairstyle";
    case StyleGroup::FacialHair:
        return sub_page == 4 || sub_page == 6 ? "NPC Beard Colour" : sub_page == 5 ? "NPC Moustache" : "NPC Beard";
    case StyleGroup::Brows:
        return "NPC Brows";
    case StyleGroup::Makeup:
        return "NPC Make-up";
    case StyleGroup::Nails:
        return "NPC Nails";
    case StyleGroup::Tattoos:
        return sub_page == 20 ? "NPC Face Tattoo" : "NPC Tattoo";
    case StyleGroup::Grills:
        return "NPC Grillz";
    case StyleGroup::Piercings:
        return "NPC Piercing";
    }
    return "NPC Style";
}

} // namespace

uint32_t name_label_of(uint32_t npc_style) { return mix(npc_style); }
uint32_t mod_name_label() { return kModNameLabel; }
uint32_t badge_label() { return kBadgeLabel; }
uint32_t part_of_label() { return kPartOfLabel; }
uint32_t free_with_label() { return kFreeWithLabel; }

void item_texts_configure(const std::string& mod_name, const std::string& npc_tab, bool hair_groups)
{
    if (g_ready.load())
        return; // the game may hold our entries: they stay as they are for the session
    std::vector<OwnText> texts;
    texts.reserve(std::size(kVirtualHairKits) + std::size(kVirtualStyleKits) + 5);
    const std::string mod = mod_name.empty() ? "ExtendedShops" : mod_name;
    texts.push_back({kModNameLabel, mod, {}});
    texts.push_back({kPartOfLabel, "Part of " + mod, {}});
    texts.push_back({kFreeWithLabel, "Free with " + mod, {}});
    std::string badge = mod; // the game writes its badges in capitals
    for (char& c : badge)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    texts.push_back({kBadgeLabel, badge, {}});
    texts.push_back({kNpcTabNode, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    texts.push_back({kNpcNailsTabNode, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    texts.push_back({kNpcHairColorTabNode, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    texts.push_back({kNpcMakeupTabNode, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    for (uint32_t zone = 0; zone < kNpcTattooZones; ++zone)
        texts.push_back({kNpcTattooTabNode + zone, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    texts.push_back({kNpcPiercingTabNode, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    for (uint32_t tab : {kNpcBeardTabNode, kNpcBeardColorTabNode, kNpcGrillzTabNode})
        texts.push_back({tab, npc_tab.empty() ? "NPCs" : npc_tab, {}});
    char name[48];
    // Numbered per kind in the order of the lists (sorted by key), so a style keeps its number.
    size_t n = 0;
    for (uint32_t kit : kVirtualHairKits) {
        const auto dup = hair_groups ? std::find_if(std::begin(kHairDuplicates), std::end(kHairDuplicates),
                                                    [&](const HairDuplicate& h) { return h.kit == kit; })
                                     : std::end(kHairDuplicates);
        if (dup != std::end(kHairDuplicates))
            std::snprintf(name, sizeof name, "%s %zu \xC2\xB7 G%u", kind_name(StyleGroup::Hair, 0), ++n,
                          static_cast<unsigned>(dup->group));
        else
            std::snprintf(name, sizeof name, "%s %zu", kind_name(StyleGroup::Hair, 0), ++n);
        texts.push_back({mix(kit), name, {}});
    }
    struct Counter {
        const char* kind;
        size_t n;
    };
    std::vector<Counter> counters;
    for (const AppearanceItem& v : kVirtualStyleKits) {
        if (is_reset_item(v.hash))
            continue; // named by the caller (item_texts_add)
        const char* kind = kind_name(v.group, v.sub_page);
        auto it = std::find_if(counters.begin(), counters.end(), [&](const Counter& c) { return c.kind == kind; });
        if (it == counters.end())
            it = counters.insert(counters.end(), {kind, 0});
        std::snprintf(name, sizeof name, "%s %zu", kind, ++it->n);
        texts.push_back({mix(v.hash), name, {}});
    }
    std::sort(texts.begin(), texts.end(), [](const OwnText& a, const OwnText& b) { return a.label < b.label; });
    g_texts = std::move(texts);
    g_ready = true;
}

void item_texts_add(uint32_t label, const std::string& words)
{
    std::lock_guard<SafeMutex> g(g_late_mutex);
    const size_t n = g_late_count.load(std::memory_order_relaxed);
    if (late_text(label) || n >= kMostLateTexts)
        return;
    g_late_texts[n].label = label;
    g_late_texts[n].words = words;
    g_late_count.store(n + 1, std::memory_order_release);
}

void item_texts_set_vtable(const void* plain_text_vtable) { g_vtable = plain_text_vtable; }

bool is_own_text_label(uint32_t label)
{
    if (!g_ready.load(std::memory_order_relaxed))
        return false;
    const auto it = std::lower_bound(g_texts.begin(), g_texts.end(), label,
                                     [](const OwnText& t, uint32_t l) { return t.label < l; });
    return (it != g_texts.end() && it->label == label) || late_text(label) != nullptr;
}

TextEntry* own_text_entry(uint32_t label)
{
    const void* vtable = g_vtable.load(std::memory_order_relaxed);
    if (!vtable || !g_ready.load(std::memory_order_relaxed))
        return nullptr;
    const auto it = std::lower_bound(g_texts.begin(), g_texts.end(), label,
                                     [](const OwnText& t, uint32_t l) { return t.label < l; });
    if (it == g_texts.end() || it->label != label) {
        OwnText* late = late_text(label);
        if (!late)
            return nullptr;
        late->entry = {vtable, late->words.c_str()};
        return &late->entry;
    }
    it->entry = {vtable, it->words.c_str()};
    return &it->entry;
}

} // namespace extshops
