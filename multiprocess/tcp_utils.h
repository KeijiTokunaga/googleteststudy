#pragma once

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <csignal>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

namespace multiprocess_demo {

struct BoundSocket {
  int fd = -1;
  std::uint16_t port = 0;
};

inline void CloseFd(int& fd) {
  if (fd >= 0) {
    ::close(fd);
    fd = -1;
  }
}

inline BoundSocket CreateLoopbackServer(std::uint16_t requested_port = 0,
                                        bool bind_any = false) {
  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) {
    throw std::runtime_error("Failed to create server socket");
  }

  int reuse = 1;
  ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(bind_any ? INADDR_ANY : INADDR_LOOPBACK);
  addr.sin_port = htons(requested_port);

  if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    CloseFd(fd);
    throw std::runtime_error("Failed to bind server socket on port " +
                             std::to_string(requested_port));
  }
  if (::listen(fd, 16) < 0) {
    CloseFd(fd);
    throw std::runtime_error("Failed to listen on server socket");
  }

  sockaddr_in bound{};
  socklen_t len = sizeof(bound);
  if (::getsockname(fd, reinterpret_cast<sockaddr*>(&bound), &len) < 0) {
    CloseFd(fd);
    throw std::runtime_error("Failed to get bound port");
  }

  return BoundSocket{fd, ntohs(bound.sin_port)};
}

inline int ConnectTcp(const std::string& host, std::uint16_t port, int timeout_sec = 2) {
  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  addrinfo* results = nullptr;
  const std::string port_str = std::to_string(port);
  if (::getaddrinfo(host.c_str(), port_str.c_str(), &hints, &results) != 0 || results == nullptr) {
    throw std::runtime_error("Failed to resolve host: " + host);
  }

  int fd = -1;
  for (addrinfo* rp = results; rp != nullptr; rp = rp->ai_next) {
    fd = ::socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (fd < 0) {
      continue;
    }

#ifdef SO_NOSIGPIPE
    int no_sigpipe = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &no_sigpipe, sizeof(no_sigpipe));
#endif
    timeval tv{};
    tv.tv_sec = timeout_sec;
    ::setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    if (::connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) {
      break;
    }
    CloseFd(fd);
  }
  ::freeaddrinfo(results);

  if (fd < 0) {
    throw std::runtime_error("Failed to connect to " + host + ":" + port_str);
  }
  return fd;
}

inline bool SendLine(int fd, const std::string& line) {
  const std::string payload = line + "\n";
  std::size_t sent = 0;
  while (sent < payload.size()) {
#ifdef MSG_NOSIGNAL
    const ssize_t n = ::send(fd, payload.data() + sent, payload.size() - sent, MSG_NOSIGNAL);
#else
    const ssize_t n = ::send(fd, payload.data() + sent, payload.size() - sent, 0);
#endif
    if (n <= 0) {
      return false;
    }
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

inline bool RecvLine(int fd, std::string& out_line, int timeout_ms = 2000) {
  out_line.clear();
  pollfd pfd{};
  pfd.fd = fd;
  pfd.events = POLLIN;

  while (true) {
    const int ready = ::poll(&pfd, 1, timeout_ms);
    if (ready <= 0) {
      return false;
    }
    char ch = '\0';
    const ssize_t n = ::recv(fd, &ch, 1, 0);
    if (n <= 0) {
      return false;
    }
    if (ch == '\n') {
      if (!out_line.empty() && out_line.back() == '\r') {
        out_line.pop_back();
      }
      return true;
    }
    out_line.push_back(ch);
  }
}

inline bool RecvLineInterruptible(int fd,
                                  std::string& out_line,
                                  const volatile std::sig_atomic_t& running) {
  out_line.clear();
  pollfd pfd{};
  pfd.fd = fd;
  pfd.events = POLLIN;

  while (running) {
    const int ready = ::poll(&pfd, 1, 20);
    if (ready < 0) {
      return false;
    }
    if (ready == 0) {
      continue;
    }
    char ch = '\0';
    const ssize_t n = ::recv(fd, &ch, 1, 0);
    if (n <= 0) {
      return false;
    }
    if (ch == '\n') {
      if (!out_line.empty() && out_line.back() == '\r') {
        out_line.pop_back();
      }
      return true;
    }
    out_line.push_back(ch);
  }
  return false;
}

}  // namespace multiprocess_demo
