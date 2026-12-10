// ExtendedShops - gives every NPC style its own entries in the game's item tables.
//
// The inventory can only book an item the item database knows. NPC styles have no entries, so the mod copies the
// entries of a real style of the same kind (the template) for each of them, with the template's key changed to the
// NPC style's key. Then the game books, saves and dresses a bought NPC style like any real one (kit hash == item key).
//
// The tables are extended once per game session, as early as possible: a saved game's inventory is checked against
// them while it loads, and inserting entries later, while game code holds on to entries, froze the game once.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace extshops {

// Starts a thread that extends the tables as soon as the game has built them (templates by kind of style).
void start_item_tables(uintptr_t image_base, void (*log)(const std::string&));
void stop_item_tables();
// From the VISE tick: works out the final templates (by kit category, once kit data has streamed in) and extends
// tables the start thread could not do yet. Cheap once done.
void item_tables_tick(uintptr_t image_base);
// Developer aid: write every kit of the game's kit store here once the templates are worked out.
void set_kit_dump_path(const std::wstring& path);

void developer_dump_ui_entry(uintptr_t image_base, uint32_t key); // developer: an item's UI data as hex

// The text labels of an item's UI data (name, line, material ...), appended to `out`.
void ui_labels_of(uintptr_t image_base, uint32_t key, std::vector<uint32_t>& out);
// True for a label some item's UI data names (the set is read from the game's table once).
bool is_item_ui_label(uintptr_t image_base, uint32_t label);

// True when this NPC style has UI data (name, image) of its own in the game's table.
bool npc_style_has_own_ui_data(uint32_t key);

} // namespace extshops
