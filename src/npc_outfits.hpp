// ExtendedShops - the NPC outfits that bring NPC styles.
//
// Many NPC styles (the gang face tattoos, hair colours, beards, make-up ...) are only in the game's kit store while
// an outfit of an NPC that wears them is loaded. Without its kit a style cannot be shown in a shop list and a bought
// one is not dressed. The game's character kit files say which ped model holds which kit (tools/gen_npc_styles.py),
// and a small set of models holds them all, so ExtendedShops asks the game to load one outfit of each of those
// models and keeps the requests for the whole session. No NPC is created for it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace extshops {

// Which models are asked for.
struct NpcOutfitWishes {
    bool all = false;          // every model of the table (ini npc_outfits)
    bool face_tattoos = false; // at least the models that hold face tattoos (ini face_tattoos)
    bool body_tattoos = false; // also the models that are in the table for body tattoos alone (ini npc_body_tattoos)
};

// From the plugin tick (game script thread).
void npc_outfits_tick(uintptr_t image_base, double dt, NpcOutfitWishes wishes, void (*log)(const std::string&));

// Whether the NPC outfits the mod asked for are loaded (the few that never come do not hold it up), and how many
// NPC styles the game's kit store holds.
bool npc_outfits_loaded(size_t* styles);

} // namespace extshops
