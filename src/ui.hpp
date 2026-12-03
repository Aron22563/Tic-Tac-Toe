#pragma once

#include "ttt/game.hpp"

namespace ttt::ui {

// Runs the interactive ncurses front end until the user quits.
void run(Game& game);

}  // namespace ttt::ui
