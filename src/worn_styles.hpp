// ExtendedShops - debug list of the styles the player wears right now (0.32.41).
//
// For bug reports: every kit on the player's ped, sorted by kind (hairstyle, tattoo, piercing ...), with its name
// (the game's text, or the mod's name of an NPC style), its hash and where it comes from (a game item, the mod's NPC
// style, the other character's item). Shown in the mod's small window, a page at a time, and written to
// plugins\ExtendedShops\ExtendedShops_worn_styles.txt and the log, so users can send it.
#pragma once

#include <vise.hpp>

#include <string>

namespace extshops {

void worn_styles_configure(const std::wstring& file, void (*log)(const std::string&));
void worn_styles_request();                         // any thread (menu callback); done on the next tick
void worn_styles_tick(const vise::Host& host, double dt); // VISE tick (script thread)

} // namespace extshops
