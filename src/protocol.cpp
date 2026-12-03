#include "ttt/protocol.hpp"

#include <charconv>

namespace ttt::protocol {
namespace {

bool consume_int(std::string_view& text, int& out) {
  const char* const end = text.data() + text.size();
  const auto [ptr, ec] = std::from_chars(text.data(), end, out);
  if (ec != std::errc{}) {
    return false;
  }
  text.remove_prefix(static_cast<std::size_t>(ptr - text.data()));
  return true;
}

}  // namespace

std::string encode(const Message& message) {
  if (const auto* move = std::get_if<Move>(&message)) {
    return "MOVE " + std::to_string(move->pos.row) + ' ' +
           std::to_string(move->pos.col);
  }
  return "NEWROUND " + std::to_string(std::get<NewRound>(message).round);
}

std::optional<Message> decode(std::string_view line) {
  constexpr std::string_view kNewRoundPrefix = "NEWROUND ";
  if (line.starts_with(kNewRoundPrefix)) {
    line.remove_prefix(kNewRoundPrefix.size());
    int round = 0;
    if (!consume_int(line, round) || !line.empty() || round < 1) {
      return std::nullopt;
    }
    return Message{NewRound{round}};
  }

  constexpr std::string_view kMovePrefix = "MOVE ";
  if (!line.starts_with(kMovePrefix)) {
    return std::nullopt;
  }
  line.remove_prefix(kMovePrefix.size());

  Position pos{};
  if (!consume_int(line, pos.row) || !line.starts_with(' ')) {
    return std::nullopt;
  }
  line.remove_prefix(1);
  if (!consume_int(line, pos.col) || !line.empty() || !Board::contains(pos)) {
    return std::nullopt;
  }
  return Message{Move{pos}};
}

}  // namespace ttt::protocol
