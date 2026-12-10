// AllStyles - research aid: dumps what the item database says about every style item, and which
// appearance kits exist, to plugins\AllStyles\AllStyles_dump.txt (vise-menu action "Dump style data").
#pragma once

#include <vise.hpp>

#include <string>

namespace allstyles {

// Must run on the game's script thread (the VISE tick).
void dump_style_data(const vise::Host& host, const std::wstring& path);

} // namespace allstyles
