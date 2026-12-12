#include "safe_lock.hpp"

#include <windows.h>

#include <cstdio>
#include <thread>

namespace extshops {

namespace {

std::atomic<void (*)(const char*)> g_log{nullptr};

std::atomic<uint64_t> g_tick_began_ms{0}; // 0 = no tick running
std::atomic<const char*> g_tick_step{""};
std::atomic<bool> g_watch_on{false};
std::atomic<bool> g_watch_reported{false};

void watch_loop()
{
    while (g_watch_on.load(std::memory_order_relaxed)) {
        Sleep(500);
        const uint64_t began = g_tick_began_ms.load(std::memory_order_relaxed);
        if (!began || g_watch_reported.load(std::memory_order_relaxed))
            continue;
        const uint64_t ms = GetTickCount64() - began;
        if (ms < 3000)
            continue;
        g_watch_reported.store(true, std::memory_order_relaxed);
        if (auto* log = g_log.load(std::memory_order_relaxed)) {
            char line[200];
            std::snprintf(line, sizeof line,
                          "HANG WATCH: the mod's tick has been running for %.1f s (step: %s); the game waits for it",
                          ms / 1000.0, g_tick_step.load(std::memory_order_relaxed));
            log(line);
        }
    }
}

} // namespace

void set_safe_lock_log(void (*log)(const char* text)) { g_log.store(log, std::memory_order_relaxed); }

void note_safe_lock_reentry(const char* what)
{
    if (auto* log = g_log.load(std::memory_order_relaxed)) {
        char line[200];
        std::snprintf(line, sizeof line, "HANG GUARD: %s (tick step: %s); went on instead of waiting", what,
                      g_tick_step.load(std::memory_order_relaxed));
        log(line);
    }
}

void tick_watch_start(void (*log)(const char* text))
{
    set_safe_lock_log(log);
    if (!g_watch_on.exchange(true))
        std::thread(watch_loop).detach(); // the module is pinned (DllMain), so the thread may outlive a reload
}

void tick_watch_stop() { g_watch_on.store(false); }

void tick_began()
{
    g_tick_step.store("start", std::memory_order_relaxed);
    g_tick_began_ms.store(GetTickCount64(), std::memory_order_relaxed);
}

void tick_step(const char* step) { g_tick_step.store(step, std::memory_order_relaxed); }

void tick_ended()
{
    const uint64_t began = g_tick_began_ms.exchange(0, std::memory_order_relaxed);
    if (g_watch_reported.exchange(false, std::memory_order_relaxed)) {
        if (auto* log = g_log.load(std::memory_order_relaxed)) {
            char line[160];
            std::snprintf(line, sizeof line, "HANG WATCH: the mod's tick ended after %.1f s",
                          (GetTickCount64() - began) / 1000.0);
            log(line);
        }
    }
}

} // namespace extshops
