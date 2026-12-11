#include "shop_tabs.hpp"

#include <windows.h>

#include <cstdlib>
#include <cstring>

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

} // namespace

TabResult add_tab_after(uintptr_t image_base, uint32_t shop_type, uint32_t sibling, uint32_t tab)
{
    auto* catalog = *reinterpret_cast<uint8_t**>(image_base + kCatalogRva);
    if (!catalog || !readable(catalog, 0x20))
        return TabResult::NotReady;
    auto* types = *reinterpret_cast<uint8_t**>(catalog + 0x10);
    const uint16_t type_count = *reinterpret_cast<const uint16_t*>(catalog + 0x18);
    if (!types || !type_count || !readable(types, type_count * kTypeBytes))
        return TabResult::NotReady;
    uint8_t* type = nullptr;
    for (uint16_t i = 0; i < type_count && !type; ++i)
        if (*reinterpret_cast<const uint32_t*>(types + i * kTypeBytes) == shop_type)
            type = types + i * kTypeBytes;
    if (!type)
        return TabResult::NotFound;
    const NodeList roots{reinterpret_cast<uint8_t**>(type + 8), reinterpret_cast<uint16_t*>(type + 0x10)};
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
