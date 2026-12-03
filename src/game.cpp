#include "ttt/game.hpp"

namespace ttt {

MoveResult Game::play(Position pos) {
  if (round_over_) {
    return MoveResult::RoundOver;
  }
  if (!Board::contains(pos)) {
    return MoveResult::OutOfBounds;
  }
  if (!board_.place(pos, current_)) {
    return MoveResult::Occupied;
  }

  if (auto line = board_.winning_line(current_)) {
    round_over_ = true;
    winner_ = current_;
    win_line_ = line;
    ++(current_ == Player::X ? score_.x_wins : score_.o_wins);
  } else if (board_.full()) {
    round_over_ = true;
    ++score_.draws;
  } else {
    current_ = opponent(current_);
  }
  return MoveResult::Placed;
}

void Game::new_round() {
  board_.clear();
  current_ = next_starter_;
  next_starter_ = opponent(current_);
  round_over_ = false;
  winner_.reset();
  win_line_.reset();
}

}  // namespace ttt
