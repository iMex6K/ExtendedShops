#pragma once
// NPC style kits the game only loads together with certain NPCs (gang face tattoos). AllStyles asks the game to
// load those NPCs' models once per session, so their kits are in the kit store while the player shops.

#include <vise.hpp>

#include <cstdint>
#include <string>

namespace allstyles {

// Call from the plugin tick once the game world runs. Requests the models, then logs how many of the face
// tattoo kits the game has loaded.
void npc_kits_tick(const vise::Host& host, uintptr_t image_base, double dt, void (*log)(const std::string&));

// Research (menu action): request an outfit from each of those NPCs' character kits.
void npc_kits_request_outfits();

} // namespace allstyles
