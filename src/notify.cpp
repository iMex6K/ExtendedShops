#include "notify.hpp"

#include "overlay_toast.hpp"
#include "start_message.hpp"

#include <windows.h>
#include <psapi.h>

#include <deque>
#include <map>
#include <mutex>

namespace extshops {

namespace {

constexpr uint64_t kRepeatMs = 60000;       // the same message at most this often
constexpr uint64_t kActionMaxWaitMs = 90000; // an action message older than this is dropped (no stale news)
constexpr float kShownSeconds = 5.0f;
constexpr size_t kMostWaiting = 6;

struct Pending {
    Notice kind;
    std::string key, text;
    uint64_t at;
    int tries = 0;
};

std::mutex g_mutex;
std::deque<Pending> g_queue;
std::map<std::string, uint64_t> g_last_shown;
int g_level = 2;
int g_memory_mb = 13500;
std::string g_title = "ExtendedShops";
void (*g_log)(const std::string&) = nullptr;

void log(const std::string& s)
{
    if (g_log)
        g_log(s);
}

void watch_memory(double dt)
{
    static double since = 0.0;
    static bool warned = false;
    static uint64_t warned_at = 0;
    since += dt;
    if (g_memory_mb <= 0 || since < 10.0)
        return;
    since = 0.0;
    PROCESS_MEMORY_COUNTERS_EX mem{};
    mem.cb = sizeof mem;
    if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&mem), sizeof mem))
        return;
    const double mb = static_cast<double>(mem.PrivateUsage) / 1048576.0;
    if (warned && mb < g_memory_mb - 1000.0)
        warned = false; // well below again: the next climb is worth a word
    if (!warned && mb >= g_memory_mb && GetTickCount64() - warned_at > 300000) {
        warned = true;
        warned_at = GetTickCount64();
        char line[160];
        std::snprintf(line, sizeof line, "game memory %.0f MB is above memory_warning_mb=%d", mb, g_memory_mb);
        log(line);
        std::snprintf(line, sizeof line, "Game memory is high (%.1f GB). The game may crash soon: save now.", mb / 1024.0);
        notify(Notice::Problem, "memory", line);
    }
}

} // namespace

void notify_configure(int level, const std::string& title, int memory_warning_mb, void (*log_fn)(const std::string&))
{
    std::lock_guard<std::mutex> g(g_mutex);
    g_level = level;
    if (!title.empty())
        g_title = title;
    g_memory_mb = memory_warning_mb;
    g_log = log_fn;
}

void notify(Notice kind, const char* key, const std::string& text)
{
    std::lock_guard<std::mutex> g(g_mutex);
    if (static_cast<int>(kind) > g_level || text.empty())
        return;
    const uint64_t now = GetTickCount64();
    const auto last = g_last_shown.find(key);
    if (last != g_last_shown.end() && now - last->second < kRepeatMs)
        return;
    for (Pending& p : g_queue)
        if (p.key == key) {
            p.text = text; // newer wording of the same message replaces the waiting one
            return;
        }
    if (g_queue.size() >= kMostWaiting)
        g_queue.pop_front();
    g_queue.push_back({kind, key, text, now, 0});
}

void notify_tick(const vise::Host& host, double dt, bool in_shop)
{
    watch_memory(dt);
    static double next_in = 0.0, since_check = 0.0;
    next_in -= dt;
    since_check += dt;
    if (next_in > 0.0 || since_check < 0.5)
        return;
    since_check = 0.0;
    Pending p;
    {
        std::lock_guard<std::mutex> g(g_mutex);
        const uint64_t now = GetTickCount64();
        while (!g_queue.empty() && g_queue.front().kind == Notice::Action && now - g_queue.front().at > kActionMaxWaitMs)
            g_queue.pop_front();
        auto it = g_queue.begin();
        if (in_shop && !overlay_ready()) // with only the hint box (takes the accept key) actions wait for the menu to close
            while (it != g_queue.end() && it->kind == Notice::Action)
                ++it;
        if (it == g_queue.end())
            return;
        p = *it;
    }
    if (!player_in_game(host))
        return;
    const bool shown = in_shop ? show_shop_hint(host, g_title, p.text, kShownSeconds)
                               : show_message(host, g_title, p.text, kShownSeconds, nullptr);
    std::lock_guard<std::mutex> g(g_mutex);
    for (auto it = g_queue.begin(); it != g_queue.end(); ++it)
        if (it->key == p.key) {
            if (shown || ++it->tries >= 10)
                g_queue.erase(it);
            break;
        }
    if (shown) {
        g_last_shown[p.key] = GetTickCount64();
        next_in = kShownSeconds + 1.0;
        log("notice shown: " + p.text);
    } else {
        next_in = 2.0; // another message is up: try again a little later
    }
}

} // namespace extshops
