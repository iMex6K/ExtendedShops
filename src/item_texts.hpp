// ExtendedShops - names of the NPC styles.
//
// An NPC style has no name in the game. ExtendedShops gives each one a text label of its own ("NPC Hairstyle 17")
// and one shared label with the mod's name, and answers the game's text lookup for those labels. The item tables
// (item_tables.cpp) put the labels into each NPC style's UI data.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// A text entry as the game lays it out (found and documented by the VISE project, MIT).
struct TextEntry {
    const void* vtable;
    const char* words;
};

// Builds the texts. `mod_name` is shown where the game names the pack an item comes from, `badge` in place of
// its "EXCLUSIVE".
void item_texts_configure(const std::string& mod_name, const std::string& badge);
void item_texts_set_vtable(const void* plain_text_vtable); // from the hook installer, once the game code is checked

uint32_t name_label_of(uint32_t npc_style); // the label that holds an NPC style's name
uint32_t mod_name_label();
uint32_t badge_label(); // the word shown in place of the game's "EXCLUSIVE" on an NPC style
uint32_t pack_title_label(); // the mod's name in capitals, in place of "VINTAGE VICE CITY PACK"
uint32_t pack_part_label();  // "Part of <mod name>"
uint32_t pack_free_label();  // "Free with <mod name>"

// The entry for one of our labels, nullptr for any other label (or before the vtable is known).
TextEntry* own_text_entry(uint32_t label);
bool is_own_text_label(uint32_t label);

} // namespace extshops
