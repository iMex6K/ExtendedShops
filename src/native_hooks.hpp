// ExtendedShops - hooks on the shop natives and on a few engine functions.
//
//   GET_ITEM_SOURCE_LIST / IS_SOURCE_LIST_ITEM   which items a shop sells (longer lists, "yes" for every style)
//   GET_ITEM_SET_ENTRIES                         a shop menu node's items (+ other character's, + NPC styles)
//   UNLOCK_IS_* natives                          locked styles count as unlocked
//   transaction unlock check, unlock flag test   pack, edition and NPC styles can be bought and stay
//   item database lookup                         NPC styles borrow their template's record until the tables have it
// A native handler is `void handler(NativeCallContext*)`: the detours let the game answer first and then change
// the answer for style items.
#pragma once

#include "style_rules.hpp"

#include <cstdint>
#include <string>

namespace extshops {

struct HookReport {
    int installed = 0; // shop and engine hooks
    int wanted = 0;
    int aliases = 0;   // item natives (native_aliases.cpp)
    std::string details;
};

// Installs the detours. `rules` must outlive them; `log` writes a line to the mod's log.
HookReport install_hooks(uintptr_t image_base, StyleRules& rules, void (*log)(const std::string&));
void remove_hooks();

// The PNG shown on tiles of NPC styles (see mod_picture.hpp). Call before install_hooks.
void set_logo_file(const std::wstring& file);
void set_logo_test(int parts); // developer, see native_hooks.cpp

// Developer diagnostics log each (item, caller) pair once; this starts them over (at a loading screen).
void developer_log_again();

} // namespace extshops
