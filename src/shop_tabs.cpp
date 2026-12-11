#include "shop_tabs.hpp"

#include <windows.h>

#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace extshops {

namespace {

// The shop catalog in memory (read from the game's own lookups at RVA 0x3E9B500 and 0x3E9BF10):
//   catalog pointer at kCatalogRva: +0x10 shop types (40 bytes each, sorted by key), +0x18 their count (u16)
//   shop type: +0 key, +8 root nodes (array of node pointers), +0x10 their count (u16)
//   node:      +0 key (also the label of its title), +4 kind of node (the same for all tabs of a level), +8 flags, +0x10 a switch, +0x18 child nodes (array of node pointers),
//              +0x20 their count (u16), +0x28 items, +0x30 their count (u16)
constexpr uint32_t kCatalogRva = 0x0ABB8E50u;
constexpr size_t kTypeBytes = 40;
constexpr size_t kNodeBytes = 0x38;
constexpr uint16_t kMostChildren = 64;
constexpr int kDeepest = 8;

struct NodeList {
    uint8_t** nodes;  // where the array pointer lies
    uint16_t* count;  // where the count lies (the capacity follows it)
};

bool readable(const void* p, size_t n, bool writable = false)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    if (!mbi.Protect || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    if (writable && !(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE | PAGE_WRITECOPY)))
        return false;
    return reinterpret_cast<uintptr_t>(p) + n <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
}

bool list_ok(const NodeList& l)
{
    return *l.count <= kMostChildren && (*l.count == 0 || readable(*l.nodes, *l.count * sizeof(void*)));
}

uint8_t* node_at(const NodeList& l, uint16_t i)
{
    auto* node = reinterpret_cast<uint8_t**>(*l.nodes)[i];
    return readable(node, kNodeBytes) ? node : nullptr;
}

// The list that holds a node with this key, searched from `l` downwards; `index` gets the node's place in it.
bool find_list_of(NodeList l, uint32_t key, int depth, NodeList& found, uint16_t& index)
{
    if (depth > kDeepest || !list_ok(l))
        return false;
    for (uint16_t i = 0; i < *l.count; ++i) {
        const uint8_t* node = node_at(l, i);
        if (node && *reinterpret_cast<const uint32_t*>(node) == key) {
            found = l;
            index = i;
            return true;
        }
    }
    for (uint16_t i = 0; i < *l.count; ++i) {
        uint8_t* node = node_at(l, i);
        if (!node)
            continue;
        const NodeList children{reinterpret_cast<uint8_t**>(node + 0x18), reinterpret_cast<uint16_t*>(node + 0x20)};
        if (find_list_of(children, key, depth + 1, found, index))
            return true;
    }
    return false;
}

// The root nodes of a shop type. False with `ready` false while the catalog is not loaded.
bool roots_of(uintptr_t image_base, uint32_t shop_type, NodeList& roots, bool& ready)
{
    ready = false;
    auto* catalog = *reinterpret_cast<uint8_t**>(image_base + kCatalogRva);
    if (!catalog || !readable(catalog, 0x20))
        return false;
    auto* types = *reinterpret_cast<uint8_t**>(catalog + 0x10);
    const uint16_t type_count = *reinterpret_cast<const uint16_t*>(catalog + 0x18);
    if (!types || !type_count || !readable(types, type_count * kTypeBytes))
        return false;
    ready = true;
    for (uint16_t i = 0; i < type_count; ++i)
        if (*reinterpret_cast<const uint32_t*>(types + i * kTypeBytes) == shop_type) {
            uint8_t* type = types + i * kTypeBytes;
            roots = {reinterpret_cast<uint8_t**>(type + 8), reinterpret_cast<uint16_t*>(type + 0x10)};
            return true;
        }
    return false;
}

NodeList children_of(uint8_t* node)
{
    return {reinterpret_cast<uint8_t**>(node + 0x18), reinterpret_cast<uint16_t*>(node + 0x20)};
}

