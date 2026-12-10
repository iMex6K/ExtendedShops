// ExtendedShops - the NPCs that bring the gang face tattoos.
//
// NPC face tattoos (the gang members' "Tattoos/Face" kits) are only in the game's kit store while an NPC that wears
// them exists. Without them the studio list cannot show them and a bought one cannot be dressed. So ExtendedShops
// keeps the nine NPCs that together wear all of them spawned for the whole session, hidden below the player
// (invisible, frozen, no collision, invincible), and spawns them again when the game removes them (a loaded save).
#pragma once

#include <vise.hpp>

#include <cstdint>
#include <string>

namespace extshops {

// From the plugin tick (game script thread). `enabled` = ini face_tattoo_npcs.
void face_npcs_tick(const vise::Host& host, uintptr_t image_base, double dt, bool enabled,
                    void (*log)(const std::string&));

// Developer experiment: can the face tattoo kits be loaded without the NPCs? Removes the NPCs, waits for their kits
// to leave the kit store, then asks the game to preload the NPCs' character kits and after that the face tattoo
// kits themselves, and logs how many face tattoos the kit store holds after each step.
void face_kits_experiment_start();
bool face_kits_experiment_running(); // the NPCs stay away meanwhile
void face_kits_experiment_tick(uintptr_t image_base, double dt, void (*log)(const std::string&));

} // namespace extshops
