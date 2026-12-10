#include "item_marks.hpp"

#include "item_texts.hpp"
#include "virtual_items.hpp"

#include <windows.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <deque>
#include <iterator>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <vector>

namespace extshops {
namespace {

// A text label list of the UI data, as the game lays it out (24 bytes).
struct UiLabel {
    uint32_t type;
    uint32_t pad;
    const uint32_t* values;
    uint16_t count;
    uint16_t capacity;
    uint32_t pad2;
};
static_assert(sizeof(UiLabel) == 24);

// The block the game's code reads: key, labels, images (0x28 bytes).
struct UiBlock {
    uint32_t key;
    uint32_t pad;
    const UiLabel* labels;
    uint16_t label_count;
    uint16_t label_capacity;
    uint32_t pad2;
    const void* images;
    uint16_t image_count;
    uint16_t image_capacity;
    uint32_t pad3;
};
static_assert(sizeof(UiBlock) == 0x28);

constexpr uint16_t kMostLabels = 8;

bool readable(const void* p, size_t n, bool writable = false)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    if (!mbi.Protect || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    if (writable && !(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY)))
        return false;
    const auto end = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    return reinterpret_cast<uintptr_t>(p) + n <= end;
}

// ---- labels of the other character's styles ---------------------------------------------------------------------

struct Shadow {
    UiBlock block;
    std::vector<UiLabel> labels;
    std::deque<std::vector<uint32_t>> values;
};

std::shared_mutex g_mutex;
std::atomic<uint32_t> g_shadow_count{0};
std::unordered_map<uint32_t, uint32_t> g_game_labels;         // the mod's label -> the game's
std::unordered_map<uint32_t, std::unique_ptr<Shadow>> g_shadows; // item -> its UI data with the mod's labels

// A label for one text of one item: mixed from both, and never one the mod's fixed texts use.
uint32_t shadow_label(uint32_t item, uint32_t game_label)
{
    uint64_t h = (uint64_t(item) << 32 | game_label) ^ 0x45585348'4D41524Bull; // "EXSH" "MARK"
    h ^= h >> 33;
    h *= 0xFF51AFD7ED558CCDull;
    h ^= h >> 33;
    h *= 0xC4CEB9FE1A85EC53ull;
    h ^= h >> 33;
    const auto label = static_cast<uint32_t>(h);
    return label && !is_own_text_label(label) ? label : label + 1;
}

} // namespace

const void* marked_ui_block(const void* block)
{
    const auto* real = static_cast<const UiBlock*>(block);
    if (!real || !is_other_characters_style_here(real->key))
        return block;
    {
        std::shared_lock<std::shared_mutex> g(g_mutex);
        const auto it = g_shadows.find(real->key);
        if (it != g_shadows.end())
            return &it->second->block;
    }
    if (!real->labels || !real->label_count || real->label_count > kMostLabels ||
        !readable(real->labels, real->label_count * sizeof(UiLabel)))
        return block;
    auto shadow = std::make_unique<Shadow>();
    shadow->block = *real;
    shadow->labels.assign(real->labels, real->labels + real->label_count);
    std::unique_lock<std::shared_mutex> g(g_mutex);
    for (UiLabel& l : shadow->labels) {
        if (!l.values || !l.count || l.count > kMostLabels || !readable(l.values, l.count * sizeof(uint32_t)))
            continue;
        std::vector<uint32_t>& own = shadow->values.emplace_back(l.values, l.values + l.count);
        for (uint32_t& v : own) {
            const uint32_t label = shadow_label(real->key, v);
            g_game_labels.emplace(label, v);
            v = label;
        }
        l.values = own.data();
    }
    shadow->block.labels = shadow->labels.data();
    g_shadow_count.fetch_add(1, std::memory_order_relaxed);
    const UiBlock* out = &shadow->block;
    g_shadows.emplace(real->key, std::move(shadow));
    return out;
}

uint32_t marked_item_count() { return g_shadow_count.load(std::memory_order_relaxed); }

uint32_t game_label_of(uint32_t label)
{
    std::shared_lock<std::shared_mutex> g(g_mutex);
    const auto it = g_game_labels.find(label);
    return it == g_game_labels.end() ? 0 : it->second;
}

