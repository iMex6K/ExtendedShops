#include "picture_research.hpp"

#include "virtual_items.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_map>
#include <unordered_set>

namespace extshops {

namespace {

std::mutex g_mutex;
std::unordered_set<uint32_t> g_keys_seen;
std::unordered_set<uint64_t> g_dictionaries; // the 64-bit value in the middle of a picture
std::unordered_set<uint32_t> g_small;        // the 32-bit values of a picture
std::unordered_set<uint64_t> g_bound_seen;
int g_bound_lines = 0;
uint64_t g_last_block_ms = 0; // when an item's UI data was last handed out (the shop menu is open)

bool readable(const void* p, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT)
        return false;
    if (!mbi.Protect || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return false;
    return reinterpret_cast<uintptr_t>(p) + n <= reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
}

} // namespace

void research_ui_block(const void* block, void (*log)(const char*))
{
    const auto* b = static_cast<const uint8_t*>(block);
    if (!b || !readable(b, 0x28))
        return;
    const uint32_t key = *reinterpret_cast<const uint32_t*>(b);
    const auto* images = *reinterpret_cast<const uint32_t* const*>(b + 0x18);
    const uint16_t count = *reinterpret_cast<const uint16_t*>(b + 0x20);
    const uint16_t labels = *reinterpret_cast<const uint16_t*>(b + 0x10);
    const bool ok = images && count && count <= 16 && readable(images, count * 24u);
    std::lock_guard<std::mutex> g(g_mutex);
    g_last_block_ms = GetTickCount64();
    if (ok)
        for (size_t i = 0; i < count; ++i) {
            const uint32_t* im = images + i * 6;
            g_dictionaries.insert(uint64_t(im[3]) << 32 | im[2]);
            for (int d : {0, 1, 4, 5})
                if (im[d])
                    g_small.insert(im[d]);
        }
    if (g_keys_seen.size() >= 150 || !g_keys_seen.insert(key).second)
        return;
    char line[700];
    int n = std::snprintf(line, sizeof line, "dev: UI data handed out for %08X (%s): %u labels, %u pictures", key,
                          is_virtual_item(key) ? "NPC style" : is_other_characters_style_here(key) ? "other character's"
                                                                                                   : "game item",
                          labels, count);
    if (ok)
        for (size_t i = 0; i < count && i < 4; ++i) {
            const uint32_t* im = images + i * 6;
            n += std::snprintf(line + n, sizeof line - n, " | %08X %08X %08X%08X %08X %08X", im[0], im[1], im[3], im[2],
                               im[4], im[5]);
        }
    log(line);
}

// Every kind of value the open shop menu binds: one line per path (the source's hashes), then up to five more
// values of that path, to find by comparison which path carries a tile's picture.
void research_all_binds(const void* value, size_t size, const void* source, void (*log)(const char*))
{
    struct Path {
        int id;
        int values;
        uint64_t last[6];
    };
    static std::unordered_map<uint64_t, Path> paths;
    static int lines = 0;
    if (size == 0 || size > 32 || !source)
        return;
    if (GetTickCount64() - g_last_block_ms > 20000)
        return;
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (at < 0x10000 || !readable(value, size) || !readable(source, 0x60))
        return;
    const auto* s = static_cast<const uint64_t*>(source);
    uint64_t h = size;
    for (size_t i = 3; i < 10; ++i)
        h = h * 1099511628211ull ^ s[i];
    uint64_t v = 0;
    std::memcpy(&v, value, size < 8 ? size : 8);
    std::lock_guard<std::mutex> g(g_mutex);
    if (lines >= 2500)
        return;
    auto it = paths.find(h);
    char line[400];
    if (it == paths.end()) {
        if (paths.size() >= 500)
            return;
        Path p{static_cast<int>(paths.size()) + 1, 1, {v}};
        paths.emplace(h, p);
        int n = std::snprintf(line, sizeof line, "dev: bind path #%d, %zu bytes, source", p.id, size);
        for (size_t i = 3; i < 10; ++i)
            n += std::snprintf(line + n, sizeof line - n, " %llX", static_cast<unsigned long long>(s[i]));
        n += std::snprintf(line + n, sizeof line - n, "; value");
        for (size_t i = 0; i < size; ++i)
            n += std::snprintf(line + n, sizeof line - n, i % 4 ? "%02X" : " %02X", static_cast<const uint8_t*>(value)[i]);
        ++lines;
        log(line);
        return;
    }
    Path& p = it->second;
    if (p.values >= 6)
        return;
    for (int i = 0; i < p.values; ++i)
        if (p.last[i] == v)
            return;
    p.last[p.values++] = v;
    int n = std::snprintf(line, sizeof line, "dev: bind path #%d value", p.id);
    for (size_t i = 0; i < size; ++i)
        n += std::snprintf(line + n, sizeof line - n, i % 4 ? "%02X" : " %02X", static_cast<const uint8_t*>(value)[i]);
    ++lines;
    log(line);
}

void research_bound_picture(const void* value, size_t size, const void* source, void (*log)(const char*))
{
    if (size != 4 && size != 8 && size != 16 && size != 24 && size != 32)
        return;
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (at < 0x10000 || (at & 3) || !readable(value, size))
        return;
    std::lock_guard<std::mutex> g(g_mutex);
    if (g_bound_lines >= 200)
        return;
    bool hit = false;
    uint64_t first = 0;
    if (size == 4) {
        const uint32_t v = *static_cast<const uint32_t*>(value);
        hit = v && g_small.count(v);
        first = v;
    } else {
        const auto* q = static_cast<const uint64_t*>(value);
        first = q[0];
        for (size_t i = 0; i < size / 8 && !hit; ++i)
            hit = q[i] && (g_dictionaries.count(q[i]) || g_small.count(static_cast<uint32_t>(q[i])) ||
                           g_small.count(static_cast<uint32_t>(q[i] >> 32)));
    }
    if (!hit)
        return;
    uint64_t path = 0;
    const auto* s = static_cast<const uint64_t*>(source);
    const bool source_ok = source && readable(source, 0x70);
    if (source_ok)
        for (size_t i = 4; i < 14; ++i)
            path = path * 31 + s[i];
    if (!g_bound_seen.insert(first * 1000003u + path).second)
        return;
    ++g_bound_lines;
    char line[600];
    int n = std::snprintf(line, sizeof line, "dev: picture value bound, %zu bytes:", size);
    for (size_t i = 0; i < size; i += 4)
        n += std::snprintf(line + n, sizeof line - n, " %08X", *reinterpret_cast<const uint32_t*>(at + i));
    if (source_ok) {
        n += std::snprintf(line + n, sizeof line - n, "; source:");
        for (size_t i = 1; i < 14; ++i)
            n += std::snprintf(line + n, sizeof line - n, " %llX", static_cast<unsigned long long>(s[i]));
    }
    log(line);
}

void research_tile_key(void* value, const void* source, void (*log)(const char*))
{
    static thread_local uintptr_t page = 0;
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (at < 0x10000 || (at & 3))
        return;
    if ((at & ~uintptr_t(0xFFF)) != page) {
        if (!readable(value, 4))
            return;
        page = at & ~uintptr_t(0xFFF);
    }
    auto* cell = static_cast<uint32_t*>(value);
    const uint32_t key = *cell;
    if (!is_virtual_item(key))
        return;
    const bool whole = readable(cell, 0x28);
    const bool tile = whole && cell[1] == 0 && *(reinterpret_cast<const uint8_t*>(cell) + 0x24) == 1;
    static int lines = 0;
    std::lock_guard<std::mutex> g(g_mutex);
    if (lines >= 60)
        return;
    ++lines;
    char line[420];
    int n = std::snprintf(line, sizeof line, "dev: NPC style key %08X bound (%s), source", key,
                          tile ? "looks like a tile's key" : "other use");
    const auto* src = static_cast<const uint64_t*>(source);
    if (readable(src, 0x50))
        for (int i = 3; i < 10 && n < 380; ++i)
            n += std::snprintf(line + n, sizeof line - n, " %llX", static_cast<unsigned long long>(src[i]));
    n += std::snprintf(line + n, sizeof line - n, "; after it");
    for (int i = 1; whole && i < 10 && n < 400; ++i)
        n += std::snprintf(line + n, sizeof line - n, " %08X", cell[i]);
    log(line);
}

void research_tile_picture(void* value, size_t size, void (*log)(const char*))
{
    constexpr uint64_t kKnownPicture = 0x0A8BC6139C4FB713ull; // asked for by the barber menu and found (log, 0.14.2)
    constexpr size_t kPictureAfterKey = 0x1C, kSwitchAfterKey = 0x24;
    const size_t after_key = size == 8 ? kPictureAfterKey : size == 1 ? kSwitchAfterKey : 0;
    const auto at = reinterpret_cast<uintptr_t>(value);
    if (!after_key || at < 0x10000)
        return;
    auto* model = reinterpret_cast<uint8_t*>(at - after_key); // at the key
    if ((reinterpret_cast<uintptr_t>(model) & 3) || !readable(model, 0x28))
        return;
    uint32_t key;
    std::memcpy(&key, model, 4);
    if (!is_virtual_item(key))
        return;
    MEMORY_BASIC_INFORMATION mbi{};
    if (!VirtualQuery(model, &mbi, sizeof mbi) || !(mbi.Protect & (PAGE_READWRITE | PAGE_EXECUTE_READWRITE)))
        return;
    uint64_t picture;
    std::memcpy(&picture, model + kPictureAfterKey, 8);
    const uint8_t no_picture = model[kSwitchAfterKey];
    if (picture != 0 && picture != kKnownPicture)
        return; // not a tile model, or a tile with a picture of its own
    std::memcpy(model + kPictureAfterKey, &kKnownPicture, 8);
    model[kSwitchAfterKey] = 0;
    static int lines = 0;
    std::lock_guard<std::mutex> g(g_mutex);
    if (lines >= 40)
        return;
    ++lines;
    char line[200];
    std::snprintf(line, sizeof line, "dev: tile of NPC style %08X given a picture at the bind of its %s (switch was %u)",
                  key, size == 8 ? "picture key" : "switch", no_picture);
    log(line);
}

} // namespace extshops
