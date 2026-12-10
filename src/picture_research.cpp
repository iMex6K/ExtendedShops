#include "picture_research.hpp"

#include "virtual_items.hpp"

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_set>

namespace extshops {

namespace {

std::mutex g_mutex;
std::unordered_set<uint32_t> g_keys_seen;
std::unordered_set<uint64_t> g_dictionaries; // the 64-bit value in the middle of a picture
std::unordered_set<uint32_t> g_small;        // the 32-bit values of a picture
std::unordered_set<uint64_t> g_bound_seen;
int g_bound_lines = 0;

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

} // namespace extshops
