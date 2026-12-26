// ExtendedShops - which rack of a clothing store an NPC garment hangs on.
//
// A garment hangs with its like: what each rack takes comes from the game's own pieces on it (generated/garment_racks.hpp,
// tools/gen_garment_racks.py says how). Of the racks of one store only the best one offers a garment. A few odd pieces
// of the game on a rack (sleeveless T-shirts on the tank top rack) bring nothing along (2026-12-26).
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace extshops {

// Whether the table knows a rack of the stores for this body. One it does not know is another mod's or newer than the
// table.
bool is_known_rack(bool female, uint32_t rack);
// The shelves (groups of garments) a rack takes
std::vector<uint16_t> shelves_of_rack(bool female, uint32_t rack);
// The shelf of a garment, by its place in kNpcGarments
uint16_t shelf_of_garment(size_t place);

// Whether the table knows the store with this stock list
bool is_known_store(uint32_t stock_list);
// Whether `rack` is the one rack of the store that offers the shelf's garments
bool is_best_rack_of_store(bool female, uint32_t stock_list, uint32_t rack, uint16_t shelf);

} // namespace extshops
