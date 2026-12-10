#include "native_trace.hpp"

#include "game_image.hpp"
#include "hair_keeper.hpp"
#include "trace_sites.hpp"
#include "virtual_items.hpp"

#include <MinHook.h>

#include <windows.h>

#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <mutex>
#include <tuple>
#include <utility>
#include <vector>

namespace allstyles {
namespace {

struct NativeCallContext {
    uint64_t* args;
    uint64_t* result;
    int32_t arg_count;
    int32_t reserved;
};
using Handler = void (*)(NativeCallContext*);

constexpr size_t kSites = std::size(kTraceSites);
Handler g_orig[kSites] = {};
// Natives whose first argument may be an item key: virtual items are answered by their template there.
bool g_alias[kSites] = {};
size_t g_fillout_item_info = SIZE_MAX;
size_t g_fillout_item_by_name = SIZE_MAX;
size_t g_insert_outfit_item = SIZE_MAX;
size_t g_apply_to_ped = SIZE_MAX;
size_t g_inventory_filter = SIZE_MAX;
size_t g_validate_item_list = SIZE_MAX;
size_t g_all_kit_info = SIZE_MAX;
size_t g_kit_props = SIZE_MAX;
std::atomic<int> g_prop_dumps{0};
void (*g_trace_log)(const std::string&) = nullptr;
std::atomic<int> g_dumps{0};
size_t g_copy_appearance = SIZE_MAX;
size_t g_apply_item_collection = SIZE_MAX;
bool (*g_validate_fix)(const void*, uint32_t) = nullptr;
std::atomic<uint32_t> g_aliased_calls{0};

bool starts_with(const char* s, const char* prefix)
{
    while (*prefix)
        if (*s++ != *prefix++)
            return false;
    return true;
}

bool equals(const char* a, const char* b) { return std::strcmp(a, b) == 0; }

// Calls the game's handler; a virtual item key in argument 0 is swapped for its template while it runs.
void call_with_alias(size_t site, NativeCallContext* c)
{
    // Kit properties of NPC tattoos come from the template too: the studio reads the pose (lying on the belly
    // for the back ...) from them, and NPC kits do not have the shop's values.
    // The other character's tattoos borrow them from an own tattoo of the same list.
    if (site == g_kit_props && c->arg_count >= 1 && c->args) {
        const uint32_t own = pose_stand_in(static_cast<uint32_t>(c->args[0]));
        if (own) {
            const uint64_t original = c->args[0];
            c->args[0] = (original & 0xFFFFFFFF00000000ull) | own;
            g_orig[site](c);
            c->args[0] = original;
            return;
        }
    }
    const bool alias = g_alias[site] || (site == g_kit_props && c->arg_count >= 1 && c->args &&
                                         is_virtual_tattoo(static_cast<uint32_t>(c->args[0])));
    if (!alias || c->arg_count < 1 || !c->args || !is_virtual_item(static_cast<uint32_t>(c->args[0]))) {
        g_orig[site](c);
        return;
    }
    const uint32_t stand_in = virtual_template(static_cast<uint32_t>(c->args[0]));
    if (!stand_in) {
        g_orig[site](c);
        return;
    }
    const uint64_t original = c->args[0];
    const uint32_t key = static_cast<uint32_t>(original);
    c->args[0] = (original & 0xFFFFFFFF00000000ull) | stand_in;
    g_orig[site](c);
    c->args[0] = original;
    g_aliased_calls.fetch_add(1, std::memory_order_relaxed);
    // Item info: cell 0 = sub-category << 32 | key, cell 3 = kit. Hand back the virtual key as both.
    if ((site == g_fillout_item_info || site == g_fillout_item_by_name) && c->arg_count >= 2 && c->args[1]) {
        auto* cells = reinterpret_cast<uint64_t*>(c->args[1]);
        if (static_cast<uint32_t>(cells[0]) == stand_in)
            cells[0] = (cells[0] & 0xFFFFFFFF00000000ull) | key;
        if (site == g_fillout_item_info && static_cast<uint32_t>(cells[3]) == stand_in)
            cells[3] = (cells[3] & 0xFFFFFFFF00000000ull) | key;
    }
}
std::atomic<bool> g_on{false};

// One distinct call: native, first three arguments, first result cell.
using CallKey = std::tuple<uint16_t, uint64_t, uint64_t, uint64_t, uint64_t>;
std::mutex g_mutex;
std::map<CallKey, uint32_t> g_calls; // -> times seen
std::map<uint16_t, uint64_t> g_totals;
uint64_t g_order = 0;
std::map<CallKey, uint64_t> g_first; // -> order of first sight
bool g_dirty = false;
double g_since_flush = 0.0;
constexpr size_t kMaxDistinct = 150000;
bool g_noisy[kSites] = {}; // called thousands of times a frame: counted, not listed
bool g_chatty[kSites] = {}; // listed once as distinct calls, but left out of the call sequence

// The call sequence: every call in order (repeats of the same call in a row folded), for the order of a purchase.
struct SeqEntry {
    CallKey key;
    uint32_t times;
};
std::vector<SeqEntry> g_sequence;
constexpr size_t kMaxSequence = 60000;

void record(size_t site, const NativeCallContext* c)
{
    const int n = c->arg_count;
    const auto arg = [&](int i) -> uint64_t { return i < n && c->args ? c->args[i] : ~0ull; };
    const CallKey k{static_cast<uint16_t>(site), arg(0), arg(1), arg(2), c->result ? c->result[0] : 0};
    std::lock_guard<std::mutex> g(g_mutex);
    ++g_totals[static_cast<uint16_t>(site)];
    if (g_noisy[site])
        return;
    if (!g_chatty[site] && g_sequence.size() < kMaxSequence) {
        if (!g_sequence.empty() && g_sequence.back().key == k)
            ++g_sequence.back().times;
        else
            g_sequence.push_back({k, 1});
    }
    auto it = g_calls.find(k);
    if (it != g_calls.end()) {
        ++it->second;
        return;
    }
    if (g_calls.size() >= kMaxDistinct)
        return;
    g_calls.emplace(k, 1);
    g_first.emplace(k, g_order++);
    g_dirty = true;
}

template <size_t I>
void detour(NativeCallContext* c)
{
    if (I == g_insert_outfit_item)
        hair_keeper_on_insert(c->args, c->arg_count);
    else if (I == g_apply_to_ped)
        hair_keeper_on_apply(c->args, c->arg_count);
    else if (I == g_copy_appearance)
        hair_keeper_on_copy_appearance(c->args, c->arg_count);
    else if (I == g_inventory_filter)
        hair_keeper_on_inventory_lookup();
    else if (I == g_apply_item_collection)
        hair_keeper_on_purchase_applied();
    call_with_alias(I, c);
    if (I == g_validate_item_list && c->arg_count >= 2 && c->result && c->args) {
        const auto* list = reinterpret_cast<const void*>(c->args[1]);
        const uint32_t error = static_cast<uint32_t>(c->result[0]);
        hair_keeper_on_purchase_check(list, error);
        if (error != 0 && g_validate_fix && g_validate_fix(list, error))
            c->result[0] = 0;
    }
    if (c->arg_count >= 0 && g_on.load(std::memory_order_relaxed)) {
        record(I, c);
        if (I == g_all_kit_info && g_trace_log && c->arg_count >= 3 && c->args &&
            g_dumps.fetch_add(1, std::memory_order_relaxed) < 40) {
            char head[96];
            std::snprintf(head, sizeof head, "kit info of item %llX: ",
                          static_cast<unsigned long long>(c->args[1]));
            g_trace_log(head + hex_dump(reinterpret_cast<const void*>(c->args[2]), 160));
        }
        if (I == g_kit_props && g_trace_log && c->arg_count >= 3 && c->args &&
            g_prop_dumps.fetch_add(1, std::memory_order_relaxed) < 80) {
            char head[96];
            std::snprintf(head, sizeof head, "kit properties of %08X (mask %llX)%s: ", static_cast<uint32_t>(c->args[0]),
                          static_cast<unsigned long long>(c->args[1]),
                          is_virtual_item(static_cast<uint32_t>(c->args[0])) ? " NPC" : "");
            g_trace_log(head + hex_dump(reinterpret_cast<const void*>(c->args[2]), 96));
        }
    }
}

template <size_t... I>
constexpr auto make_detours(std::index_sequence<I...>)
{
    return std::array<Handler, sizeof...(I)>{&detour<I>...};
}

} // namespace

int install_trace_hooks(uintptr_t base, std::string& details)
{
    static const auto detours = make_detours(std::make_index_sequence<kSites>{});
    int hooked = 0;
    for (size_t i = 0; i < kSites; ++i) {
        const char* name = kTraceSites[i].name;
        g_alias[i] = starts_with(name, "ITEMDATABASE::") || starts_with(name, "INVENTORY::") ||
                     starts_with(name, "UNLOCK::");
        g_noisy[i] = starts_with(name, "INVENTORY::INVENTORY_IS_INVENTORY_ITEM_EQUIPPED") ||
                     starts_with(name, "INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD");
        if (starts_with(name, "ITEMDATABASE::ITEMDATABASE_FILLOUT_ITEM_INFO"))
            g_fillout_item_info = i;
        g_chatty[i] = starts_with(name, "ITEMDATABASE::_ITEMDATABASE_IS_KEY_VALID") ||
                      starts_with(name, "ITEMDATABASE::_ITEMDATABASE_GET_ITEM_COMPATIBLE_SLOTS") ||
                      starts_with(name, "INVENTORY::_INVENTORY_FIND_GUID_AT_SLOT") ||
                      starts_with(name, "INVENTORY::_GET_ALL_INVENTORY_ITEMS_FOR_SLOT");
        if (equals(name, "MISC::_INSERT_OUTFIT_COLLECTION_ITEM"))
            g_insert_outfit_item = i;
        if (equals(name, "INVENTORY::_ADD_INVENTORY_ITEM_TO_PED"))
            g_apply_to_ped = i;
        if (equals(name, "INVENTORY::_INVENTORY_APPLY_ITEM_COLLECTION"))
            g_apply_item_collection = i;
        if (equals(name, "MISC::_COPY_APPEARANCE_OF_PED_TO_OUTFIT_COLLECTION"))
            g_copy_appearance = i;
        if (equals(name, "MISC::_GET_KIT_PROPERTY_VALUES"))
            g_kit_props = i;
        if (equals(name, "INVENTORY::_INVENTORY_GET_ALL_KIT_INFO"))
            g_all_kit_info = i;
        if (equals(name, "INVENTORY::_INVENTORY_VALIDATE_ITEM_LIST"))
            g_validate_item_list = i;
        if (equals(name, "INVENTORY::_INVENTORY_CREATE_ITEM_COLLECTION_WITH_FILTER"))
            g_inventory_filter = i;
        if (starts_with(name, "ITEMDATABASE::ITEMDATABASE_FILLOUT_ITEM_BY_NAME"))
            g_fillout_item_by_name = i;
        const uintptr_t target = base + kTraceSites[i].rva;
        if (!is_native_handler(target, kTraceSites[i].hash))
            continue;
        void* tramp = nullptr;
        if (MH_CreateHook(reinterpret_cast<void*>(target), reinterpret_cast<void*>(detours[i]), &tramp) != MH_OK)
            continue;
        g_orig[i] = reinterpret_cast<Handler>(tramp);
        if (MH_QueueEnableHook(reinterpret_cast<void*>(target)) == MH_OK)
            ++hooked;
    }
    // One thread suspension for all hooks instead of one per hook.
    if (MH_ApplyQueued() != MH_OK)
        hooked = 0;
    details += "tracer: " + std::to_string(hooked) + " of " + std::to_string(kSites) + " natives hooked\n";
    return hooked;
}

void set_validate_item_list_fix(bool (*fix)(const void*, uint32_t)) { g_validate_fix = fix; }

void set_trace_log(void (*log)(const std::string&)) { g_trace_log = log; }

std::string hex_dump(const void* p, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi{};
    if (!p || !VirtualQuery(p, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
        (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD)) ||
        reinterpret_cast<uintptr_t>(p) + n > reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize)
        return "";
    std::string out;
    char b[12];
    for (size_t i = 0; i < n; i += 4) {
        uint32_t v;
        std::memcpy(&v, static_cast<const uint8_t*>(p) + i, 4);
        std::snprintf(b, sizeof b, "%08X ", v);
        out += b;
        if (i % 32 == 28)
            out += "| ";
    }
    return out;
}

void set_trace_enabled(bool on)
{
    if (on) { // a fresh trace each time it is switched on
        std::lock_guard<std::mutex> g(g_mutex);
        g_calls.clear();
        g_first.clear();
        g_totals.clear();
        g_order = 0;
        g_sequence.clear();
        g_dirty = true;
    }
    g_on = on;
}
bool trace_enabled() { return g_on; }

namespace {
void write_file(const std::wstring& path, const std::string& text)
{
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(f);
}
} // namespace

void trace_flush(const std::wstring& path, double dt)
{
    g_since_flush += dt;
    if (g_since_flush < 3.0)
        return;
    g_since_flush = 0.0;
    std::string text, seq;
    {
        std::lock_guard<std::mutex> g(g_mutex);
        if (!g_dirty)
            return;
        g_dirty = false;
        char line[256];
        text += "calls per native:\r\n";
        for (const auto& [site, n] : g_totals) {
            std::snprintf(line, sizeof line, "%10llu  %s\r\n", static_cast<unsigned long long>(n),
                          kTraceSites[site].name);
            text += line;
        }
        text += "\r\ndistinct calls in order of first sight: native  arg0 arg1 arg2 -> result0  (times)\r\n";
        std::multimap<uint64_t, std::pair<CallKey, uint32_t>> ordered;
        for (const auto& [k, n] : g_calls)
            ordered.emplace(g_first[k], std::make_pair(k, n));
        for (const auto& [order, kn] : ordered) {
            const auto& [k, n] = kn;
            std::snprintf(line, sizeof line, "%s  %llX %llX %llX -> %llX  (%u)\r\n", kTraceSites[std::get<0>(k)].name,
                          static_cast<unsigned long long>(std::get<1>(k)), static_cast<unsigned long long>(std::get<2>(k)),
                          static_cast<unsigned long long>(std::get<3>(k)), static_cast<unsigned long long>(std::get<4>(k)),
                          n);
            text += line;
        }
        seq = "every call in order (same call in a row folded): native  arg0 arg1 arg2 -> result0  (times)\r\n";
        for (const SeqEntry& e : g_sequence) {
            const CallKey& k = e.key;
            std::snprintf(line, sizeof line, "%s  %llX %llX %llX -> %llX  (%u)\r\n", kTraceSites[std::get<0>(k)].name,
                          static_cast<unsigned long long>(std::get<1>(k)), static_cast<unsigned long long>(std::get<2>(k)),
                          static_cast<unsigned long long>(std::get<3>(k)), static_cast<unsigned long long>(std::get<4>(k)),
                          e.times);
            seq += line;
        }
    }
    write_file(path, text);
    std::wstring seq_path = path;
    const size_t dot = seq_path.rfind(L'.');
    seq_path.insert(dot == std::wstring::npos ? seq_path.size() : dot, L"_sequence");
    write_file(seq_path, seq);
}

} // namespace allstyles
