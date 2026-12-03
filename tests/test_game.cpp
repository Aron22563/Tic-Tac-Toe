// Dependency-free tests for the game core. Exit code is non-zero on failure.
#include <cstdlib>
#include <iostream>

#include "check.hpp"
#include "ttt/board.hpp"
#include "ttt/game.hpp"
#include "ttt/protocol.hpp"

namespace {

using namespace ttt;

// Plays the given moves, alternating players starting with the current one.
void play_all(Game& game, std::initializer_list<Position> moves) {
  for (const Position& pos : moves) {
    CHECK(game.play(pos) == MoveResult::Placed);
  }
}

void board_rejects_occupied_and_out_of_range() {
  Board board;
  CHECK(board.place({0, 0}, Player::X));
  CHECK(!board.place({0, 0}, Player::O));
  CHECK(board.at({0, 0}) == Player::X);
  CHECK(!board.place({3, 0}, Player::X));
  CHECK(!board.place({0, -1}, Player::X));
  CHECK(!board.at({5, 5}).has_value());
}

void board_detects_every_winning_line() {
  const WinLine lines[] = {
      {{{0, 0}, {0, 1}, {0, 2}}}, {{{1, 0}, {1, 1}, {1, 2}}},
      {{{2, 0}, {2, 1}, {2, 2}}}, {{{0, 0}, {1, 0}, {2, 0}}},
      {{{0, 1}, {1, 1}, {2, 1}}}, {{{0, 2}, {1, 2}, {2, 2}}},
      {{{0, 0}, {1, 1}, {2, 2}}}, {{{0, 2}, {1, 1}, {2, 0}}},
  };
  for (const WinLine& line : lines) {
    Board board;
    for (const Position& pos : line) {
      board.place(pos, Player::O);
    }
    CHECK(board.winning_line(Player::O) == line);
    CHECK(!board.winning_line(Player::X).has_value());
  }
}

void board_full_and_clear() {
  Board board;
  CHECK(!board.full());
  for (int r = 0; r < kBoardSize; ++r) {
    for (int c = 0; c < kBoardSize; ++c) {
      board.place({r, c}, Player::X);
    }
  }
  CHECK(board.full());
  board.clear();
  CHECK(!board.full());
  CHECK(!board.at({1, 1}).has_value());
}

void game_alternates_turns() {
  Game game;
  CHECK(game.current_player() == Player::X);
  CHECK(game.play({0, 0}) == MoveResult::Placed);
  CHECK(game.current_player() == Player::O);
  CHECK(game.play({0, 0}) == MoveResult::Occupied);
  CHECK(game.current_player() == Player::O);  // failed move keeps the turn
  CHECK(game.play({9, 9}) == MoveResult::OutOfBounds);
}

void game_win_updates_score_and_locks_round() {
  Game game;
  play_all(game, {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}});  // X takes row 0
  CHECK(game.round_over());
  CHECK(game.winner() == Player::X);
  CHECK(game.win_line().has_value());
  CHECK(game.score().x_wins == 1);
  CHECK(game.score().o_wins == 0);
  CHECK(game.play({2, 2}) == MoveResult::RoundOver);
}

void game_draw_is_counted() {
  Game game;
  // X O X
  // X O O
  // O X X
  play_all(
      game,
      {{0, 0}, {0, 1}, {0, 2}, {1, 1}, {1, 0}, {1, 2}, {2, 1}, {2, 0}, {2, 2}});
  CHECK(game.round_over());
  CHECK(!game.winner().has_value());
  CHECK(game.score().draws == 1);
}

void game_new_round_alternates_starter_and_keeps_score() {
  Game game;
  play_all(game, {{0, 0}, {1, 0}, {0, 1}, {1, 1}, {0, 2}});
  game.new_round();
  CHECK(!game.round_over());
  CHECK(!game.winner().has_value());
  CHECK(!game.win_line().has_value());
  CHECK(!game.board().at({0, 0}).has_value());
  CHECK(game.current_player() == Player::O);
  CHECK(game.score().x_wins == 1);
  game.new_round();
  CHECK(game.current_player() == Player::X);
}

void protocol_round_trips() {
  using namespace ttt::protocol;
  const auto move = decode(encode(Move{{2, 1}}));
  CHECK(move.has_value());
  CHECK(std::get<Move>(*move).pos == (Position{2, 1}));

  const auto round = decode(encode(NewRound{3}));
  CHECK(round.has_value());
  CHECK(std::get<NewRound>(*round).round == 3);
}

void protocol_rejects_malformed_input() {
  using ttt::protocol::decode;
  for (const char* bad :
       {"", "MOVE", "MOVE ", "MOVE 1", "MOVE 1 ", "MOVE 1 2 3", "MOVE 3 0",
        "MOVE -1 0", "MOVE a b", "MOVE  1 1", "move 1 1", "NEWROUND",
        "NEWROUND 0", "NEWROUND x", "NEWROUND 1 2", "HELLO"}) {
    CHECK(!decode(bad).has_value());
  }
}

}  // namespace

int main() {
  protocol_round_trips();
  protocol_rejects_malformed_input();
  board_rejects_occupied_and_out_of_range();
  board_detects_every_winning_line();
  board_full_and_clear();
  game_alternates_turns();
  game_win_updates_score_and_locks_round();
  game_draw_is_counted();
  game_new_round_alternates_starter_and_keeps_score();

  if (::tests::failures != 0) {
    std::cerr << ::tests::failures << " check(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "all tests passed\n";
  return EXIT_SUCCESS;
}
