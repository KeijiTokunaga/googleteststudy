#include "tcp_utils.h"

#include <csignal>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string>

// 常駐サービス (プロセス3): mock_driver_app
// - driver_port  (既定 9002): target_app_proc からのドライバ要求を待ち受ける
// - control_port (既定 9003): VTS からの状態制御 (RESET / SET_MODE / SET_REPORT_TARGET) を受ける
namespace {

constexpr std::uint16_t kDefaultDriverPort = 9002;
constexpr std::uint16_t kDefaultControlPort = 9003;

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int /*sig*/) {
  g_running = 0;
}

std::uint16_t EnvOrDefaultPort(const char* name, std::uint16_t fallback) {
  const char* val = std::getenv(name);
  if (val == nullptr || *val == '\0') {
    return fallback;
  }
  return static_cast<std::uint16_t>(std::stoi(val));
}

struct ServiceConfig {
  std::uint16_t driver_port = kDefaultDriverPort;
  std::uint16_t control_port = kDefaultControlPort;
  bool bind_any = false;
};

ServiceConfig ParseArgs(int argc, char** argv) {
  ServiceConfig cfg;
  cfg.driver_port = EnvOrDefaultPort("MOCK_DRIVER_PORT", kDefaultDriverPort);
  cfg.control_port = EnvOrDefaultPort("MOCK_CONTROL_PORT", kDefaultControlPort);

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--driver-port" && i + 1 < argc) {
      cfg.driver_port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    } else if (arg == "--control-port" && i + 1 < argc) {
      cfg.control_port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    } else if (arg == "--bind-any") {
      cfg.bind_any = true;
    }
  }
  return cfg;
}

struct MockState {
  std::string driver_mode = "ok";
  std::string report_host = "127.0.0.1";
  std::uint16_t report_port = 0;
};

std::string HandleControlCommand(const std::string& cmd, MockState& state) {
  if (cmd == "PING") {
    return "PONG";
  }
  if (cmd == "RESET") {
    state.driver_mode = "ok";
    state.report_port = 0;
    return "OK";
  }
  if (cmd == "SET_MODE ok" || cmd == "SET_MODE fail") {
    state.driver_mode = cmd.substr(9);
    return "OK";
  }
  constexpr const char* kReportPrefix = "SET_REPORT_PORT ";
  if (cmd.rfind(kReportPrefix, 0) == 0) {
    state.report_port = static_cast<std::uint16_t>(std::stoi(cmd.substr(16)));
    return "OK";
  }
  constexpr const char* kReportTargetPrefix = "SET_REPORT_TARGET ";
  if (cmd.rfind(kReportTargetPrefix, 0) == 0) {
    const std::string rest = cmd.substr(18);
    const std::size_t space_pos = rest.find(' ');
    if (space_pos == std::string::npos) {
      return "ERR INVALID_CONTROL";
    }
    state.report_host = rest.substr(0, space_pos);
    state.report_port = static_cast<std::uint16_t>(std::stoi(rest.substr(space_pos + 1)));
    return "OK";
  }
  return "ERR UNKNOWN_CONTROL";
}

void HandleDriverConnection(int client_fd, const MockState& state) {
  std::string cmd;
  while (multiprocess_demo::RecvLineInterruptible(client_fd, cmd, g_running)) {
    // 検証用ソケットが登録されていれば、受け取ったコマンドを VTS へ報告する
    if (state.report_port != 0) {
      try {
        int report_fd = multiprocess_demo::ConnectTcp(state.report_host, state.report_port, 1);
        multiprocess_demo::SendLine(report_fd, cmd);
        multiprocess_demo::CloseFd(report_fd);
      } catch (const std::exception&) {
        // 報告先が閉じている場合は処理を継続する
      }
    }

    if (state.driver_mode == "fail") {
      multiprocess_demo::SendLine(client_fd, "ERR");
    } else {
      multiprocess_demo::SendLine(client_fd, "OK");
    }
  }
}

void HandleControlConnection(int client_fd, MockState& state) {
  std::string cmd;
  while (multiprocess_demo::RecvLineInterruptible(client_fd, cmd, g_running)) {
    const std::string reply = HandleControlCommand(cmd, state);
    multiprocess_demo::SendLine(client_fd, reply);
  }
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGTERM, HandleSignal);
  std::signal(SIGINT, HandleSignal);

  const ServiceConfig cfg = ParseArgs(argc, argv);
  auto driver_server = multiprocess_demo::CreateLoopbackServer(cfg.driver_port, cfg.bind_any);
  auto control_server = multiprocess_demo::CreateLoopbackServer(cfg.control_port, cfg.bind_any);

  std::cout << "mock_driver_app listening: driver_port=" << driver_server.port
            << " control_port=" << control_server.port << '\n'
            << std::flush;

  MockState state;
  while (g_running) {
    pollfd pfds[2]{};
    pfds[0].fd = control_server.fd;
    pfds[0].events = POLLIN;
    pfds[1].fd = driver_server.fd;
    pfds[1].events = POLLIN;

    if (::poll(pfds, 2, 20) <= 0) {
      continue;
    }

    if (pfds[0].revents & POLLIN) {
      int ctrl_fd = ::accept(control_server.fd, nullptr, nullptr);
      if (ctrl_fd >= 0) {
        HandleControlConnection(ctrl_fd, state);
        multiprocess_demo::CloseFd(ctrl_fd);
      }
    }

    if (pfds[1].revents & POLLIN) {
      int drv_fd = ::accept(driver_server.fd, nullptr, nullptr);
      if (drv_fd >= 0) {
        HandleDriverConnection(drv_fd, state);
        multiprocess_demo::CloseFd(drv_fd);
      }
    }
  }

  multiprocess_demo::CloseFd(control_server.fd);
  multiprocess_demo::CloseFd(driver_server.fd);
  return 0;
}
