// Research (developer mode only): how the pictures of the item tiles travel from an item's UI data to the menu.
#pragma once

#include <cstddef>
#include <cstdint>

namespace extshops {

// One item's UI data block on its way to the script: logs its pictures and remembers their values.
void research_ui_block(const void* block, void (*log)(const char*));

// A value of `size` bytes about to be bound into a widget: logged when it holds one of the remembered values.
void research_bound_picture(const void* value, size_t size, const void* source, void (*log)(const char*));

// Every kind of value the open shop menu binds, by path (up to 32 bytes).
void research_all_binds(const void* value, size_t size, const void* source, void (*log)(const char*));

// Experiment: a shop tile without a picture of its own is given its item's key (script: the tile model's f_94, with
// f_98 = 0 and f_B8 = 1). When such a key of an NPC style is about to be bound, it is logged and replaced by the key
// of a real hairstyle, to see whether the tile then shows that hairstyle's picture.
void research_tile_key(void* value, const void* source, void (*log)(const char*));

} // namespace extshops
