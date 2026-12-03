#include "ttt/board.hpp"

#include <algorithm>

namespace ttt {
namespace {

constexpr std::array<WinLine, 8> kLines{{
    {{{0, 0}, {0, 1}, {0, 2}}},
    {{{1, 0}, {1, 1}, {1, 2}}},
    {{{2, 0}, {2, 1}, {2, 2}}},
    {{{0, 0}, {1, 0}, {2, 0}}},
    {{{0, 1}, {1, 1}, {2, 1}}},
    {{{0, 2}, {1, 2}, {2, 2}}},
    {{{0, 0}, {1, 1}, {2, 2}}},
    {{{0, 2}, {1, 1}, {2, 0}}},
}};

constexpr std::size_t index_of(Position pos) noexcept {
  return static_cast<std::size_t>(pos.row * kBoardSize + pos.col);
}

}  // namespace

Board::Cell Board::at(Position pos) const noexcept {
  return contains(pos) ? cells_[index_of(pos)] : Cell{};
}

bool Board::place(Position pos, Player player) noexcept {
  if (!contains(pos) || cells_[index_of(pos)].has_value()) {
    return false;
  }
  cells_[index_of(pos)] = player;
  return true;
}

bool Board::full() const noexcept {
  return std::all_of(cells_.begin(), cells_.end(),
                     [](const Cell& cell) { return cell.has_value(); });
}

std::optional<WinLine> Board::winning_line(Player player) const {
  for (const WinLine& line : kLines) {
    const bool owned = std::all_of(line.begin(), line.end(), [&](Position pos) {
      return cells_[index_of(pos)] == player;
    });
    if (owned) {
      return line;
    }
  }
  return std::nullopt;
}

void Board::clear() noexcept { cells_.fill(std::nullopt); }

}  // namespace ttt
