// AllStyles - research aid: which shop lists the game asks about, and with which items.
//
// Writes plugins\AllStyles\AllStyles_lists.txt every few seconds while it changes. Used to find the
// lists of shops whose items are not in the known appearance table (tattoo parlours, piercings).
#pragma once

#include <cstdint>
#include <string>

namespace allstyles {

void probe_source_list_query(uint32_t list, uint32_t item, bool game_answer);
void probe_unlock_query(uint32_t unlock_id, bool game_answer);
// An unlock check that stays "no" after AllStyles decided (to find gates that are not item keys).
void probe_unlock_still_locked(const char* native, uint32_t unlock_id);
// Called from the VISE tick: rewrites the file when something new came in.
void probe_flush(const std::wstring& path, double dt);

} // namespace allstyles
