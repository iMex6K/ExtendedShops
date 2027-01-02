#include "shop/shop_menu_app.hpp"

#include "game/game_call_mark.hpp"
#include "game/log.hpp"

#include <atomic>
#include <cstdint>

namespace extshops {
namespace {

std::atomic<bool> g_open{false};

uint64_t handle_by_hash_native(const vise::Host& host)
{
    uint64_t native = 0;
    if (host.resolve_native_name("UIAPPS::_UIAPP_GET_HANDLE_BY_HASH", &native) != VISE_OK)
        log_debug(LogArea::Shop, "dev: shop menu: the game's function that tells whether it is open was not found");
    return native;
}

} // namespace

void shop_menu_app_tick(const vise::Host& host)
{
    constexpr uint32_t kShopMenuApp = 0x4CE02008u; // joaat("SHOP_MENU")
    static const uint64_t handle_by_hash = handle_by_hash_native(host);
    if (!handle_by_hash)
        return;
    vise::NativeCall call;
    call.push_u32(kShopMenuApp);
    const bool open = invoke_marked(host, "shop", handle_by_hash, call) == VISE_OK && call.return_u64() != 0;
    if (g_open.exchange(open, std::memory_order_relaxed) != open)
        log_debug(LogArea::Shop, open ? "dev: shop menu: open" : "dev: shop menu: closed");
}

bool is_shop_menu_app_open() { return g_open.load(std::memory_order_relaxed); }

} // namespace extshops
