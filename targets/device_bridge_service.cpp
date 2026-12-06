#include "tcp_utils.h"

#include <csignal>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

// 常駐サービス (テスト対象): device_bridge_service
// - listen_port (既定 9001): 上位 (VTS) からの要求を待ち受ける
// - driver_host:driver_port (既定 127.0.0.1:9002): 下位ドライバへ要求を転送する
namespace {

constexpr std::uint16_t kDefaultListenPort = 9001;
constexpr std::uint16_t kDefaultDriverPort = 9002;
constexpr int kMinSpeed = 0;
constexpr int kMaxSpeed = 3000;

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int /*sig*/) {
  g_running = 0;
}

struct ServiceConfig {
  std::uint16_t listen_port = kDefaultListenPort;
  std::string driver_host = "127.0.0.1";
  std::uint16_t driver_port = kDefaultDriverPort;
  bool bind_any = false;
};

ServiceConfig ParseArgs(int argc, char** argv) {
  ServiceConfig cfg;
  cfg.listen_port = vts_common::EnvOrDefaultPort("BRIDGE_LISTEN_PORT", kDefaultListenPort);
  cfg.driver_host = vts_common::EnvOrDefault("BRIDGE_DRIVER_HOST", "127.0.0.1");
  cfg.driver_port = vts_common::EnvOrDefaultPort("BRIDGE_DRIVER_PORT", kDefaultDriverPort);

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--listen-port" && i + 1 < argc) {
      cfg.listen_port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    } else if (arg == "--driver-host" && i + 1 < argc) {
      cfg.driver_host = argv[++i];
    } else if (arg == "--driver-port" && i + 1 < argc) {
      cfg.driver_port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    } else if (arg == "--bind-any") {
      cfg.bind_any = true;
    }
  }
  return cfg;
}

std::string ForwardToDriver(const ServiceConfig& cfg, const std::string& driver_cmd) {
  int driver_fd = vts_common::ConnectTcp(cfg.driver_host, cfg.driver_port, 2);
  vts_common::SendLine(driver_fd, driver_cmd);
  std::string driver_reply;
  const bool got_reply = vts_common::RecvLine(driver_fd, driver_reply, 2000);
  vts_common::CloseFd(driver_fd);
  return got_reply ? driver_reply : "ERR";
}

std::string ProcessCommand(const std::string& line,
                           const ServiceConfig& cfg,
                           int& current_speed) {
  if (line == "PING") {
    return "PONG";
  }
  if (line == "RESET") {
    current_speed = 0;
    return "OK";
  }
  if (line == "GET_SPEED") {
    return "SPEED " + std::to_string(current_speed);
  }
  if (line == "GET_STATUS") {
    const std::string reply = ForwardToDriver(cfg, "READ_STATUS");
    if (reply.rfind("STATUS ", 0) == 0) {
      return reply;
    }
    return "ERR DRIVER_FAILED";
  }

  constexpr const char* kPrefix = "SET_SPEED:";
  const std::size_t prefix_len = std::strlen(kPrefix);
  if (line.rfind(kPrefix, 0) != 0) {
    return "ERR INVALID_COMMAND";
  }

  const std::string raw = line.substr(prefix_len);
  if (raw.empty()) {
    return "ERR INVALID_COMMAND";
  }

  int speed = 0;
  try {
    std::size_t parsed = 0;
    speed = std::stoi(raw, &parsed);
    if (parsed != raw.size() || speed < kMinSpeed || speed > kMaxSpeed) {
      return "ERR INVALID_COMMAND";
    }
  } catch (const std::exception&) {
    return "ERR INVALID_COMMAND";
  }

  if (ForwardToDriver(cfg, "EXEC SET_SPEED " + std::to_string(speed)) != "OK") {
    return "ERR DRIVER_FAILED";
  }
  current_speed = speed;
  return "OK SET_SPEED " + std::to_string(speed);
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGTERM, HandleSignal);
  std::signal(SIGINT, HandleSignal);

  const ServiceConfig cfg = ParseArgs(argc, argv);
  auto server = vts_common::CreateTcpServer(cfg.listen_port, cfg.bind_any);

  std::cout << "device_bridge_service listening: port=" << server.port
            << " driver=" << cfg.driver_host << ":" << cfg.driver_port << '\n'
            << std::flush;

  int current_speed = 0;
  while (g_running) {
    pollfd pfd{};
    pfd.fd = server.fd;
    pfd.events = POLLIN;
    if (::poll(&pfd, 1, 20) <= 0) {
      continue;
    }

    int client_fd = ::accept(server.fd, nullptr, nullptr);
    if (client_fd < 0) {
      continue;
    }

    std::string line;
    while (vts_common::RecvLineInterruptible(client_fd, line, g_running)) {
      const std::string reply = ProcessCommand(line, cfg, current_speed);
      vts_common::SendLine(client_fd, reply);
    }

    vts_common::CloseFd(client_fd);
  }

  vts_common::CloseFd(server.fd);
  return 0;
}
