// ExtendedShops loader - lets ExtendedShops be updated while the game runs.
//
// VISE loads plugins once and keeps the .asi file locked. This small plugin is the ExtendedShops.asi that VISE
// loads; the real plugin lives in plugins\ExtendedShops\ExtendedShops_core.dll. The loader runs a copy of that file
// (plugins\ExtendedShops\live\), so the original stays writable. When ExtendedShops_core.dll changes, the loader shuts
// the running copy down (it removes its hooks and menu entries), unloads it and starts the new one.
//
// The core sees a host table whose tick registration goes through the loader, so no tick of an unloaded copy
// is ever called.
#include <vise.h>
#include <windows.h>

#include <string>
#include <vector>

namespace {

struct TickEntry {
    vise_tick_fn fn;
    void* user;
    uint32_t id;
};

const vise_host_api_v1* g_real = nullptr;
vise_host_api_v1 g_proxy{};
std::vector<TickEntry> g_ticks;
uint32_t g_next_id = 1;
HMODULE g_core = nullptr;
vise_plugin_shutdown_fn g_core_shutdown = nullptr;
std::wstring g_dir;
std::wstring g_live_path;
FILETIME g_core_time{};
uint64_t g_core_size = 0;
double g_since_check = 0.0;
vise_handle_t g_tick{};
bool g_reloading = false;

void log(vise_log_level_t level, const std::string& text)
{
    if (g_real && g_real->log)
        g_real->log(g_real->ctx, level, vise_str_view_t{text.data(), text.size()});
}

vise_status_t VISE_CALL proxy_register_tick(void*, vise_tick_fn fn, void* user, vise_handle_t* out)
{
    if (!fn)
        return VISE_ERR_INVALID_ARG;
    const uint32_t id = g_next_id++;
    g_ticks.push_back({fn, user, id});
    if (out)
        *out = vise_handle_t{id, 1};
    return VISE_OK;
}

vise_status_t VISE_CALL proxy_unregister_tick(void*, vise_handle_t h)
{
    for (auto& t : g_ticks)
        if (t.id == h.id)
            t.fn = nullptr; // removed after the current pass
    return VISE_OK;
}

std::wstring core_path() { return g_dir + L"ExtendedShops_core.dll"; }

bool core_stamp(FILETIME& time, uint64_t& size)
{
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(core_path().c_str(), GetFileExInfoStandard, &a))
        return false;
    time = a.ftLastWriteTime;
    size = (uint64_t(a.nFileSizeHigh) << 32) | a.nFileSizeLow;
    return true;
}

void unload_core()
{
    if (!g_core)
        return;
    if (g_core_shutdown)
        g_core_shutdown(&g_proxy);
    g_ticks.clear();
    Sleep(250); // let game threads leave hook code of the old copy
    FreeLibrary(g_core);
    g_core = nullptr;
    g_core_shutdown = nullptr;
    DeleteFileW(g_live_path.c_str());
}

void clean_live_dir()
{
    WIN32_FIND_DATAW f{};
    const std::wstring live = g_dir + L"live\\";
    HANDLE h = FindFirstFileW((live + L"*.dll").c_str(), &f);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do
        DeleteFileW((live + f.cFileName).c_str());
    while (FindNextFileW(h, &f));
    FindClose(h);
}

