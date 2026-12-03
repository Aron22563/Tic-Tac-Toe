#pragma once

#include <array>
#include <optional>

namespace ttt {

inline constexpr int kBoardSize = 3;

enum class Player { X, O };

[[nodiscard]] constexpr Player opponent(Player player) noexcept {
  return player == Player::X ? Player::O : Player::X;
}

[[nodiscard]] constexpr char to_char(Player player) noexcept {
  return player == Player::X ? 'X' : 'O';
}

struct Position {
  int row;
  int col;

  friend constexpr bool operator==(const Position&, const Position&) = default;
};

using WinLine = std::array<Position, kBoardSize>;

// A 3x3 grid of optionally occupied cells. Pure data + rules; no I/O.
class Board {
 public:
  using Cell = std::optional<Player>;

  [[nodiscard]] static constexpr bool contains(Position pos) noexcept {
    return pos.row >= 0 && pos.row < kBoardSize && pos.col >= 0 &&
           pos.col < kBoardSize;
  }

  // Returns the occupant of `pos`. Out-of-range positions read as empty.
  [[nodiscard]] Cell at(Position pos) const noexcept;

  // Places `player` at `pos`. Returns false (and changes nothing) if `pos` is
  // out of range or already occupied.
  bool place(Position pos, Player player) noexcept;

  [[nodiscard]] bool full() const noexcept;

  // The complete line owned by `player`, if any.
  [[nodiscard]] std::optional<WinLine> winning_line(Player player) const;

  void clear() noexcept;

 private:
  std::array<Cell, kBoardSize * kBoardSize> cells_{};
};

}  // namespace ttt