// ---- badge and line of a model ----------------------------------------------------------------------------------

namespace {

// The labels the shop script picks for the badge and for the line below the name.
constexpr uint32_t kBadges[] = {0x5E8EF73Cu,  // "EXCLUSIVE"
                                0xAF7F9342u,  // "ULTIMATE EDITION"
                                0x93FBBC42u}; // "VINTAGE VICE CITY PACK"
constexpr uint32_t kPartOf[] = {0xC73C7691u,  // "Part of the Ultimate Edition"
                                0x3FEFAEDEu}; // "Part of the Vintage Vice City Pack"
constexpr uint32_t kFreeWith[] = {0xA2E1C211u,  // "Free with the Ultimate Edition"
                                  0xE1CDF8DDu}; // "Free with the Vintage Vice City Pack"

template <size_t N>
bool one_of(const uint32_t (&list)[N], uint32_t v)
{
    for (uint32_t x : list)
        if (x == v)
            return true;
    return false;
}

uint32_t replacement_for(uint32_t label)
{
    return one_of(kBadges, label) ? badge_label()
           : one_of(kPartOf, label) ? part_of_label()
           : one_of(kFreeWith, label) ? free_with_label()
                                      : 0;
}

bool is_mod_item_name(uint32_t label)
{
    if (!label)
        return false;
    if (label == badge_label() || label == part_of_label() || label == free_with_label() || label == mod_name_label())
        return false;
    return is_own_text_label(label) || game_label_of(label) != 0;
}

} // namespace

// Research: the line's object holds the item's name (object + 8) and the line (object + 0x70); the badge lies in
// an object of its own. Which object points to the badge's, and in which order are name, line and badge bound?
void research_bound_value(const void* value, void (*log)(const char*))
{
    static std::mutex mutex;
    static uint64_t item_header = 0;
    static uintptr_t items[64] = {};
    static unsigned next = 0, seq = 0;
    static int item_lines = 0, badge_lines = 0;
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (at < 0x10000 || (at & 3) || IsBadReadPtr(value, 4))
        return;
    const uint32_t v = *static_cast<const uint32_t*>(value);
    const bool line = one_of(kPartOf, v) || one_of(kFreeWith, v) || v == part_of_label() || v == free_with_label();
    const bool badge = one_of(kBadges, v) || v == badge_label();
    std::lock_guard<std::mutex> g(mutex);
    ++seq;
    char text[900];
    if (line && !IsBadReadPtr(reinterpret_cast<const void*>(at - 0x70), 0x70))
        item_header = *reinterpret_cast<const uint64_t*>(at - 0x70);
    const bool name = !line && !badge && item_header && !IsBadReadPtr(reinterpret_cast<const void*>(at - 8), 8) &&
                      *reinterpret_cast<const uint64_t*>(at - 8) == item_header;
    if (line || name) {
        const uintptr_t base = line ? at - 0x70 : at - 8;
        bool known = false;
        for (uintptr_t b : items)
            known = known || b == base;
        if (!known)
            items[next++ % 64] = base;
        if (item_lines++ < 60) {
            const uint32_t label = *reinterpret_cast<const uint32_t*>(base + 8);
            std::snprintf(text, sizeof text, "dev: #%u %s bound, item object %llX, name %08X (%s)", seq,
                          line ? "line" : "name", static_cast<unsigned long long>(base), label,
                          is_mod_item_name(label) ? "mod item" : "game item");
            log(text);
        }
        return;
    }
    if (!badge || badge_lines++ >= 40)
        return;
    int n = std::snprintf(text, sizeof text, "dev: #%u badge %08X bound at %llX;", seq, v,
                          static_cast<unsigned long long>(at));
    bool found = false;
    for (uintptr_t base : items) {
        if (!base || IsBadReadPtr(reinterpret_cast<const void*>(base), 0x200))
            continue;
        for (uintptr_t off = 0; off < 0x200; off += 8) {
            const uint64_t q = *reinterpret_cast<const uint64_t*>(base + off);
            if (q + 0x40 >= at && q <= at) {
                n += std::snprintf(text + n, sizeof text - n, " item object %llX +0x%llX points %lld bytes before it;",
                                   static_cast<unsigned long long>(base), static_cast<unsigned long long>(off),
                                   static_cast<long long>(at - q));
                found = true;
            }
        }
    }
    if (!found)
        n += std::snprintf(text + n, sizeof text - n, " no known item object points to it;");
    n += std::snprintf(text + n, sizeof text - n, " around it (-0x40..+0x38):");
    for (ptrdiff_t off = -0x40; off < 0x40; off += 8) {
        const auto* q = reinterpret_cast<const uint64_t*>(at - 4 + off); // the badge sits 4 bytes into a qword
        if (IsBadReadPtr(q, 8))
            break;
        n += std::snprintf(text + n, sizeof text - n, " %llX", static_cast<unsigned long long>(*q));
    }
    log(text);
}

