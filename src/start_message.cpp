#include "start_message.hpp"

#include "game_image.hpp"
#include "hud_card.hpp"
#include "mod_picture.hpp"

#include <windows.h>

namespace extshops {

namespace {

constexpr uint64_t kPlayerPedId = 0x6471F11FF69D8A77ull;   // PLAYER::PLAYER_PED_ID() -> Ped
constexpr uint64_t kLoadingScreen = 0x6F9A64F38E2B40A7ull; // DLC::GET_IS_LOADING_SCREEN_ACTIVE() -> bool
constexpr char kShowHint[] = "VISE::_SHOW_HINT";           // (title, body, seconds, 0, 0, 0, 0) -> message id
constexpr char kShowObjective[] = "VISE::_SHOW_OBJECTIVE"; // (words, ms) -> id, 0 = the line is taken
constexpr double kQuietSeconds = 6.0;   // the player has been in the game this long without a loading screen
constexpr float kShownSeconds = 7.0f;
constexpr int kMostTries = 5;           // the game turns a hint down while another message is up
constexpr wchar_t kShownMark[] = L"EXTENDEDSHOPS_GREETED"; // outlives a hot reload of the mod, not the game

} // namespace

bool player_in_game(const vise::Host& host)
{
    vise::NativeCall loading;
    if (host.invoke_native(kLoadingScreen, loading) != VISE_OK || loading.return_bool())
        return false;
    vise::NativeCall ped;
    if (host.invoke_native(kPlayerPedId, ped) != VISE_OK)
        return false;
    const vise::NativeHandle h = ped.return_handle();
    return h.lo != 0 || h.hi != 0;
}

bool show_hint(const vise::Host& host, const std::string& title, const std::string& body, float seconds)
{
    uint64_t show = 0;
    if (host.resolve_native_name(kShowHint, &show) != VISE_OK || !show)
        return false;
    vise::NativeCall c;
    c.push_u64(reinterpret_cast<uint64_t>(title.c_str()));
    c.push_u64(reinterpret_cast<uint64_t>(body.c_str()));
    c.push_f32(seconds);
    for (int i = 0; i < 4; ++i)
        c.push_u32(0);
    return host.invoke_native(show, c) == VISE_OK && c.return_i32() != 0;
}

bool show_message(const vise::Host& host, const std::string& title, const std::string& body, float seconds,
                  void (*log)(const std::string&))
{
    static const uintptr_t image_base = find_game_image();
    if (mod_picture_key() && image_base) {
        const uint32_t id = show_card(image_base, title, body, mod_picture_key(), mod_picture_texture(), seconds, log);
        if (log)
            log(id ? "message shown as a card with the logo (message id " + std::to_string(id) + ")"
                   : "message: the game did not take the card");
        if (id)
            return true;
    }
    uint64_t objective = 0;
    if (host.resolve_native_name(kShowObjective, &objective) == VISE_OK && objective) {
        const std::string line = title + ": " + body;
        vise::NativeCall c;
        c.push_u64(reinterpret_cast<uint64_t>(line.c_str()));
        c.push_u32(static_cast<uint32_t>(seconds * 1000.0f));
        if (host.invoke_native(objective, c) == VISE_OK && c.return_i32() != 0)
            return true;
    }
    return show_hint(host, title, body, seconds);
}

void start_message_tick(const vise::Host& host, uintptr_t image_base, double dt, const std::string& title, const std::string& body,
                        void (*log)(const std::string&))
{
    static bool done = GetEnvironmentVariableW(kShownMark, nullptr, 0) != 0;
    static double quiet = 0.0, since_check = 0.0;
    static int tries = 0;
    if (done)
        return;
    since_check += dt;
    if (since_check < 0.5)
        return;
    quiet = player_in_game(host) ? quiet + since_check : 0.0;
    since_check = 0.0;
    if (quiet < kQuietSeconds)
        return;
    if (mod_picture_key() && image_base) {
        const uint32_t id = show_card(image_base, title, body, mod_picture_key(), mod_picture_texture(), kShownSeconds, log);
        if (id) {
            done = true;
            SetEnvironmentVariableW(kShownMark, L"1");
            if (log)
                log("start message shown as a card with the logo (message id " + std::to_string(id) + ")");
            return;
        }
    }
    uint64_t show = 0;
    if (host.resolve_native_name(kShowHint, &show) != VISE_OK || !show) {
        done = true;
        if (log)
            log("start message: this VISE has no VISE::_SHOW_HINT, nothing shown");
        return;
    }
    const bool shown = show_hint(host, title, body, kShownSeconds);
    if (!shown && ++tries < kMostTries) {
        quiet = kQuietSeconds - 3.0; // once more in three seconds
        return;
    }
    done = true;
    if (shown)
        SetEnvironmentVariableW(kShownMark, L"1");
    if (log)
        log(shown ? "start message shown in the hint box" : "start message: the game did not take the hint");
}

} // namespace extshops
