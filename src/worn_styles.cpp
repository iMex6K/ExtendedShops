#include "worn_styles.hpp"

#include "appearance_items.hpp"
#include "game_calls.hpp"
#include "game_image.hpp"
#include "item_tables.hpp"
#include "item_texts.hpp"
#include "kept_styles.hpp"
#include "native_hooks.hpp"
#include "npc_kit_categories.hpp"
#include "overlay_toast.hpp"
#include "virtual_items.hpp"
#include "virtual_styles.hpp"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace extshops {
namespace {

constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;   // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kGetEntityModel = 0x6DEF2C9A2589560Cull; // ENTITY::GET_ENTITY_MODEL(Entity) -> u32
constexpr size_t kLinesPerPage = 18;
constexpr double kPageSeconds = 12.0;

std::wstring g_file;
void (*g_log)(const std::string&) = nullptr;
std::atomic<bool> g_asked{false};
double g_since_file_check = 0.0;

// The pages still to show and how long the current one stays.
std::vector<std::string> g_pages;
std::string g_title;
size_t g_page = 0;
double g_page_left = 0.0;

// Game kits worn for an item of another hash (an item can name an outfit: beard 8B570C29 -> kit D4D4A60C).
std::unordered_map<uint32_t, uint32_t> g_item_of_kit;
bool g_item_map_built = false;
// Kit category -> style group, learnt from the NPC styles whose group and category are both known.
std::unordered_map<uint32_t, AppearanceItem> g_group_of_category;

struct Row {
    int order;           // sort: kind first
    std::string kind;
    std::string name;
    uint32_t kit;
    uint32_t item;       // the shop item (== kit for most), 0 unknown
    std::string source;
    bool kept;
};

void build_maps()
{
    if (g_item_map_built)
        return;
    g_item_map_built = true;
    for (const AppearanceItem& a : kAppearanceItems)
        for (uint32_t kit : kits_of_item(a.hash))
            if (kit && kit != a.hash)
                g_item_of_kit.emplace(kit, a.hash);
    for (const NpcKitCategory& c : kNpcKitCategories) {
        AppearanceItem a{};
        if (describe_style(c.kit, a))
            g_group_of_category.emplace(c.category, a);
    }
}

std::string kind_text(const AppearanceItem& a)
{
    switch (a.group) {
    case StyleGroup::Hair:
        return a.sub_page == 1 ? "Hair colour" : "Hairstyle";
    case StyleGroup::FacialHair:
        return a.sub_page == 4 || a.sub_page == 6 ? "Beard colour" : a.sub_page == 5 ? "Moustache" : "Beard";
    case StyleGroup::Brows:
        return "Brows";
    case StyleGroup::Makeup:
        return "Make-up";
    case StyleGroup::Nails:
        return "Nails";
    case StyleGroup::Tattoos:
        return a.sub_page == 20 ? "Face/head tattoo" : "Tattoo";
    case StyleGroup::Grills:
        return "Grillz";
    case StyleGroup::Piercings:
        return "Piercing";
    }
    return "Style";
}

std::string name_of(uint32_t item, bool npc)
{
    std::string words;
    if (npc) {
        if (game_text(name_label_of(item), words))
            return words;
        return {};
    }
    uint32_t name = 0, title = 0;
    if (!ui_text_labels(find_game_image(), item, name, title))
        return {};
    std::string t, n;
    game_text(title, t);
    game_text(name, n);
    if (!t.empty() && !n.empty() && t != n)
        return t + " (" + n + ")";
    return !t.empty() ? t : n;
}

void write_line(FILE* f, const std::string& s)
{
    if (f)
        std::fprintf(f, "%s\n", s.c_str());
    if (g_log)
        g_log("worn: " + s);
}

void collect(const vise::Host& host)
{
    g_pages.clear();
    g_page = 0;
    vise::NativeCall c;
    if (host.invoke_native(kPlayerPedId, c) != VISE_OK) {
        overlay_show("Worn styles", "The player could not be found", 6.0f);
        return;
    }
    const vise::NativeHandle h = c.return_handle();
    const EntityHandle ped{h.lo, h.hi};
    uint32_t model = 0;
    {
        vise::NativeCall m;
        m.push_handle(h);
        if (host.invoke_native(kGetEntityModel, m) == VISE_OK)
            model = static_cast<uint32_t>(m.return_u64());
    }
    std::vector<uint32_t> kits, parts;
    if (!ped.valid() || !ped_worn_kits(ped, kits, parts)) {
        overlay_show("Worn styles", "The player's look could not be read", 6.0f);
        if (g_log)
            g_log("worn: the player's look could not be read");
        return;
    }
    build_maps();
    const std::vector<uint32_t> kept_list = kept_style_kits();
    const std::unordered_set<uint32_t> kept(kept_list.begin(), kept_list.end());

    std::vector<Row> rows;
    std::vector<uint32_t> others; // clothes, body ... (no style kind known)
    std::unordered_set<uint32_t> seen;
    for (uint32_t kit : kits) {
        if (!kit || !seen.insert(kit).second)
            continue;
        const bool npc = is_virtual_item(kit);
        uint32_t item = kit;
        AppearanceItem a{};
        bool known = describe_style(kit, a);
        if (!known) {
            if (const auto it = g_item_of_kit.find(kit); it != g_item_of_kit.end()) {
                item = it->second;
                known = describe_style(item, a);
            }
        }
        const uint32_t category = kit_category(kit);
        bool guessed = false;
        if (!known && category) {
            if (const auto it = g_group_of_category.find(category); it != g_group_of_category.end()) {
                a = it->second;
                known = guessed = true;
                item = 0;
            }
        }
        if (!known) {
            others.push_back(kit);
            continue;
        }
        Row r;
        r.order = static_cast<int>(a.group) * 100 + a.sub_page;
        r.kind = kind_text(a);
        r.kit = kit;
        r.item = item;
        r.name = item ? name_of(item, npc) : std::string();
        if (r.name.empty())
            r.name = guessed ? "(no shop item)" : "(no name)";
        r.source = npc ? "NPC style (mod)" : guessed ? "game kit" : "game item";
        if (!npc && item && is_other_characters_style_here(item))
            r.source = "other character's item";
        r.kept = kept.count(kit) != 0;
        rows.push_back(std::move(r));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Row& x, const Row& y) { return x.order < y.order; });

