// The place where the game books a look into the inventory: it reads the ped's look once and works on that copy.
#pragma once

#include <cstdint>
#include <string>

namespace extshops {

bool hook_look_booking(uintptr_t image_base, std::string& details);
// Item definition lookup: whether `key` is part of a game item the look being booked shows in full, so no item now.
bool look_being_booked_hides(uint32_t key, uintptr_t caller_rva);

} // namespace extshops
