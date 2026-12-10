// ExtendedShops - makes NPC styles work as shop items in the game's item and inventory natives.
//
// An NPC style is a "virtual" item: its key is the kit hash of a style no shop sells (virtual_items.hpp). Every
// ITEMDATABASE, INVENTORY and UNLOCK native (alias_sites.hpp) that gets such a key as its first argument is
// answered for the style's template item instead, and item info handed back names the virtual key again. Kit
// properties (a tattoo's pose and camera) of NPC tattoos come from the template too.
//
// The same hooks watch a shop's preview (_INSERT_OUTFIT_COLLECTION_ITEM), purchase check
// (_INVENTORY_VALIDATE_ITEM_LIST) and purchase (_INVENTORY_APPLY_ITEM_COLLECTION) for kept_styles.cpp.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

// Queues a hook on every native of alias_sites.hpp (MinHook must be initialised; the caller applies the queue).
// Returns how many were queued.
int install_alias_hooks(uintptr_t image_base, std::string& details);

// The purchase check refused (`error` != 0): return true to let the purchase go ahead anyway.
void set_purchase_check_fix(bool (*fix)(uint32_t error));
// The item the shop script asked last for the "Ultimate Edition" tag, and whether the mod put that item there (an
// NPC style or a style of the other character).
uint32_t last_edition_item();
bool last_edition_item_was_mod_item();
// Developer mode: logs the tag questions the shop asks about items (first 80).
void set_alias_developer_log(void (*log)(const std::string&));

} // namespace extshops
