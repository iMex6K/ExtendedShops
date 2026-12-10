// AllStyles - detours on three native handlers of the game.
//
// A native handler is `void handler(NativeCallContext*)`. Script code calls it; we let the
// game answer first and then, for appearance items, turn a "no" into a "yes" or hand back a
// longer shop list.
#pragma once

#include "style_rules.hpp"

#include <cstdint>
#include <string>

namespace allstyles {

struct HookReport {
    int installed = 0;
    int wanted = 0;
    std::string details;
};

// Installs the detours. `rules` must outlive them; `log` writes a line to AllStyles.log.
HookReport install_hooks(uintptr_t image_base, StyleRules& rules, void (*log)(const std::string&));
void remove_hooks();

// Gives every NPC hairstyle its own entries in the game's item database tables (copies of the template
// hairstyle's entries), so the inventory can book them. Call from the game tick; cheap once done.
void extend_item_database(uintptr_t image_base);
// Research: where to write the kit store dump (once, after the templates are worked out).
void set_kit_dump_path(const wchar_t* path);
// Extends the item tables from a thread right at start, before a saved game's inventory is checked.
void start_early_extension(uintptr_t image_base);
void stop_early_extension();

} // namespace allstyles
