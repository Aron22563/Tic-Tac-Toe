#include "ui.hpp"

#include <ncurses.h>

#include <array>
#include <clocale>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "ttt/protocol.hpp"

namespace ttt::ui {
namespace {

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------
constexpr int kCellHeight = 6;  // includes one separator line
constexpr int kCellWidth =
    12;  // terminal glyphs are ~2:1, so this looks square
constexpr int kGridHeight = kBoardSize * kCellHeight + 1;
constexpr int kGridWidth = kBoardSize * kCellWidth + 1;
constexpr int kMenuHeight = 5;
constexpr int kMinRows = kGridHeight + kMenuHeight;
constexpr int kMinCols = kGridWidth + 2;

constexpr int kGlyphHeight = 3;
constexpr int kGlyphWidth = 5;
using Glyph = std::array<const char*, kGlyphHeight>;
constexpr Glyph kGlyphX{R"(\   /)", "  X  ", R"(/   \)"};
constexpr Glyph kGlyphO{" .-. ", "(   )", " '-' "};

enum ColorPair : short { kColorX = 1, kColorO, kColorWin };

// ---------------------------------------------------------------------------
// RAII wrappers around ncurses resources
// ---------------------------------------------------------------------------
class CursesSession {
 public:
  CursesSession() {
    std::setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    if (has_colors()) {
      start_color();
      use_default_colors();
      init_pair(kColorX, COLOR_CYAN, -1);
      init_pair(kColorO, COLOR_YELLOW, -1);
      init_pair(kColorWin, COLOR_GREEN, -1);
    }
  }
  ~CursesSession() { endwin(); }

  CursesSession(const CursesSession&) = delete;
  CursesSession& operator=(const CursesSession&) = delete;
};

class Window {
 public:
  Window() = default;
  Window(int height, int width, int y, int x)
      : win_(newwin(height, width, y, x)) {}

  [[nodiscard]] WINDOW* get() const noexcept { return win_.get(); }

 private:
  struct Deleter {
    void operator()(WINDOW* win) const noexcept { delwin(win); }
  };
  std::unique_ptr<WINDOW, Deleter> win_;
};

attr_t color(ColorPair pair) {
  return has_colors() ? static_cast<attr_t>(COLOR_PAIR(pair)) : A_NORMAL;
}

// ---------------------------------------------------------------------------
// Terminal UI
// ---------------------------------------------------------------------------
class TerminalUi {
 public:
  TerminalUi(Game& game, std::optional<Online> online)
      : game_(game), online_(std::move(online)) {
    if (online_) {
      timeout(kPollMs);  // wake regularly to check the network
    }
    layout();
  }

  void run() {
    for (bool running = true; running;) {
      poll_network();
      render();
      running = handle_key(getch());
    }
  }

 private:
  static constexpr int kPollMs = 50;

  [[nodiscard]] bool online() const { return online_.has_value(); }

  // Returns false when the user asked to quit.
  bool handle_key(int key) {
    if (key == ERR) {  // poll timeout, no input
      return true;
    }
    message_.clear();

    switch (key) {
      case 'q':
      case 'Q':
        return false;
      case KEY_RESIZE:
        layout();
        return true;
      default:
        break;
    }
    if (too_small_) {
      return true;
    }

    switch (key) {
      case KEY_UP:
      case 'w':
      case 'k':
        move_cursor(-1, 0);
        break;
      case KEY_DOWN:
      case 's':
      case 'j':
        move_cursor(1, 0);
        break;
      case KEY_LEFT:
      case 'a':
      case 'h':
        move_cursor(0, -1);
        break;
      case KEY_RIGHT:
      case 'd':
      case 'l':
        move_cursor(0, 1);
        break;
      case KEY_ENTER:
      case '\n':
      case '\r':
      case ' ':
        place();
        break;
      case 'r':
      case 'R':
        request_new_round();
        break;
      default:
        message_ = "No matching key found!";
        break;
    }
    return true;
  }

  void move_cursor(int d_row, int d_col) {
    const Position next{cursor_.row + d_row, cursor_.col + d_col};
    if (Board::contains(next)) {
      cursor_ = next;
    } else {
      message_ = "Not a valid move!";
    }
  }

