#include "tcp_utils.h"

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <string>

// 常駐サービス (プロセス2): target_app_proc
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

std::string EnvOrDefault(const char* name, const std::string& fallback) {
  const char* val = std::getenv(name);
  return (val != nullptr && *val != '\0') ? std::string(val) : fallback;
}

std::uint16_t EnvOrDefaultPort(const char* name, std::uint16_t fallback) {
  const char* val = std::getenv(name);
  if (val == nullptr || *val == '\0') {
    return fallback;
  }
  return static_cast<std::uint16_t>(std::stoi(val));
}

struct ServiceConfig {
  std::uint16_t listen_port = kDefaultListenPort;
  std::string driver_host = "127.0.0.1";
  std::uint16_t driver_port = kDefaultDriverPort;
  bool bind_any = false;
};

ServiceConfig ParseArgs(int argc, char** argv) {
  ServiceConfig cfg;
  cfg.listen_port = EnvOrDefaultPort("TARGET_LISTEN_PORT", kDefaultListenPort);
  cfg.driver_host = EnvOrDefault("TARGET_DRIVER_HOST", "127.0.0.1");
  cfg.driver_port = EnvOrDefaultPort("TARGET_DRIVER_PORT", kDefaultDriverPort);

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

std::string ProcessCommand(const std::string& line, const ServiceConfig& cfg) {
  if (line == "PING") {
    return "PONG";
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

  int driver_fd = multiprocess_demo::ConnectTcp(cfg.driver_host, cfg.driver_port, 2);
  multiprocess_demo::SendLine(driver_fd, "EXEC SET_SPEED " + std::to_string(speed));
  std::string driver_reply;
  const bool got_reply = multiprocess_demo::RecvLine(driver_fd, driver_reply, 2000);
  multiprocess_demo::CloseFd(driver_fd);

  if (!got_reply || driver_reply != "OK") {
    return "ERR DRIVER_FAILED";
  }
  return "OK SET_SPEED " + std::to_string(speed);
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGTERM, HandleSignal);
  std::signal(SIGINT, HandleSignal);

  const ServiceConfig cfg = ParseArgs(argc, argv);
  auto server = multiprocess_demo::CreateLoopbackServer(cfg.listen_port, cfg.bind_any);

  std::cout << "target_app_proc listening: port=" << server.port
            << " driver=" << cfg.driver_host << ":" << cfg.driver_port << '\n'
            << std::flush;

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
    while (multiprocess_demo::RecvLineInterruptible(client_fd, line, g_running)) {
      const std::string reply = ProcessCommand(line, cfg);
      multiprocess_demo::SendLine(client_fd, reply);
    }

    multiprocess_demo::CloseFd(client_fd);
  }

  multiprocess_demo::CloseFd(server.fd);
  return 0;
}
