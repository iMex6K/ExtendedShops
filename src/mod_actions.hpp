// ExtendedShops - the shops' own menu entry that takes the mod's styles off again.
//
// The barbers get one more tab at the end of Creative Styles, the tattoo studios one more entry beside Grillz. (An
// entry of the mod's own beside Creative Styles was tried in 0.22.0: the barber's menu asks for its items but does
// not show it.) It holds one tile. Highlighting the tile previews the player without the NPC styles the mod keeps
// on; buying it empties that list for the character and dresses the player without them. Nothing is booked or paid:
// the purchase itself is refused once the mod has seen it.
//
// The tile is an item like an NPC style (virtual_styles.hpp holds its keys, so the item tables, names and natives
// treat it the same), but no kit exists under its key.
#pragma once

#include <cstdint>

namespace extshops {

inline constexpr uint32_t kResetNode = 0xE57D5A30u;       // the menu entry (its key is the label of its title)
inline constexpr uint32_t kResetTabNode = 0xE57D5A35u;    // barber: a tab of Creative Styles
inline constexpr uint32_t kResetItemBarber = 0xE57D5A31u; // listed as a hair colour
inline constexpr uint32_t kResetItemStudio = 0xE57D5A32u; // listed as a tattoo

inline constexpr bool is_reset_item(uint32_t key) { return key == kResetItemBarber || key == kResetItemStudio; }

} // namespace extshops