    FILE* f = nullptr;
    if (!g_file.empty())
        _wfopen_s(&f, g_file.c_str(), L"w");
    SYSTEMTIME t;
    GetLocalTime(&t);
    char head[200];
    std::snprintf(head, sizeof head, "ExtendedShops worn styles, %04u-%02u-%02u %02u:%02u:%02u, character model %08X, %zu styles, %zu other kits, %zu parts",
                  t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond, model, rows.size(), others.size(),
                  parts.size());
    write_line(f, head);
    write_line(f, "kind | name | kit | shop item | source | kept by the mod");
    std::vector<std::string> shown;
    char line[320];
    for (const Row& r : rows) {
        char item_text[16] = "-";
        if (r.item)
            std::snprintf(item_text, sizeof item_text, "%08X", r.item);
        std::snprintf(line, sizeof line, "%s | %s | %08X | %s | %s%s", r.kind.c_str(), r.name.c_str(), r.kit, item_text,
                      r.source.c_str(), r.kept ? " | kept" : "");
        write_line(f, line);
        const char* tag = r.source == "NPC style (mod)" ? "NPC" : r.source == "other character's item" ? "other" : r.source == "game kit" ? "kit" : "game";
        std::snprintf(line, sizeof line, "%s: %s  %08X  [%s%s]", r.kind.c_str(), r.name.c_str(), r.kit, tag,
                      r.kept ? ", kept" : "");
        shown.push_back(line);
    }
    std::string rest = "other kits (clothes, body ...):";
    for (uint32_t k : others) {
        std::snprintf(line, sizeof line, " %08X", k);
        rest += line;
    }
    write_line(f, rest);
    rest = "parts:";
    for (uint32_t p : parts) {
        std::snprintf(line, sizeof line, " %08X", p);
        rest += line;
    }
    write_line(f, rest);
    if (f)
        std::fclose(f);
    if (rows.empty())
        shown.push_back("No styles found on the player");

    const size_t pages = (shown.size() + kLinesPerPage - 1) / kLinesPerPage;
    for (size_t p = 0; p < pages; ++p) {
        std::string text;
        for (size_t i = p * kLinesPerPage; i < std::min(shown.size(), (p + 1) * kLinesPerPage); ++i)
            text += (text.empty() ? "" : "\n") + shown[i];
        if (p + 1 == pages)
            text += "\n\nSaved to ExtendedShops_worn_styles.txt";
        g_pages.push_back(std::move(text));
    }
    g_title = "Worn styles (" + std::to_string(rows.size()) + ")";
    g_page_left = 0.0;
}

} // namespace

void worn_styles_configure(const std::wstring& file, void (*log)(const std::string&))
{
    g_file = file;
    g_log = log;
}

void worn_styles_request() { g_asked = true; }

void worn_styles_tick(const vise::Host& host, double dt)
{
    // A file "worn_styles.request" beside the ini asks too (testing without the menu); it is deleted.
    g_since_file_check += dt;
    if (g_since_file_check >= 2.0 && !g_file.empty()) {
        g_since_file_check = 0.0;
        const std::wstring request = g_file.substr(0, g_file.find_last_of(L'\\') + 1) + L"worn_styles.request";
        if (GetFileAttributesW(request.c_str()) != INVALID_FILE_ATTRIBUTES) {
            DeleteFileW(request.c_str());
            g_asked = true;
        }
    }
    if (g_asked.exchange(false))
        collect(host);
    if (g_page >= g_pages.size())
        return;
    g_page_left -= dt;
    if (g_page_left > 0.0)
        return;
    std::string title = g_title;
    if (g_pages.size() > 1)
        title += "  " + std::to_string(g_page + 1) + "/" + std::to_string(g_pages.size());
    if (overlay_show_list(title, g_pages[g_page], static_cast<float>(kPageSeconds))) {
        ++g_page;
        g_page_left = kPageSeconds;
        if (g_page >= g_pages.size())
            g_page_left = 0.0;
    } else {
        g_page_left = 1.0; // the game is not in front: try again
    }
}

} // namespace extshops