bool load_core()
{
    if (!core_stamp(g_core_time, g_core_size)) {
        log(VISE_LOG_ERROR, "ExtendedShops_core.dll not found in plugins\\ExtendedShops");
        return false;
    }
    CreateDirectoryW((g_dir + L"live").c_str(), nullptr);
    g_live_path = g_dir + L"live\\ExtendedShops_core_" + std::to_wstring(GetTickCount64()) + L".dll";
    if (!CopyFileW(core_path().c_str(), g_live_path.c_str(), FALSE)) {
        log(VISE_LOG_ERROR, "could not copy ExtendedShops_core.dll");
        return false;
    }
    g_core = LoadLibraryW(g_live_path.c_str());
    if (!g_core) {
        log(VISE_LOG_ERROR, "could not load ExtendedShops_core.dll");
        return false;
    }
    auto init = reinterpret_cast<vise_plugin_entry_fn>(reinterpret_cast<void*>(GetProcAddress(g_core, "vise_plugin_init")));
    g_core_shutdown =
        reinterpret_cast<vise_plugin_shutdown_fn>(reinterpret_cast<void*>(GetProcAddress(g_core, "vise_plugin_shutdown")));
    vise_plugin_info_v1 info{};
    info.size = sizeof info;
    if (!init || init(&g_proxy, &info) != VISE_OK) {
        log(VISE_LOG_ERROR, "ExtendedShops_core.dll did not start");
        g_core_shutdown = nullptr;
        g_ticks.clear();
        FreeLibrary(g_core);
        g_core = nullptr;
        return false;
    }
    return true;
}

void VISE_CALL on_tick(void*, double dt)
{
    for (size_t i = 0; i < g_ticks.size(); ++i)
        if (g_ticks[i].fn)
            g_ticks[i].fn(g_ticks[i].user, dt);
    for (size_t i = g_ticks.size(); i-- > 0;)
        if (!g_ticks[i].fn)
            g_ticks.erase(g_ticks.begin() + static_cast<std::ptrdiff_t>(i));

    g_since_check += dt;
    if (g_since_check < 1.0)
        return;
    g_since_check = 0.0;
    FILETIME t{};
    uint64_t size = 0;
    if (!core_stamp(t, size) || (CompareFileTime(&t, &g_core_time) == 0 && size == g_core_size))
        return;
    // Changed: wait one more check so a copy in progress has finished.
    if (!g_reloading) {
        g_reloading = true;
        return;
    }
    g_reloading = false;
    log(VISE_LOG_INFO, "ExtendedShops_core.dll changed, reloading");
    unload_core();
    SetEnvironmentVariableW(L"EXTENDEDSHOPS_RELOADED", L"1"); // the core then appends to its log instead of starting a new one
    if (!load_core())
        core_stamp(g_core_time, g_core_size); // do not retry the same broken file every second
}

std::wstring module_dir()
{
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       reinterpret_cast<LPCWSTR>(&module_dir), &self);
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(self, path, MAX_PATH);
    std::wstring dir(path);
    dir.resize(dir.find_last_of(L"\\/") + 1);
    return dir;
}

} // namespace

extern "C" __declspec(dllexport) vise_status_t VISE_CALL vise_plugin_init(const vise_host_api_v1* host,
                                                                           vise_plugin_info_v1* info)
{
    static const char kName[] = "ExtendedShops";
    static const char kVersion[] = "loader 3";
    static const char kAuthor[] = "iMex6K";
    if (info) {
        info->size = sizeof *info;
        info->abi_major = VISE_ABI_MAJOR;
        info->abi_minor = VISE_ABI_MINOR;
        info->name = {kName, sizeof kName - 1};
        info->version = {kVersion, sizeof kVersion - 1};
        info->author = {kAuthor, sizeof kAuthor - 1};
    }
    if (!host || host->abi_major != VISE_ABI_MAJOR || host->size < sizeof(vise_host_api_v1))
        return VISE_ERR_ABI_MISMATCH;
    g_real = host;
    g_proxy = *host;
    g_proxy.register_tick = &proxy_register_tick;
    g_proxy.unregister_tick = &proxy_unregister_tick;
    g_dir = module_dir() + L"ExtendedShops\\";
    CreateDirectoryW(g_dir.c_str(), nullptr);
    clean_live_dir();
    if (!load_core())
        return VISE_ERR_UNAVAILABLE;
    const vise_status_t st = host->register_tick(host->ctx, &on_tick, nullptr, &g_tick);
    if (st != VISE_OK) {
        unload_core();
        return st;
    }
    return VISE_OK;
}

extern "C" __declspec(dllexport) void VISE_CALL vise_plugin_shutdown(const vise_host_api_v1*)
{
    if (g_real && vise_handle_valid(g_tick))
        g_real->unregister_tick(g_real->ctx, g_tick);
    unload_core();
}
