#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <variant>

#include "ttt/board.hpp"

// Wire format between two peers: one ASCII line per message.
//
//   MOVE <row> <col>   the sender placed its sign at (row, col)
//   NEWROUND <n>       the sender started round n (n >= 1; the first round
//                      of a session is round 0)
//
// Each peer runs its own Game and validates the other's messages against it,
// so the protocol carries no board state.
namespace ttt::protocol {

struct Move {
  Position pos;
};
struct NewRound {
  int round;
};
using Message = std::variant<Move, NewRound>;

// Encodes `message` without a trailing newline.
[[nodiscard]] std::string encode(const Message& message);

// Parses one line (without newline). Returns nullopt for anything malformed,
// including out-of-range coordinates.
[[nodiscard]] std::optional<Message> decode(std::string_view line);

}  // namespace ttt::protocol
