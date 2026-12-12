// ExtendedShops - which input the player used last: keyboard / mouse or controller (0.32.117, Nico 2026-12-12:
// panels show only the keys of the device in use, switching live). Shared by the tattoo camera and random look panels.
#pragma once

namespace extshops {

enum class InputDevice { Keyboard = 0, Controller = 1 };

// Polls keyboard, mouse and pad 0 (cheap; call it every tick, any thread that ticks).
void input_device_tick();
// The device used last (keyboard until a pad is touched).
InputDevice last_input_device();
// 0.32.125 (Nico: PlayStation symbols on a PlayStation pad): true when the pad symbols should be PlayStation's.
// Neither the game (an Xbox build, Xbox prompts) nor LarpCity / Vodka have a setting for it, so: [Random]
// pad_symbols = auto (a Sony pad, USB vendor 054C, is plugged in) | xbox | playstation. Implemented in pad_type.cpp.
bool playstation_pad();
void set_pad_symbols(int mode); // 0 auto, 1 xbox, 2 playstation

} // namespace extshops