  void start_new_round() {
    game_.new_round();
    cursor_ = kCenter;
    ++round_;
  }

  void request_new_round() {
    if (online()) {
      if (!connected_) {
        message_ = "Opponent disconnected.";
        return;
      }
      if (!game_.round_over()) {
        message_ = "Finish the current round first.";
        return;
      }
      send(protocol::NewRound{round_ + 1});
    }
    start_new_round();
  }

  void send(const protocol::Message& message) {
    if (!online_->peer.send_line(protocol::encode(message))) {
      disconnect("Connection lost.");
    }
  }

  void disconnect(const std::string& reason) {
    connected_ = false;
    message_ = reason;
  }

  // Applies everything the opponent has sent since the last call.
  void poll_network() {
    if (!online() || !connected_) {
      return;
    }
    std::vector<std::string> lines;
    const auto state = online_->peer.receive(lines);
    for (const std::string& line : lines) {
      if (!apply_remote(line)) {
        disconnect("Opponent sent an invalid message; disconnected.");
        return;
      }
    }
    if (state == net::Peer::State::Closed) {
      disconnect("Opponent disconnected.");
    }
  }

  // Returns false if the message is malformed or illegal in the current state.
  bool apply_remote(const std::string& line) {
    const auto message = protocol::decode(line);
    if (!message) {
      return false;
    }
    if (const auto* move = std::get_if<protocol::Move>(&*message)) {
      return game_.current_player() != online_->local &&
             game_.play(move->pos) == MoveResult::Placed;
    }
    const int requested = std::get<protocol::NewRound>(*message).round;
    if (requested <= round_) {
      return true;  // both players asked at the same time
    }
    if (requested != round_ + 1 || !game_.round_over()) {
      return false;
    }
    start_new_round();
    return true;
  }

  void place() {
    if (online()) {
      if (!connected_) {
        message_ = "Opponent disconnected.";
        return;
      }
      if (!game_.round_over() && game_.current_player() != online_->local) {
        message_ = "Not your turn!";
        return;
      }
    }
    switch (game_.play(cursor_)) {
      case MoveResult::Placed:
        if (online()) {
          send(protocol::Move{cursor_});
        }
        break;
      case MoveResult::Occupied:
        message_ = "That field is already taken!";
        break;
      case MoveResult::RoundOver:  // the status line already says so
        break;
      case MoveResult::OutOfBounds:
        message_ = "Not a valid move!";
        break;
    }
  }

  // (Re)creates the windows for the current terminal size.
  void layout() {
    grid_ = Window{};
    menu_ = Window{};

    int rows = 0;
    int cols = 0;
    getmaxyx(stdscr, rows, cols);
    erase();

    too_small_ = rows < kMinRows || cols < kMinCols;
    if (too_small_) {
      mvprintw(0, 0, "Terminal too small: need %dx%d, have %dx%d.", kMinCols,
               kMinRows, cols, rows);
      mvprintw(1, 0, "Resize the window or press 'q' to quit.");
      return;
    }

    menu_ = Window{kMenuHeight, cols, rows - kMenuHeight, 0};
    grid_ =
        Window{kGridHeight, kGridWidth, (rows - kMenuHeight - kGridHeight) / 2,
               (cols - kGridWidth) / 2};
  }

  void render() {
    wnoutrefresh(stdscr);
    if (!too_small_) {
      draw_grid();
      draw_menu();
      wnoutrefresh(grid_.get());
      wnoutrefresh(menu_.get());
    }
    doupdate();
  }

  void draw_grid() {
    WINDOW* win = grid_.get();
    werase(win);
    box(win, 0, 0);
    for (int i = 1; i < kBoardSize; ++i) {
      const int y = i * kCellHeight;
      const int x = i * kCellWidth;
      mvwhline(win, y, 1, ACS_HLINE, kGridWidth - 2);
      mvwvline(win, 1, x, ACS_VLINE, kGridHeight - 2);
      mvwaddch(win, y, 0, ACS_LTEE);
      mvwaddch(win, y, kGridWidth - 1, ACS_RTEE);
      mvwaddch(win, 0, x, ACS_TTEE);
      mvwaddch(win, kGridHeight - 1, x, ACS_BTEE);
    }
    for (int i = 1; i < kBoardSize; ++i) {
      for (int j = 1; j < kBoardSize; ++j) {
        mvwaddch(win, i * kCellHeight, j * kCellWidth, ACS_PLUS);
      }
    }
    for (int row = 0; row < kBoardSize; ++row) {
      for (int col = 0; col < kBoardSize; ++col) {
        draw_cell({row, col});
      }
    }
  }

