#pragma once

#include <optional>

#include "net.hpp"
#include "ttt/game.hpp"

namespace ttt::ui {

// An established connection to the other player.
struct Online {
  net::Peer peer;
  Player local;  // the sign this side plays; the remote side plays the other
};

// Runs the interactive ncurses front end until the user quits. Without
// `online`, both players share this keyboard.
void run(Game& game, std::optional<Online> online = std::nullopt);

}  // namespace ttt::ui
