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

// A shop tile without a picture of its own is given a key by the script (the tile model's f_94, with f_98 = 0 and
// f_B8 = 1). Logs every NPC style key about to be bound and whether it lies in a model of that shape.
void research_tile_key(void* value, const void* source, void (*log)(const char*));

// Experiment: the tile model holds f_94 key (4 bytes), f_B0 picture key (8 bytes), f_B8 "no picture" (1 byte). When
// the picture key or the switch of an NPC style's tile is about to be bound, the tile gets a picture key the game
// knows, to see whether the tile then shows that picture.
void research_tile_picture(void* value, size_t size, void (*log)(const char*));

} // namespace extshops
