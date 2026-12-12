// ExtendedShops - the player picks the studio camera for an NPC tattoo.
//
// NPC tattoos have no camera position of their own; they borrow a game tattoo's (native_hooks.cpp). Where that
// shows the wrong side (a face tattoo on the left cheek, camera on the right), the player looks at the NPC tattoo
// in the studio and presses Page Up / Page Down (controller: left / right stick click): the tattoo borrows the next / previous camera of its row's
// candidates. Moving off the tile and back shows it. Picks are kept per studio in TattooCameras.txt.
#pragma once

#include <cstdint>
#include <string>

#include <vise.hpp>

namespace extshops {

void tattoo_camera_load(const std::wstring& file, void (*log)(const std::string&));
// The message title ([Texts] mod_name).
void tattoo_camera_set_title(const std::string& title);
// Every tick (game thread).
void tattoo_camera_tick(const vise::Host& host);

} // namespace extshops