uint32_t key_of(const uint8_t* node) { return *reinterpret_cast<const uint32_t*>(node); }

uint8_t* find_in(const NodeList& l, uint32_t key)
{
    for (uint16_t i = 0; i < *l.count; ++i)
        if (uint8_t* node = node_at(l, i); node && key_of(node) == key)
            return node;
    return nullptr;
}

// A node like `model` (key, kind, flags) and its child nodes, all without items. Never freed.
uint8_t* empty_copy(uint8_t* model, int depth)
{
    auto* node = static_cast<uint8_t*>(std::calloc(1, kNodeBytes + 8));
    if (!node)
        return nullptr;
    std::memcpy(node, model, 0x18);
    const NodeList theirs = children_of(model);
    if (depth >= kDeepest || !list_ok(theirs) || *theirs.count == 0)
        return node;
    auto** nodes = static_cast<uint8_t**>(std::calloc(*theirs.count, sizeof(void*)));
    if (!nodes)
        return node;
    uint16_t n = 0;
    for (uint16_t i = 0; i < *theirs.count; ++i)
        if (uint8_t* child = node_at(theirs, i))
            if (uint8_t* copy = empty_copy(child, depth + 1))
                nodes[n++] = copy;
    *reinterpret_cast<uint8_t***>(node + 0x18) = nodes;
    reinterpret_cast<uint16_t*>(node + 0x20)[0] = n;
    reinterpret_cast<uint16_t*>(node + 0x20)[1] = n;
    return node;
}

// Appends empty copies of the nodes `from` has and `to` lacks; goes down into the nodes both have.
std::vector<uint32_t>* g_added_keys = nullptr; // filled while share_missing_tabs runs

int add_missing(NodeList to, NodeList from, int depth)
{
    if (depth > kDeepest || !list_ok(to) || !list_ok(from))
        return 0;
    int added = 0;
    std::vector<uint8_t*> missing;
    for (uint16_t i = 0; i < *from.count; ++i) {
        uint8_t* theirs = node_at(from, i);
        if (!theirs)
            continue;
        if (uint8_t* ours = find_in(to, key_of(theirs)))
            added += add_missing(children_of(ours), children_of(theirs), depth + 1);
        else
            missing.push_back(theirs);
    }
    const uint16_t count = *to.count;
    if (missing.empty() || count + missing.size() > kMostChildren || !readable(to.nodes, 8, true) ||
        !readable(to.count, 4, true))
        return added;
    auto** nodes = static_cast<uint8_t**>(std::malloc((count + missing.size()) * sizeof(void*)));
    if (!nodes)
        return added;
    if (count)
        std::memcpy(nodes, *to.nodes, count * sizeof(void*));
    uint16_t n = count;
    for (uint8_t* theirs : missing)
        if (uint8_t* copy = empty_copy(theirs, depth)) {
            nodes[n++] = copy;
            if (g_added_keys)
                g_added_keys->push_back(key_of(theirs));
        }
    *to.nodes = reinterpret_cast<uint8_t*>(nodes); // the game's old array stays as it is
    to.count[0] = n;
    to.count[1] = n;
    return added + (n - count);
}

// One line per node down to the tabs: key, child count, item count.
void describe(NodeList l, int depth, std::string& out)
{
    if (depth > 2 || !list_ok(l))
        return;
    for (uint16_t i = 0; i < *l.count; ++i) {
        uint8_t* node = node_at(l, i);
        if (!node)
            continue;
        char text[64];
        std::snprintf(text, sizeof text, "%s%08X(%u tabs, %u items)", depth ? " " : " | ", key_of(node),
                      *reinterpret_cast<const uint16_t*>(node + 0x20), *reinterpret_cast<const uint16_t*>(node + 0x30));
        out += text;
        describe(children_of(node), depth + 1, out);
    }
}

} // namespace

std::string describe_shop_tree(uintptr_t image_base, uint32_t shop_type)
{
    NodeList roots{};
    bool ready = false;
    std::string out;
    if (roots_of(image_base, shop_type, roots, ready))
        describe(roots, 0, out);
    return out;
}

