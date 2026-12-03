#include "net.hpp"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <utility>

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0  // callers must ignore SIGPIPE instead
#endif

namespace ttt::net {
namespace {

[[noreturn]] void fail(const std::string& what, int err = errno) {
  throw std::runtime_error(what + ": " + std::strerror(err));
}

void disable_nagle(int fd) {
  const int on = 1;
  ::setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
}

// Bound, listening socket; prefers IPv6 dual-stack, falls back to IPv4.
Socket open_listener(std::uint16_t port) {
  const int on = 1;
  const int off = 0;

  Socket v6{::socket(AF_INET6, SOCK_STREAM, 0)};
  if (v6.fd() >= 0) {
    ::setsockopt(v6.fd(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
    ::setsockopt(v6.fd(), IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof off);
    sockaddr_in6 addr{};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(port);
    if (::bind(v6.fd(), reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0 &&
        ::listen(v6.fd(), 1) == 0) {
      return v6;
    }
  }

  Socket v4{::socket(AF_INET, SOCK_STREAM, 0)};
  if (v4.fd() < 0) {
    fail("socket");
  }
  ::setsockopt(v4.fd(), SOL_SOCKET, SO_REUSEADDR, &on, sizeof on);
  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(port);
  if (::bind(v4.fd(), reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0) {
    fail("bind port " + std::to_string(port));
  }
  if (::listen(v4.fd(), 1) != 0) {
    fail("listen");
  }
  return v4;
}

}  // namespace

Socket::~Socket() {
  if (fd_ >= 0) {
    ::close(fd_);
  }
}

Socket::Socket(Socket&& other) noexcept : fd_(std::exchange(other.fd_, -1)) {}

Socket& Socket::operator=(Socket&& other) noexcept {
  if (this != &other) {
    if (fd_ >= 0) {
      ::close(fd_);
    }
    fd_ = std::exchange(other.fd_, -1);
  }
  return *this;
}

Socket listen_and_accept(std::uint16_t port) {
  const Socket listener = open_listener(port);
  int fd = -1;
  do {
    fd = ::accept(listener.fd(), nullptr, nullptr);
  } while (fd < 0 && errno == EINTR);
  if (fd < 0) {
    fail("accept");
  }
  disable_nagle(fd);
  return Socket{fd};
}

Socket connect_to(const std::string& host, std::uint16_t port) {
  addrinfo hints{};
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  addrinfo* results = nullptr;
  const int rc = ::getaddrinfo(host.c_str(), std::to_string(port).c_str(),
                               &hints, &results);
  if (rc != 0) {
    throw std::runtime_error("cannot resolve '" + host +
                             "': " + ::gai_strerror(rc));
  }
  const std::unique_ptr<addrinfo, decltype(&::freeaddrinfo)> guard(
      results, ::freeaddrinfo);

  int last_error = ECONNREFUSED;
  for (const addrinfo* ai = results; ai != nullptr; ai = ai->ai_next) {
    Socket socket{::socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol)};
    if (socket.fd() < 0) {
      last_error = errno;
      continue;
    }
    if (::connect(socket.fd(), ai->ai_addr, ai->ai_addrlen) == 0) {
      disable_nagle(socket.fd());
      return socket;
    }
    last_error = errno;
  }
  fail("connect to " + host + ":" + std::to_string(port), last_error);
}

bool Peer::send_line(std::string_view line) {
  std::string data{line};
  data += '\n';
  std::size_t sent = 0;
  while (sent < data.size()) {
    const ssize_t n = ::send(socket_.fd(), data.data() + sent,
                             data.size() - sent, MSG_NOSIGNAL);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

Peer::State Peer::receive(std::vector<std::string>& lines) {
  State state = State::Open;
  char chunk[256];
  for (;;) {
    const ssize_t n = ::recv(socket_.fd(), chunk, sizeof chunk, MSG_DONTWAIT);
    if (n > 0) {
      buffer_.append(chunk, static_cast<std::size_t>(n));
      continue;
    }
    if (n == 0) {
      state = State::Closed;
    } else if (errno == EINTR) {
      continue;
    } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
      state = State::Closed;
    }
    break;
  }

  for (std::size_t newline; (newline = buffer_.find('\n')) != std::string::npos;
       buffer_.erase(0, newline + 1)) {
    std::string line = buffer_.substr(0, newline);
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    lines.push_back(std::move(line));
  }
  if (buffer_.size() > kMaxLineLength) {
    state = State::Closed;  // peer is not speaking our protocol
  }
  return state;
}

}  // namespace ttt::net
