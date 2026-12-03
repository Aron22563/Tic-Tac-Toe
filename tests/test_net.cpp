// Tests for newline framing in net::Peer, over a local socket pair.
#include <sys/socket.h>
#include <unistd.h>

#include <cstdlib>
#include <string>
#include <vector>

#include "check.hpp"
#include "net.hpp"

namespace {

using ttt::net::Peer;
using ttt::net::Socket;

struct Pair {
  Peer a;
  Peer b;
  int raw_a;  // a's fd, for injecting raw bytes
};

Pair make_pair() {
  int fds[2];
  if (::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) != 0) {
    std::abort();
  }
  return {Peer{Socket{fds[0]}}, Peer{Socket{fds[1]}}, fds[0]};
}

void send_goes_through_receive() {
  auto [a, b, raw] = make_pair();
  CHECK(a.send_line("MOVE 1 2"));
  CHECK(a.send_line("NEWROUND 1"));

  std::vector<std::string> lines;
  CHECK(b.receive(lines) == Peer::State::Open);
  CHECK(lines.size() == 2);
  CHECK(lines[0] == "MOVE 1 2");
  CHECK(lines[1] == "NEWROUND 1");
}

void receive_does_not_block_without_data() {
  auto [a, b, raw] = make_pair();
  std::vector<std::string> lines;
  CHECK(b.receive(lines) == Peer::State::Open);
  CHECK(lines.empty());
}

void partial_lines_are_buffered() {
  auto [a, b, raw] = make_pair();
  std::vector<std::string> lines;

  CHECK(::write(raw, "MOVE 0", 6) == 6);
  CHECK(b.receive(lines) == Peer::State::Open);
  CHECK(lines.empty());

  CHECK(::write(raw, " 0\r\n", 4) == 4);
  CHECK(b.receive(lines) == Peer::State::Open);
  CHECK(lines.size() == 1);
  CHECK(lines[0] == "MOVE 0 0");  // CR stripped
}

void close_is_reported_after_pending_lines() {
  int fds[2];
  CHECK(::socketpair(AF_UNIX, SOCK_STREAM, 0, fds) == 0);
  Peer receiver{Socket{fds[1]}};
  {
    Peer sender{Socket{fds[0]}};
    CHECK(sender.send_line("NEWROUND 1"));
  }  // sender closes here

  std::vector<std::string> lines;
  CHECK(receiver.receive(lines) == Peer::State::Closed);
  CHECK(lines.size() == 1);
  CHECK(lines[0] == "NEWROUND 1");
}

void overlong_line_closes_the_peer() {
  auto [a, b, raw] = make_pair();
  const std::string junk(Peer::kMaxLineLength + 1, 'x');
  CHECK(::write(raw, junk.data(), junk.size()) ==
        static_cast<ssize_t>(junk.size()));
  std::vector<std::string> lines;
  CHECK(b.receive(lines) == Peer::State::Closed);
}

}  // namespace

int main() {
  send_goes_through_receive();
  receive_does_not_block_without_data();
  partial_lines_are_buffered();
  close_is_reported_after_pending_lines();
  overlong_line_closes_the_peer();

  if (::tests::failures != 0) {
    std::cerr << ::tests::failures << " check(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "all net tests passed\n";
  return EXIT_SUCCESS;
}