int share_missing_tabs(uintptr_t image_base, uint32_t shop_type, uint32_t other_type, std::vector<uint32_t>* added_keys)
{
    g_added_keys = added_keys;
    struct Reset {
        ~Reset() { g_added_keys = nullptr; }
    } reset;
    NodeList ours{}, theirs{};
    bool ready = false;
    if (!roots_of(image_base, shop_type, ours, ready) || !roots_of(image_base, other_type, theirs, ready))
        return ready ? 0 : -1;
    if (!list_ok(ours) || !list_ok(theirs))
        return 0;
    // The two barbers have one root node each, with different keys ("Barber", "Hair & Makeup"): the same place.
    if (*ours.count == 1 && *theirs.count == 1 && node_at(ours, 0) && node_at(theirs, 0) &&
        key_of(node_at(ours, 0)) != key_of(node_at(theirs, 0)))
        return add_missing(children_of(node_at(ours, 0)), children_of(node_at(theirs, 0)), 1);
    return add_missing(ours, theirs, 0);
}

TabResult add_tab_after(uintptr_t image_base, uint32_t shop_type, uint32_t sibling, uint32_t tab)
{
    NodeList roots{};
    bool ready = false;
    if (!roots_of(image_base, shop_type, roots, ready))
        return ready ? TabResult::NotFound : TabResult::NotReady;
    NodeList list{};
    uint16_t at = 0;
    if (find_list_of(roots, tab, 0, list, at)) {
        // An earlier load of the mod in this game session added it. Put it behind `sibling` if it is elsewhere.
        auto** nodes = reinterpret_cast<uint8_t**>(*list.nodes);
        uint16_t after = *list.count;
        for (uint16_t i = 0; i < *list.count; ++i)
            if (node_at(list, i) && *reinterpret_cast<const uint32_t*>(nodes[i]) == sibling)
                after = i;
        if (after == *list.count || at == after + 1 || !readable(nodes, *list.count * sizeof(void*), true))
            return TabResult::AlreadyThere;
        uint8_t* const node = nodes[at];
        if (at < after) { // sibling moves one place forward, the tab goes where it was
            std::memmove(nodes + at, nodes + at + 1, (after - at) * sizeof(void*));
            nodes[after] = node;
        } else {
            std::memmove(nodes + after + 2, nodes + after + 1, (at - after - 1) * sizeof(void*));
            nodes[after + 1] = node;
        }
        return TabResult::Moved;
    }
    if (!find_list_of(roots, sibling, 0, list, at))
        return TabResult::NotFound;
    if (*list.count >= kMostChildren || !readable(list.nodes, 8, true) || !readable(list.count, 4, true))
        return TabResult::NotFound;
    // Neither block is ever freed: the game reads its tree for the whole session.
    const uint16_t count = *list.count;
    auto* node = static_cast<uint8_t*>(std::calloc(1, kNodeBytes + 8));
    auto** nodes = static_cast<uint8_t**>(std::malloc((count + 1u) * sizeof(void*)));
    if (!node || !nodes) {
        std::free(node);
        std::free(nodes);
        return TabResult::NotReady;
    }
    std::memcpy(node, node_at(list, at), 0x18); // kind, flags and switch of the tab next to it; no children, no items
    *reinterpret_cast<uint32_t*>(node) = tab;
    auto** old = reinterpret_cast<uint8_t**>(*list.nodes);
    std::memcpy(nodes, old, (at + 1u) * sizeof(void*));
    nodes[at + 1] = node;
    std::memcpy(nodes + at + 2, old + at + 1, (count - at - 1u) * sizeof(void*));
    *list.nodes = reinterpret_cast<uint8_t*>(nodes);
    list.count[0] = static_cast<uint16_t>(count + 1); // count
    list.count[1] = static_cast<uint16_t>(count + 1); // capacity
    return TabResult::Added;
}

} // namespace extshops
