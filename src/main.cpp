#include <charconv>
#include <csignal>
#include <cstdint>
#include <exception>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "net.hpp"
#include "ttt/game.hpp"
#include "ui.hpp"

namespace {

constexpr std::uint16_t kDefaultPort = 7777;

void print_usage(std::ostream& out) {
  out << "Usage:\n"
         "  tic-tac-toe                      two players, one keyboard\n"
         "  tic-tac-toe host [port]          wait for an opponent (you are X)\n"
         "  tic-tac-toe join <host> [port]   connect to a host (you are O)\n"
         "Default port: "
      << kDefaultPort << '\n';
}

std::optional<std::uint16_t> parse_port(std::string_view text) {
  unsigned value = 0;
  const char* const end = text.data() + text.size();
  const auto [ptr, ec] = std::from_chars(text.data(), end, value);
  if (ec != std::errc{} || ptr != end || value < 1 || value > 65535) {
    return std::nullopt;
  }
  return static_cast<std::uint16_t>(value);
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGPIPE, SIG_IGN);  // a closed peer must not kill the game

  const std::string mode = argc > 1 ? argv[1] : "";
  const bool is_host = mode == "host";
  const bool is_join = mode == "join";
  const int port_arg = is_join ? 3 : 2;

  if (argc > 1 && !is_host && !is_join) {
    print_usage(std::cerr);
    return 2;
  }
  if ((is_join && argc < 3) || argc > port_arg + 1) {
    print_usage(std::cerr);
    return 2;
  }

  std::uint16_t port = kDefaultPort;
  if (argc > port_arg) {
    const auto parsed = parse_port(argv[port_arg]);
    if (!parsed) {
      std::cerr << "Invalid port: " << argv[port_arg] << '\n';
      return 2;
    }
    port = *parsed;
  }

  try {
    std::optional<ttt::ui::Online> online;
    if (is_host) {
      std::cout << "Waiting for an opponent on port " << port
                << " (Ctrl+C to cancel)..." << std::endl;
      online.emplace(ttt::net::Peer{ttt::net::listen_and_accept(port)},
                     ttt::Player::X);
    } else if (is_join) {
      online.emplace(ttt::net::Peer{ttt::net::connect_to(argv[2], port)},
                     ttt::Player::O);
    }

    ttt::Game game;
    ttt::ui::run(game, std::move(online));
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << '\n';
    return 1;
  }
  return 0;
}
