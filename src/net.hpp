#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// Minimal POSIX TCP helpers for a two-peer connection.
namespace ttt::net {

// Owning file descriptor.
class Socket {
 public:
  Socket() = default;
  explicit Socket(int fd) noexcept : fd_(fd) {}
  ~Socket();

  Socket(Socket&& other) noexcept;
  Socket& operator=(Socket&& other) noexcept;
  Socket(const Socket&) = delete;
  Socket& operator=(const Socket&) = delete;

  [[nodiscard]] int fd() const noexcept { return fd_; }

 private:
  int fd_ = -1;
};

// Both throw std::runtime_error on failure.

// Listens on `port` (IPv6 dual-stack when available) and blocks until one peer
// connects.
[[nodiscard]] Socket listen_and_accept(std::uint16_t port);

// Connects to `host` (name or address) on `port`.
[[nodiscard]] Socket connect_to(const std::string& host, std::uint16_t port);

// Newline-delimited message stream over a connected socket.
class Peer {
 public:
  enum class State { Open, Closed };

  // Longest accepted line (excluding newline); longer input closes the peer.
  static constexpr std::size_t kMaxLineLength = 64;

  explicit Peer(Socket socket) noexcept : socket_(std::move(socket)) {}

  // Sends `line` plus a newline. Returns false if the connection is broken.
  bool send_line(std::string_view line);

  // Appends every complete line received so far to `lines` without blocking.
  // Lines received before a close are still delivered alongside State::Closed.
  State receive(std::vector<std::string>& lines);

 private:
  Socket socket_;
  std::string buffer_;
};

}  // namespace ttt::net
