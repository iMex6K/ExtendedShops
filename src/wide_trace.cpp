// ExtendedShops - wide research trace (see wide_trace.hpp).
#include "wide_trace.hpp"

#include <windows.h>

#include <MinHook.h>
#include <array>
#include <atomic>
#include <cstdio>
#include <utility>

#include "alias_sites.hpp"
#include "game_image.hpp"
#include "wide_sites.hpp"

namespace extshops {
namespace {

constexpr size_t kSites = std::size(kWideSites);
constexpr size_t kAliases = std::size(kAliasSites);
constexpr int kMostLines = 3000;

enum Phase : int { kOff = 0, kBaseline = 1, kWatch = 2 };

Handler g_orig[kSites] = {};
std::atomic<uint8_t> g_state[kSites + kAliases] = {}; // 0 unseen, 1 seen in the baseline, 2 logged in the watch
void (*g_log)(const std::string&) = nullptr;
uintptr_t g_game_lo = 0, g_game_hi = 0;
std::atomic<int> g_phase{kOff};
std::atomic<int> g_lines{0};
std::atomic<uint64_t> g_start_ms{0};
std::wstring g_dir;
double g_since_check = 0.0, g_left = 0.0, g_watch_seconds = 120.0;

void note(size_t slot, const char* name, const uint64_t* args, int n, bool have_result, uint64_t result)
{
    const int phase = g_phase.load(std::memory_order_relaxed);
    if (phase == kOff)
        return;
    std::atomic<uint8_t>& st = g_state[slot];
    if (st.load(std::memory_order_relaxed) != 0)
        return;
    if (phase == kBaseline) {
        st.store(1, std::memory_order_relaxed);
        return;
    }
    uint8_t expected = 0;
    if (!st.compare_exchange_strong(expected, 2) || !g_log || g_lines.fetch_add(1) >= kMostLines)
        return;
    const double at = static_cast<double>(GetTickCount64() - g_start_ms.load()) / 1000.0;
    char line[400];
    int len = std::snprintf(line, sizeof line, "wide trace: new at %.1f s: %s(", at, name);
    for (int i = 0; i < n && i < 6 && len > 0 && len < static_cast<int>(sizeof line); ++i)
        len += std::snprintf(line + len, sizeof line - len, "%s%llX", i ? ", " : "",
                             static_cast<unsigned long long>(args[i]));
    if (len > 0 && len < static_cast<int>(sizeof line)) {
        if (have_result)
            std::snprintf(line + len, sizeof line - len, ") %d arguments -> %llX", n,
                          static_cast<unsigned long long>(result));
        else
            std::snprintf(line + len, sizeof line - len, ") %d arguments (alias hook)", n);
    }
    g_log(line);
}

template <size_t I>
void detour(NativeCallContext* c)
{
    const uintptr_t from = reinterpret_cast<uintptr_t>(__builtin_return_address(0));
    if (g_phase.load(std::memory_order_relaxed) == kOff || g_state[I].load(std::memory_order_relaxed) != 0 ||
        from < g_game_lo || from >= g_game_hi) {
        g_orig[I](c);
        return;
    }
    uint64_t a[6] = {};
    const int n = c && c->args && c->arg_count > 0 ? c->arg_count : 0;
    for (int i = 0; i < n && i < 6; ++i)
        a[i] = c->args[i];
    g_orig[I](c);
    note(I, kWideSites[I].name, a, n, true, c && c->result ? c->result[0] : 0);
}

template <size_t... I>
constexpr auto make_detours(std::index_sequence<I...>)
{
    return std::array<Handler, sizeof...(I)>{&detour<I>...};
}

} // namespace

int install_wide_trace(uintptr_t base, void (*log)(const std::string&), std::string& details)
{
    static const auto detours = make_detours(std::make_index_sequence<kSites>{});
    g_log = log;
    const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    g_game_lo = base;
    g_game_hi = base + nt->OptionalHeader.SizeOfImage;
    int hooked = 0;
    for (size_t i = 0; i < kSites; ++i) {
        const uintptr_t target = base + kWideSites[i].rva;
        if (!is_native_handler(target, kWideSites[i].hash))
            continue;
        void* trampoline = nullptr;
        if (MH_CreateHook(reinterpret_cast<void*>(target), reinterpret_cast<void*>(detours[i]), &trampoline) != MH_OK)
            continue;
        g_orig[i] = reinterpret_cast<Handler>(trampoline);
        if (MH_QueueEnableHook(reinterpret_cast<void*>(target)) == MH_OK)
            ++hooked;
    }
    details += "wide trace: " + std::to_string(hooked) + " of " + std::to_string(kSites) + " natives hooked\n";
    return hooked;
}

void wide_trace_configure(const std::wstring& dir) { g_dir = dir; }

bool wide_trace_running() { return g_phase.load(std::memory_order_relaxed) != kOff; }

void wide_trace_alias_call(size_t alias_index, const char* name, const NativeCallContext* c, uintptr_t caller)
{
    if (g_phase.load(std::memory_order_relaxed) == kOff || alias_index >= kAliases || caller < g_game_lo ||
        caller >= g_game_hi)
        return;
    uint64_t a[6] = {};
    const int n = c && c->args && c->arg_count > 0 ? c->arg_count : 0;
    for (int i = 0; i < n && i < 6; ++i)
        a[i] = c->args[i];
    note(kSites + alias_index, name, a, n, false, 0);
}

void wide_trace_tick(double dt)
{
    const int phase = g_phase.load();
    if (phase != kOff) {
        g_left -= dt;
        if (g_left > 0.0)
            return;
        if (phase == kBaseline) {
            int seen = 0;
            for (auto& s : g_state)
                seen += s.load() == 1;
            g_phase = kWatch;
            g_left = g_watch_seconds;
            if (g_log)
                g_log("wide trace: baseline over (" + std::to_string(seen) +
                      " natives used so far), now logging natives the game's code uses for the first time");
            return;
        }
        g_phase = kOff;
        if (g_log)
            g_log("wide trace: watch over, " + std::to_string(g_lines.load()) + " new natives logged");
        return;
    }
    g_since_check += dt;
    if (g_since_check < 1.0 || g_dir.empty() || !g_game_hi)
        return;
    g_since_check = 0.0;
    const std::wstring path = g_dir + L"wide_trace.request";
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
        return;
    double baseline = 15.0, watch = 120.0;
    if (FILE* f = _wfopen(path.c_str(), L"rb")) {
        double b = 0, w = 0;
        const int got = std::fscanf(f, "%lf %lf", &b, &w);
        if (got >= 1 && b > 0)
            baseline = b;
        if (got >= 2 && w > 0)
            watch = w;
        std::fclose(f);
    }
    DeleteFileW(path.c_str());
    for (auto& s : g_state)
        s.store(0);
    g_lines = 0;
    g_watch_seconds = watch;
    g_left = baseline;
    g_start_ms = GetTickCount64();
    g_phase = kBaseline;
    if (g_log) {
        char line[160];
        std::snprintf(line, sizeof line, "wide trace: run started, baseline %.0f s, then watching %.0f s", baseline,
                      watch);
        g_log(line);
    }
}

} // namespace extshops
