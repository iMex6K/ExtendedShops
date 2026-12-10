#include "list_probe.hpp"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <mutex>
#include <set>
#include <vector>

namespace allstyles {
namespace {

struct ListStats {
    uint64_t queries = 0;
    uint64_t yes = 0;
    std::set<uint32_t> yes_items;
    std::set<uint32_t> no_items;
};

std::mutex g_mutex;
std::map<uint32_t, ListStats> g_lists;
uint64_t g_unlock_no = 0;
std::map<std::pair<std::string, uint32_t>, uint64_t> g_still_locked;
bool g_dirty = false;
double g_since_flush = 0.0;

constexpr size_t kMaxItemsPerSet = 400;
constexpr size_t kMaxLists = 2000;

} // namespace

void probe_source_list_query(uint32_t list, uint32_t item, bool game_answer)
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (g_lists.size() >= kMaxLists && !g_lists.count(list))
        return;
    ListStats& s = g_lists[list];
    ++s.queries;
    auto& items = game_answer ? s.yes_items : s.no_items;
    if (game_answer)
        ++s.yes;
    if (items.size() < kMaxItemsPerSet && items.insert(item).second)
        g_dirty = true;
}

void probe_unlock_query(uint32_t, bool game_answer)
{
    if (!game_answer) {
        std::lock_guard<std::mutex> g(g_mutex);
        ++g_unlock_no;
    }
}

void probe_unlock_still_locked(const char* native, uint32_t unlock_id)
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (g_still_locked.size() >= 4000)
        return;
    if (g_still_locked[{native, unlock_id}]++ == 0)
        g_dirty = true;
}

void probe_flush(const std::wstring& path, double dt)
{
    g_since_flush += dt;
    if (g_since_flush < 5.0)
        return;
    g_since_flush = 0.0;

    std::string text;
    {
        std::lock_guard<std::mutex> g(g_mutex);
        if (!g_dirty)
            return;
        g_dirty = false;
        char line[128];
        std::snprintf(line, sizeof line, "unlock queries answered no: %llu\r\n\r\n",
                      static_cast<unsigned long long>(g_unlock_no));
        text += line;
        text += "still locked after AllStyles (native id times):\r\n";
        for (const auto& [k, n] : g_still_locked) {
            std::snprintf(line, sizeof line, "  %s %08X %llu\r\n", k.first.c_str(), k.second,
                          static_cast<unsigned long long>(n));
            text += line;
        }
        text += "\r\n";
        for (const auto& [list, s] : g_lists) {
            std::snprintf(line, sizeof line, "list %08X  queries %llu  yes %llu  items yes %zu  no %zu\r\n", list,
                          static_cast<unsigned long long>(s.queries), static_cast<unsigned long long>(s.yes),
                          s.yes_items.size(), s.no_items.size());
            text += line;
            for (const auto* set : {&s.yes_items, &s.no_items}) {
                text += set == &s.yes_items ? "  yes:" : "  no: ";
                int n = 0;
                for (uint32_t item : *set) {
                    std::snprintf(line, sizeof line, " %08X", item);
                    text += line;
                    if (++n % 16 == 0)
                        text += "\r\n      ";
                }
                text += "\r\n";
            }
        }
    }
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(f);
}

} // namespace allstyles
