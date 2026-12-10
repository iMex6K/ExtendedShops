// AllStyles - VISE plugin entry point.
//
//   init       find the game image, hook four native handlers (native_hooks.cpp)
//   VISE tick  add a page to vise-menu once it is there
//   rules      style_rules.cpp decides which "no" of the game becomes a "yes"
#include "catalog_file.hpp"
#include "config.hpp"
#include "game_image.hpp"
#include "hair_keeper.hpp"
#include "list_probe.hpp"
#include "native_hooks.hpp"
#include "native_trace.hpp"
#include "style_dump.hpp"
#include "style_rules.hpp"
#include "face_tattoo_npcs.hpp"
#include "vise_menu_ext.hpp"
#include "virtual_hair.hpp"
#include "virtual_items.hpp"

#include <vise.hpp>
#include <windows.h>

#include <cstdio>
#include <string>
#include <vector>

namespace {

constexpr const char* kName = "AllStyles";
constexpr const char* kVersion = "0.9.3";
constexpr const char* kAuthor = "Nico";

HMODULE g_module = nullptr;
const vise_host_api_v1* g_host = nullptr;
vise_handle_t g_tick{};
std::wstring g_dir;
std::wstring g_ini;
allstyles::StyleRules g_rules;
bool g_hooked = false;

// ---- log file: plugins\AllStyles\AllStyles.log --------------------------------

CRITICAL_SECTION g_log_lock;
HANDLE g_log = INVALID_HANDLE_VALUE;

void log_line(const std::string& text)
{
    EnterCriticalSection(&g_log_lock);
    if (g_log != INVALID_HANDLE_VALUE) {
        SYSTEMTIME t;
        GetLocalTime(&t);
        char stamp[32];
        std::snprintf(stamp, sizeof stamp, "%02u:%02u:%02u ", t.wHour, t.wMinute, t.wSecond);
        const std::string line = stamp + text + "\r\n";
        DWORD written = 0;
        WriteFile(g_log, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
    }
    LeaveCriticalSection(&g_log_lock);
}

void host_log(vise_log_level_t level, const std::string& text)
{
    vise::Host(g_host).log(level, std::string("[AllStyles] ") + text);
    log_line(text);
}

std::wstring plugin_directory()
{
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(g_module, path, MAX_PATH);
    std::wstring dir(path);
    dir.resize(dir.find_last_of(L"\\/") + 1);
    // Run by the loader from plugins\AllStyles\live\ (see loader/loader.cpp): the data folder is its parent.
    const std::wstring live = L"\\AllStyles\\live\\";
    if (dir.size() >= live.size() && _wcsicmp(dir.c_str() + dir.size() - live.size(), live.c_str()) == 0)
        return dir.substr(0, dir.size() - 5);
    return dir + L"AllStyles\\";
}

// ---- vise-menu page -----------------------------------------------------------

bool g_menu_done = false;
const vise_menu_ext_v1* g_menu_ext = nullptr;
vise_menu_ext_handle_t g_menu_page = 0;
std::vector<vise_menu_ext_handle_t> g_menu_items;
vise_menu_ext_handle_t& next_handle()
{
    g_menu_items.push_back(0);
    return g_menu_items.back();
}

// The loader can unload this copy while the game runs: vise-menu must not keep callbacks into it.
void unregister_menu()
{
    if (!g_menu_ext)
        return;
    for (vise_menu_ext_handle_t item : g_menu_items)
        if (item)
            g_menu_ext->unregister_item(item);
    if (g_menu_page)
        g_menu_ext->unregister_submenu(g_menu_page);
    g_menu_items.clear();
    g_menu_page = 0;
    g_menu_ext = nullptr;
}
int g_menu_tries = 0;
double g_since_menu_try = 0.0;

void VISE_CALL on_toggle_enabled(void*, int32_t on)
{
    auto s = g_rules.settings();
    s.enabled = on != 0;
    g_rules.configure(s);
    allstyles::save_switches(g_ini, s);
    log_line(std::string("menu: mod ") + (s.enabled ? "on" : "off"));
}

void VISE_CALL on_toggle_unlocks(void*, int32_t on)
{
    auto s = g_rules.settings();
    s.unlock_locked_styles = on != 0;
    g_rules.configure(s);
    allstyles::save_switches(g_ini, s);
    log_line(std::string("menu: locked styles ") + (s.unlock_locked_styles ? "open" : "as in the game"));
}

void VISE_CALL on_toggle_cross(void*, int32_t on)
{
    auto s = g_rules.settings();
    s.cross_character = on != 0;
    g_rules.configure(s);
    allstyles::save_switches(g_ini, s);
    log_line(std::string("menu: other character's styles ") + (s.cross_character ? "on" : "off"));
}

void VISE_CALL on_toggle_npc_hair(void*, int32_t on)
{
    auto s = g_rules.settings();
    s.npc_hair = on != 0;
    g_rules.configure(s);
    allstyles::save_switches(g_ini, s);
    log_line(std::string("menu: NPC hair ") + (s.npc_hair ? "on" : "off"));
}

void VISE_CALL on_toggle_trace(void*, int32_t on)
{
    allstyles::set_trace_enabled(on != 0);
    log_line(std::string("menu: trace ") + (on ? "on" : "off"));
}

void VISE_CALL on_toggle_book_npc_hair(void*, int32_t on)
{
    auto s = g_rules.settings();
    s.book_npc_hair = on != 0;
    g_rules.configure(s);
    allstyles::save_switches(g_ini, s);
    log_line(std::string("menu: book NPC hairstyles ") + (s.book_npc_hair ? "on" : "off"));
}

void VISE_CALL on_forget_hair(void*) { allstyles::hair_keeper_forget(); }

bool g_dump_requested = false;
uint32_t g_saved_template = 0;
size_t g_saved_style_templates = 0;

// Which real item each NPC style (other than hair) borrows its item records from. Kept between sessions so that
// bought NPC styles have their records right after loading a save, before the shop was opened again.
void save_style_templates()
{
    std::string text = "; AllStyles: NPC style kit -> real item it borrows its item records from (written by AllStyles)\n";
    char line[32];
    for (const auto& p : allstyles::known_style_templates()) {
        std::snprintf(line, sizeof line, "%08X %08X\n", p.key, p.tmpl);
        text += line;
    }
    HANDLE f = CreateFileW((g_dir + L"AllStyles_templates.txt").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return;
    DWORD written = 0;
    WriteFile(f, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(f);
}

void load_style_templates()
{
    FILE* f = _wfopen((g_dir + L"AllStyles_templates.txt").c_str(), L"r");
    if (!f)
        return;
    char line[128];
    while (std::fgets(line, sizeof line, f)) {
        unsigned kit = 0, tmpl = 0;
        if (line[0] != ';' && std::sscanf(line, "%x %x", &kit, &tmpl) == 2 && kit && tmpl)
            allstyles::set_style_template_by_kit(kit, tmpl);
    }
    std::fclose(f);
    g_saved_style_templates = allstyles::known_style_templates().size();
}
uintptr_t g_image_base = 0;
double g_since_db_check = 0.0;
void VISE_CALL on_dump(void*) { g_dump_requested = true; }

void try_register_menu(double dt)
{
    // vise-menu may load after us: try every 2 s for about a minute.
    g_since_menu_try += dt;
    if (g_menu_tries > 0 && g_since_menu_try < 2.0)
        return;
    g_since_menu_try = 0.0;
    if (++g_menu_tries > 30) {
        g_menu_done = true;
        return;
    }
    HMODULE menu = GetModuleHandleW(L"vise-menu.asi");
    if (!menu)
        return;
    auto get_ext = reinterpret_cast<vise_menu_get_ext_v1_fn>(
        reinterpret_cast<void*>(GetProcAddress(menu, "vise_menu_get_ext_v1")));
    const vise_menu_ext_v1* ext = get_ext ? get_ext() : nullptr;
    if (!ext || ext->size < sizeof(vise_menu_ext_v1) || ext->abi_major != 1)
        return;

    const char* page = "allstyles";
    const auto& s = g_rules.settings();
    g_menu_ext = ext;
    if (ext->register_submenu(page, "AllStyles", "Every hairstyle and tattoo in every shop", &g_menu_page) != VISE_OK)
        return;
    ext->register_toggle(page, "All styles in shops", "Barbers, salons and tattoo shops offer every style",
                         s.enabled ? 1 : 0, &on_toggle_enabled, nullptr, &next_handle());
    ext->register_toggle(page, "Also locked styles", "Magazine, chapter and edition styles are buyable too",
                         s.unlock_locked_styles ? 1 : 0, &on_toggle_unlocks, nullptr, &next_handle());
    ext->register_toggle(page, "Other character's styles", "Experiment: Jason's styles for Lucia and back",
                         s.cross_character ? 1 : 0, &on_toggle_cross, nullptr, &next_handle());
    ext->register_toggle(page, "NPC styles", "NPC hair, tattoos, beards, make-up ... as extra shop items",
                         s.npc_hair ? 1 : 0, &on_toggle_npc_hair, nullptr, &next_handle());
    ext->register_toggle(page, "Keep bought NPC styles", "Bought NPC hair, tattoos, beards ... go into the inventory",
                         s.book_npc_hair ? 1 : 0, &on_toggle_book_npc_hair, nullptr, &next_handle());
    ext->register_action(page, "Forget kept NPC hairstyles", "Back to the hairstyle the game has in the inventory",
                         &on_forget_hair, nullptr, &next_handle());
    ext->register_toggle(page, "Trace shop natives", "Research: log item and kit calls to AllStyles_trace.txt", 0,
                         &on_toggle_trace, nullptr, &next_handle());
    ext->register_action(page, "Dump style data", "Research: write AllStyles_dump.txt", &on_dump, nullptr, &next_handle());
    g_menu_done = true;
    log_line("added a page to vise-menu");
}

// ---- learned catalog: plugins\AllStyles\catalog.txt ---------------------------

double g_since_catalog_save = 0.0;

void save_catalog_if_changed(double dt)
{
    g_since_catalog_save += dt;
    if (g_since_catalog_save < 10.0)
        return;
    g_since_catalog_save = 0.0;
    allstyles::Catalog c;
    if (!g_rules.take_catalog_if_changed(c.lists, c.items))
        return;
    if (allstyles::save_catalog_file(g_dir + L"catalog.txt", c))
        log_line("catalog saved: " + std::to_string(c.lists.size()) + " lists, " + std::to_string(c.items.size()) +
                 " items");
}

void VISE_CALL on_tick(void*, double dt)
{
    if (!g_menu_done)
        try_register_menu(dt);
    allstyles::probe_flush(g_dir + L"AllStyles_lists.txt", dt);
    save_catalog_if_changed(dt);
    allstyles::hair_keeper_tick(vise::Host(g_host), dt);
    allstyles::face_npcs_tick(vise::Host(g_host), g_image_base, dt,
                              g_rules.settings().enabled && g_rules.settings().face_tattoo_npcs, &log_line);
    {
        allstyles::KeptHair kept[allstyles::kKeptSlots];
        if (allstyles::hair_keeper_take_changed(kept))
            allstyles::save_kept_hair(g_ini, kept);
        const size_t styles = allstyles::known_style_templates().size();
        if (styles != g_saved_style_templates) {
            g_saved_style_templates = styles;
            save_style_templates();
        }
        const uint32_t tmpl = allstyles::virtual_template(allstyles::kVirtualHairKits[0]);
        if (tmpl && tmpl != g_saved_template) {
            g_saved_template = tmpl;
            allstyles::save_hair_template(g_ini, tmpl);
        }
    }
    g_since_db_check += dt;
    if (g_since_db_check >= 1.0) {
        g_since_db_check = 0.0;
        allstyles::extend_item_database(g_image_base);
    }
    allstyles::trace_flush(g_dir + L"AllStyles_trace.txt", dt);
    if (g_dump_requested) {
        g_dump_requested = false;
        log_line("dumping style data ...");
        allstyles::dump_style_data(vise::Host(g_host), g_dir + L"AllStyles_dump.txt");
        log_line("style data dumped");
    }
}

} // namespace

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        g_module = instance;
        DisableThreadLibraryCalls(instance);
        // Never unloaded, also when the loader swaps in a new version: game threads can still return into our
        // hook code for a moment after the hooks are disabled.
        HMODULE pinned = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                           reinterpret_cast<LPCWSTR>(&DllMain), &pinned);
        InitializeCriticalSection(&g_log_lock);
    }
    return TRUE;
}

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    vise::fill_info(info, kName, kVersion, kAuthor);
    vise::Host h(host);
    if (h.check() != VISE_OK)
        return VISE_ERR_ABI_MISMATCH;
    g_host = host;

    g_dir = plugin_directory();
    static std::wstring kit_dump;
    kit_dump = g_dir + L"AllStyles_kits.txt";
    allstyles::set_kit_dump_path(kit_dump.c_str());
    CreateDirectoryW(g_dir.c_str(), nullptr);
    g_ini = g_dir + L"AllStyles.ini";
    // A new log per game session; a version swapped in by the loader while the game runs appends to it.
    const bool reloaded = GetEnvironmentVariableW(L"ALLSTYLES_RELOADED", nullptr, 0) > 0;
    if (!reloaded) // keep the last session's log
        MoveFileExW((g_dir + L"AllStyles.log").c_str(), (g_dir + L"AllStyles.previous.log").c_str(),
                    MOVEFILE_REPLACE_EXISTING);
    g_log = CreateFileW((g_dir + L"AllStyles.log").c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                        reloaded ? OPEN_ALWAYS : CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (reloaded && g_log != INVALID_HANDLE_VALUE)
        SetFilePointer(g_log, 0, nullptr, FILE_END);
    log_line(std::string("AllStyles ") + kVersion);

    g_rules.configure(allstyles::load_settings(g_ini));
    g_rules.set_logger(&log_line);
    {
        allstyles::KeptHair kept[allstyles::kKeptSlots];
        allstyles::load_kept_hair(g_ini, kept);
        g_saved_template = allstyles::load_hair_template(g_ini);
        if (g_saved_template)
            allstyles::set_hair_template(g_saved_template);
        load_style_templates();
        allstyles::hair_keeper_configure(g_rules.settings().enabled && g_rules.settings().keep_npc_hair &&
                                             !g_rules.settings().book_npc_hair, kept,
                                         &log_line);
        char line[160];
        std::snprintf(line, sizeof line, "kept NPC hairstyles: Jason %08X (model %08X), Lucia %08X (model %08X)",
                      kept[0].kit, kept[0].model, kept[1].kit, kept[1].model);
        log_line(line);
    }
    {
        const allstyles::Catalog c = allstyles::load_catalog_file(g_dir + L"catalog.txt");
        g_rules.load_catalog(c.lists, c.items);
        log_line("catalog: " + std::to_string(c.lists.size()) + " lists, " + std::to_string(c.items.size()) +
                 " items");
    }

    const uintptr_t base = allstyles::find_game_image();
    g_image_base = base;
    if (!base) {
        host_log(VISE_LOG_ERROR, "game image 1.0.2.1 not found - plugin disabled");
        return VISE_ERR_UNAVAILABLE;
    }
    const allstyles::HookReport r = allstyles::install_hooks(base, g_rules, &log_line);
    log_line(r.details);
    g_hooked = r.installed > 0;
    if (g_hooked)
        allstyles::start_early_extension(base);
    if (g_hooked) {
        std::string t;
        allstyles::set_trace_log(&log_line);
        allstyles::install_trace_hooks(base, t);
        log_line(t);
    }
    if (r.installed != r.wanted) {
        host_log(VISE_LOG_WARN, std::to_string(r.installed) + " of " + std::to_string(r.wanted) +
                                    " hooks installed, see AllStyles.log");
    }

    const vise_status_t st = h.register_tick(&on_tick, nullptr, &g_tick);
    if (st != VISE_OK)
        host_log(VISE_LOG_WARN, std::string("register_tick failed (no menu page): ") + vise_status_name(st));
    host_log(VISE_LOG_INFO, std::string(kVersion) + " loaded");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    vise::Host h(host);
    if (vise_handle_valid(g_tick))
        h.unregister_tick(g_tick);
    unregister_menu();
    if (g_hooked) {
        allstyles::stop_early_extension();
        allstyles::remove_hooks();
    }
    g_hooked = false;
    if (g_log != INVALID_HANDLE_VALUE)
        CloseHandle(g_log);
    g_log = INVALID_HANDLE_VALUE;
}
