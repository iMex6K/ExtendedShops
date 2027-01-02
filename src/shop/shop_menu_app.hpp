// ExtendedShops - whether a shop's menu is on the screen, as the game knows it.
//
// Every shop and wardrobe opens the same menu, the UI app SHOP_MENU. The mod's other signs (the last preview, the focused
// tile, the shop's own ped) only tell it once a tile was looked at, and only in the shops the mod serves.
#pragma once

#include <vise.hpp>

namespace extshops {

void shop_menu_app_tick(const vise::Host& host); // script thread, every tick
bool is_shop_menu_app_open();                    // any thread; false too where the game's function is not known

} // namespace extshops
