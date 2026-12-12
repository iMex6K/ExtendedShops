// ExtendedShops - which input the player used last: keyboard / mouse or controller (0.32.117, Nico 2026-12-12:
// panels show only the keys of the device in use, switching live). Shared by the tattoo camera and random look panels.
#pragma once

namespace extshops {

enum class InputDevice { Keyboard = 0, Controller = 1 };

// Polls keyboard, mouse and pad 0 (cheap; call it every tick, any thread that ticks).
void input_device_tick();
// The device used last (keyboard until a pad is touched).
InputDevice last_input_device();

} // namespace extshops
