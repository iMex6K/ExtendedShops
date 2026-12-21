// ExtendedShops - developer (developer=1 only): one line in logs\dev.log whenever what a test script waits for
// changes: loading screen, played model, shop menu open, the tile with the focus and what it is. A script that drives
// the game reads that line instead of waiting a fixed time or comparing pictures, and never confirms on a remove tile.
//
//   dev: test state: loading=0 model=3F959856 shop=1 tile=451662A6 kind=npc count=0 worn=0
//
// kind: npc (a style of the mod), garment (an NPC garment), remove (a remove tile of the mod), game, none.
#pragma once

#include <vise.hpp>

namespace extshops {

void test_state_tick(const vise::Host& host); // script thread, every tick

} // namespace extshops
