// ExtendedShops - the message that tells the player the mod is loaded.
//
// Shown once per game session in the game's own hint box (VISE::_SHOW_HINT, VISE 0.3.1 and newer), a few seconds
// after the loading screen is gone and the player can move.
#pragma once

#include <vise.hpp>

#include <string>

namespace extshops {

// No loading screen, and the player has a character.
bool player_in_game(const vise::Host& host);

// Call every tick. `log` gets one line when the message was shown or could not be.
void start_message_tick(const vise::Host& host, double dt, const std::string& title, const std::string& body,
                        void (*log)(const std::string&));

} // namespace extshops
