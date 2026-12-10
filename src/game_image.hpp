// ExtendedShops - where the game's code is, and checks before touching it.
#pragma once

#include <cstdint>

namespace extshops {

// SizeOfImage of game_scarlett_master.exe 1.0.2.1 (Xbox Series build that LarpCity runs).
inline constexpr uint32_t kImageSize1021 = 184995840u;

// Base address of the game image in this process, 0 if not found. The emulator maps the
// image itself, so it is no regular module: we look for its PE header in memory.
uintptr_t find_game_image();

// True when the native handler at `handler` is the one for `native_hash`: every handler starts with
// `cmp dword ptr [rcx+10h], 0; js <stub>`, and the stub stores the native's 64-bit hash with
// `mov rcx, imm64`. This is how VISE itself verifies handlers.
bool is_native_handler(uintptr_t handler, uint64_t native_hash);

} // namespace extshops
