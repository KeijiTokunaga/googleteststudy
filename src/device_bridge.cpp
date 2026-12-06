#include "device_bridge.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <stdexcept>
#include <string>

namespace tutorial {

namespace {

constexpr int kMinSpeed = 0;
constexpr int kMaxSpeed = 3000;
constexpr int kPollTimeoutMs = 20;

void CloseFdIfOpen(int& fd) {
  if (fd >= 0) {
    ::close(fd);
    fd = -1;
  }
}

bool SendAll(int fd, const std::string& data) {
  std::size_t sent = 0;
  while (sent < data.size()) {
#ifdef MSG_NOSIGNAL
    const ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, MSG_NOSIGNAL);
#else
    const ssize_t n = ::send(fd, data.data() + sent, data.size() - sent, 0);
#endif
    if (n <= 0) {
      return false;
    }
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

}  // namespace

SocketDeviceBridge::SocketDeviceBridge(DeviceDriver& driver) : driver_(driver) {}

SocketDeviceBridge::~SocketDeviceBridge() {
  Stop();
}

std::uint16_t SocketDeviceBridge::Start(std::uint16_t port) {
  if (running_.load()) {
    throw std::logic_error("SocketDeviceBridge is already running");
  }

  listen_fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd_ < 0) {
    throw std::runtime_error("Failed to create socket");
  }

  int reuse = 1;
  ::setsockopt(listen_fd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  addr.sin_port = htons(port);

  if (::bind(listen_fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
    CloseFdIfOpen(listen_fd_);
    throw std::runtime_error("Failed to bind socket");
  }

  if (::listen(listen_fd_, 8) < 0) {
    CloseFdIfOpen(listen_fd_);
    throw std::runtime_error("Failed to listen on socket");
  }

  sockaddr_in bound_addr{};
  socklen_t len = sizeof(bound_addr);
  if (::getsockname(listen_fd_, reinterpret_cast<sockaddr*>(&bound_addr), &len) < 0) {
    CloseFdIfOpen(listen_fd_);
    throw std::runtime_error("Failed to read bound port");
  }

  running_.store(true);
  worker_ = std::thread(&SocketDeviceBridge::RunServerLoop, this);
  return ntohs(bound_addr.sin_port);
}

void SocketDeviceBridge::Stop() {
  if (!running_.exchange(false)) {
    CloseFdIfOpen(listen_fd_);
    return;
  }

  if (listen_fd_ >= 0) {
    ::shutdown(listen_fd_, SHUT_RDWR);
  }
  if (worker_.joinable()) {
    worker_.join();
  }
  CloseFdIfOpen(listen_fd_);
}

void SocketDeviceBridge::RunServerLoop() {
  while (running_.load()) {
    pollfd pfd{};
    pfd.fd = listen_fd_;
    pfd.events = POLLIN;

    const int ready = ::poll(&pfd, 1, kPollTimeoutMs);
    if (ready <= 0) {
      continue;
    }

    int client_fd = ::accept(listen_fd_, nullptr, nullptr);
    if (client_fd < 0) {
      continue;
    }

#ifdef SO_NOSIGPIPE
    int no_sigpipe = 1;
    ::setsockopt(client_fd, SOL_SOCKET, SO_NOSIGPIPE, &no_sigpipe, sizeof(no_sigpipe));
#endif

    std::string buffer;
    char chunk[256];
    while (running_.load()) {
      pollfd client_pfd{};
      client_pfd.fd = client_fd;
      client_pfd.events = POLLIN;
      const int c_ready = ::poll(&client_pfd, 1, kPollTimeoutMs);
      if (c_ready < 0) {
        break;
      }
      if (c_ready == 0) {
        continue;
      }

      const ssize_t n = ::recv(client_fd, chunk, sizeof(chunk), 0);
      if (n <= 0) {
        break;
      }
      buffer.append(chunk, static_cast<std::size_t>(n));

      std::size_t newline_pos = std::string::npos;
      while ((newline_pos = buffer.find('\n')) != std::string::npos) {
        std::string line = buffer.substr(0, newline_pos);
        buffer.erase(0, newline_pos + 1);
        if (!line.empty() && line.back() == '\r') {
          line.pop_back();
        }
        const std::string reply = HandleLine(line) + "\n";
        SendAll(client_fd, reply);
      }
    }

    CloseFdIfOpen(client_fd);
  }
}

std::string SocketDeviceBridge::HandleLine(const std::string& line) {
  if (line == "GET_STATUS") {
    const int status = driver_.ReadStatus();
    return "STATUS " + std::to_string(status);
  }

  constexpr const char* kPrefix = "SET_SPEED:";
  const std::size_t prefix_len = std::strlen(kPrefix);
  if (line.rfind(kPrefix, 0) == 0) {
    const std::string raw_value = line.substr(prefix_len);
    if (raw_value.empty()) {
      return "ERR INVALID_COMMAND";
    }
    try {
      std::size_t parsed_chars = 0;
      const int speed = std::stoi(raw_value, &parsed_chars);
      if (parsed_chars != raw_value.size() || speed < kMinSpeed || speed > kMaxSpeed) {
        return "ERR INVALID_COMMAND";
      }
      const bool ok = driver_.Execute(DriverCommand{"SET_SPEED", speed});
      return ok ? ("OK SET_SPEED " + std::to_string(speed)) : "ERR DRIVER_FAILED";
    } catch (const std::exception&) {
      return "ERR INVALID_COMMAND";
    }
  }

  return "ERR INVALID_COMMAND";
}

}  // namespace tutorial
