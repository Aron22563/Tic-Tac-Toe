#pragma once

#include <optional>

#include "ttt/board.hpp"

namespace ttt {

enum class MoveResult {
  Placed,
  Occupied,
  OutOfBounds,
  RoundOver,
};

struct Score {
  int x_wins = 0;
  int o_wins = 0;
  int draws = 0;
};

// Turn order, round lifecycle and scoring. Independent of any UI.
class Game {
 public:
  Game() = default;

  // Attempts to place the current player's sign at `pos`. Advances the turn
  // or finishes the round on success.
  MoveResult play(Position pos);

  // Clears the board; the starting player alternates every round.
  void new_round();

  [[nodiscard]] const Board& board() const noexcept { return board_; }
  [[nodiscard]] Player current_player() const noexcept { return current_; }
  [[nodiscard]] bool round_over() const noexcept { return round_over_; }
  [[nodiscard]] std::optional<Player> winner() const noexcept {
    return winner_;
  }
  [[nodiscard]] const std::optional<WinLine>& win_line() const noexcept {
    return win_line_;
  }
  [[nodiscard]] const Score& score() const noexcept { return score_; }

 private:
  Board board_;
  Player current_ = Player::X;
  Player next_starter_ = Player::O;
  bool round_over_ = false;
  std::optional<Player> winner_;
  std::optional<WinLine> win_line_;
  Score score_;
};

}  // namespace ttt
