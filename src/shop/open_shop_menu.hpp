// ExtendedShops - which shop's menu is on the screen, as its script says.
//
// Every shop and wardrobe shares one menu script. At every list it opens it writes the shop's type into the player's
// blackboard, and takes it away as the menu closes. The mod's other signs (the last preview, the focused tile, the shop's
// own ped) only tell it once a tile was looked at, and only in the shops the mod serves.
#pragma once

#include "game/game_calls.hpp"

#include <cstdint>

namespace extshops {

// Script thread, every tick. `other_lead`: who stands by while a rack is open for them, its menu may write there.
void open_shop_menu_tick(EntityHandle player, EntityHandle other_lead);
uint32_t open_shop_menu_type(); // any thread; 0: none is open

} // namespace extshops