void mark_bound_value(void* value, bool developer, void (*log)(const char*))
{
    // Most bound values are not labels at all: one cheap look decides.
    static thread_local uintptr_t pages[16] = {}; // pages known to be readable
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (at < 0x10000 || (at & 3))
        return;
    const uintptr_t page_ok = at & ~uintptr_t(0xFFF);
    uintptr_t& known = pages[(at >> 12) & 15];
    if (known != page_ok) {
        if (!readable(value, 4))
            return;
        known = page_ok;
    }
    auto* cell = static_cast<uint32_t*>(value);
    const uint32_t ours = replacement_for(*cell);
    if (!ours)
        return;
    // The model's other fields lie around the value; one of them is the label of the item's name.
    ptrdiff_t found = 0;
    bool mod_item = false;
    // Where the label of the item's name lies, seen from the value (read from the models in a running game): the
    // line's model has it 0x68 bytes before the line, the two models with a badge 0x34 and 0x3C bytes before it.
    static constexpr ptrdiff_t kNameFromBadge[] = {-0x34, -0x3C};
    static constexpr ptrdiff_t kNameFromLine[] = {-0x68};
    const bool badge = one_of(kBadges, *cell);
    const ptrdiff_t* offsets = badge ? kNameFromBadge : kNameFromLine;
    const size_t count = badge ? std::size(kNameFromBadge) : std::size(kNameFromLine);
    for (size_t i = 0; i < count && !mod_item; ++i) {
        const auto* name = reinterpret_cast<const uint32_t*>(at + offsets[i]);
        if ((reinterpret_cast<uintptr_t>(name) & ~uintptr_t(0xFFF)) != page_ok && !readable(name, 4))
            continue;
        if (is_mod_item_name(*name)) {
            mod_item = true;
            found = offsets[i];
        }
    }
    if (developer && log) {
        // Research: the model around the first few labels, to see where the item's name lies.
        static std::atomic<int> dumped{0};
        if (!mod_item && dumped.fetch_add(1) < 8) {
            char dump[1024];
            int n = std::snprintf(dump, sizeof dump, "dev: model around bound label %08X (-0x80..+0x7C):", *cell);
            for (ptrdiff_t off = -0x80; off < 0x80; off += 4) {
                const uintptr_t a = at + off;
                if ((a & ~uintptr_t(0xFFF)) != page_ok && !readable(reinterpret_cast<const void*>(a), 4)) {
                    n += std::snprintf(dump + n, sizeof dump - n, " ????????");
                    continue;
                }
                n += std::snprintf(dump + n, sizeof dump - n, off == 0 ? " [%08X]" : " %08X",
                                   *reinterpret_cast<const uint32_t*>(a));
            }
            log(dump);
        }
        static std::atomic<int> shown{0};
        if (shown.fetch_add(1) < 120) {
            char line[160];
            if (mod_item)
                std::snprintf(line, sizeof line, "dev: bound label %08X is a mod item's (name label %+lld bytes away)",
                              *cell, static_cast<long long>(found));
            else
                std::snprintf(line, sizeof line, "dev: bound label %08X is a game item's", *cell);
            log(line);
        }
    }
    if (mod_item && readable(value, 4, true))
        *cell = ours;
}

} // namespace extshops
