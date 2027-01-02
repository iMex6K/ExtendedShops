#include "shop/open_shop_menu.hpp"

#include "game/log.hpp"

#include <atomic>
#include <cstdio>

namespace extshops {
namespace {

std::atomic<uint32_t> g_type{0};

} // namespace

void open_shop_menu_tick(EntityHandle player, EntityHandle other_lead)
{
    constexpr uint32_t kShopTypeKey = 0x2C47B34Cu;
    uint32_t type = ped_blackboard_hash(player, kShopTypeKey);
    if (!type)
        type = ped_blackboard_hash(other_lead, kShopTypeKey);
    if (g_type.exchange(type, std::memory_order_relaxed) == type)
        return;
    char line[64];
    std::snprintf(line, sizeof line, "dev: shop menu: %s (type %08X)", type ? "open" : "closed", type);
    log_debug(LogArea::Shop, line);
}

uint32_t open_shop_menu_type() { return g_type.load(std::memory_order_relaxed); }

} // namespace extshops
