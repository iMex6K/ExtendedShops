#pragma once
// NPC face tattoos (the gang members' "Tattoos/Face" kits) are only in the game's kit store while an NPC that wears
// them exists. While the player is in a tattoo studio, AllStyles spawns the few NPCs that together wear all of them,
// hidden (invisible, frozen, no collision) at the player, and removes them again a while after the studio is left.

#include <vise.hpp>

#include <cstdint>
#include <string>

namespace allstyles {

// From the plugin tick (game script thread). `enabled` = ini face_tattoo_npcs.
void face_npcs_tick(const vise::Host& host, uintptr_t image_base, double dt, bool enabled,
                    void (*log)(const std::string&));

} // namespace allstyles
