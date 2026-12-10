// ExtendedShops - the gang face tattoos.
//
// The NPC face tattoos ("Tattoos/Face" kits of gang members and a few others) are only in the game's kit store
// while an outfit that holds them is loaded. Without them the studio list cannot show them and a bought one is not
// dressed. Nine NPC models together hold all 30, so ExtendedShops asks the game to load one outfit of each of them
// and keeps those requests for the whole session. No NPC is created for it.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// From the plugin tick (game script thread). `enabled` = ini face_tattoos.
void face_kits_tick(uintptr_t image_base, double dt, bool enabled, void (*log)(const std::string&));

} // namespace extshops