  void draw_cell(Position pos) {
    WINDOW* win = grid_.get();
    const int top = pos.row * kCellHeight + 1;
    const int left = pos.col * kCellWidth + 1;
    const bool selected = !game_.round_over() && pos == cursor_;
    const attr_t base = selected ? A_REVERSE : A_NORMAL;

    for (int y = 0; y < kCellHeight - 1; ++y) {
      mvwhline(win, top + y, left, ' ' | base, kCellWidth - 1);
    }

    const auto occupant = game_.board().at(pos);
    if (!occupant) {
      return;
    }

    const bool winning = is_winning_cell(pos);
    attr_t attr = base | A_BOLD;
    if (winning) {
      attr |= color(kColorWin);
    } else {
      attr |= color(*occupant == Player::X ? kColorX : kColorO);
    }

    const Glyph& glyph = *occupant == Player::X ? kGlyphX : kGlyphO;
    const int glyph_top = top + (kCellHeight - 1 - kGlyphHeight) / 2;
    const int glyph_left = left + (kCellWidth - 1 - kGlyphWidth) / 2;
    wattron(win, attr);
    for (int y = 0; y < kGlyphHeight; ++y) {
      mvwaddstr(win, glyph_top + y, glyph_left, glyph[y]);
    }
    wattroff(win, attr);
  }

  [[nodiscard]] bool is_winning_cell(Position pos) const {
    const auto& line = game_.win_line();
    if (!line) {
      return false;
    }
    for (const Position& cell : *line) {
      if (cell == pos) {
        return true;
      }
    }
    return false;
  }

  [[nodiscard]] std::string status_line() const {
    std::string status;
    if (online()) {
      status = std::string("You are ") + to_char(online_->local) + ".  ";
    }
    if (!game_.round_over()) {
      if (online()) {
        status += game_.current_player() == online_->local ? "Your turn"
                                                           : "Opponent's turn";
      } else {
        status += std::string("Player ") + to_char(game_.current_player()) +
                  "'s turn";
      }
    } else if (const auto winner = game_.winner()) {
      status +=
          online() ? (*winner == online_->local ? "You win!" : "Opponent wins!")
                   : std::string("Player ") + to_char(*winner) + " wins!";
      status += "  Press 'r' for a new round.";
    } else {
      status += "It's a draw!  Press 'r' for a new round.";
    }
    if (online() && !connected_) {
      status += "  [offline - press 'q' to quit]";
    }
    if (!message_.empty()) {
      status += "   " + message_;
    }
    return status;
  }

  void draw_menu() {
    WINDOW* win = menu_.get();
    werase(win);
    box(win, 0, 0);
    const int width = getmaxx(win) - 4;

    wattron(win, A_BOLD);
    mvwaddnstr(win, 1, 2, status_line().c_str(), width);
    wattroff(win, A_BOLD);

    const Score& score = game_.score();
    const std::string scores = "Score   X: " + std::to_string(score.x_wins) +
                               "   O: " + std::to_string(score.o_wins) +
                               "   Draws: " + std::to_string(score.draws);
    mvwaddnstr(win, 2, 2, scores.c_str(), width);
    mvwaddnstr(
        win, 3, 2,
        "Arrows/WASD: move   Enter/Space: place   r: new round   q: quit",
        width);
  }

  static constexpr Position kCenter{1, 1};

  Game& game_;
  std::optional<Online> online_;
  bool connected_ = true;
  int round_ = 0;  // round number, in step with the opponent when online
  Position cursor_ = kCenter;
  std::string message_;
  bool too_small_ = false;
  Window grid_;
  Window menu_;
};

}  // namespace

void run(Game& game, std::optional<Online> online) {
  CursesSession session;  // must outlive the windows owned by TerminalUi
  TerminalUi ui{game, std::move(online)};
  ui.run();
}

}  // namespace ttt::ui
