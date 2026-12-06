#include "tcp_utils.h"

#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>

// 常駐モックサービス: mock_driver_service
// - driver_port  (既定 9002): device_bridge_service からのドライバ要求を待ち受ける
// - control_port (既定 9003): VTS からの状態制御 (RESET / SET_MODE / SET_STATUS / SET_REPORT_TARGET)
namespace {

constexpr std::uint16_t kDefaultDriverPort = 9002;
constexpr std::uint16_t kDefaultControlPort = 9003;

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int /*sig*/) {
  g_running = 0;
}

struct ServiceConfig {
  std::uint16_t driver_port = kDefaultDriverPort;
  std::uint16_t control_port = kDefaultControlPort;
  bool bind_any = false;
};

ServiceConfig ParseArgs(int argc, char** argv) {
  ServiceConfig cfg;
  cfg.driver_port = vts_common::EnvOrDefaultPort("MOCK_DRIVER_PORT", kDefaultDriverPort);
  cfg.control_port = vts_common::EnvOrDefaultPort("MOCK_CONTROL_PORT", kDefaultControlPort);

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
  int status_value = 0;
  std::string report_host = "127.0.0.1";
  std::uint16_t report_port = 0;
};

std::string HandleControlCommand(const std::string& cmd, MockState& state) {
  if (cmd == "PING") {
    return "PONG";
  }
  if (cmd == "RESET") {
    state.driver_mode = "ok";
    state.status_value = 0;
    state.report_port = 0;
    return "OK";
  }
  if (cmd == "SET_MODE ok" || cmd == "SET_MODE fail") {
    state.driver_mode = cmd.substr(9);
    return "OK";
  }
  constexpr const char* kStatusPrefix = "SET_STATUS ";
  if (cmd.rfind(kStatusPrefix, 0) == 0) {
    state.status_value = std::stoi(cmd.substr(11));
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
  while (vts_common::RecvLineInterruptible(client_fd, cmd, g_running)) {
    if (state.report_port != 0) {
      try {
        int report_fd = vts_common::ConnectTcp(state.report_host, state.report_port, 1);
        vts_common::SendLine(report_fd, cmd);
        vts_common::CloseFd(report_fd);
      } catch (const std::exception&) {
      }
    }

    if (state.driver_mode == "fail") {
      vts_common::SendLine(client_fd, "ERR");
    } else if (cmd == "READ_STATUS") {
      vts_common::SendLine(client_fd, "STATUS " + std::to_string(state.status_value));
    } else {
      vts_common::SendLine(client_fd, "OK");
    }
  }
}

void HandleControlConnection(int client_fd, MockState& state) {
  std::string cmd;
  while (vts_common::RecvLineInterruptible(client_fd, cmd, g_running)) {
    const std::string reply = HandleControlCommand(cmd, state);
    vts_common::SendLine(client_fd, reply);
  }
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGTERM, HandleSignal);
  std::signal(SIGINT, HandleSignal);

  const ServiceConfig cfg = ParseArgs(argc, argv);
  auto driver_server = vts_common::CreateTcpServer(cfg.driver_port, cfg.bind_any);
  auto control_server = vts_common::CreateTcpServer(cfg.control_port, cfg.bind_any);

  std::cout << "mock_driver_service listening: driver_port=" << driver_server.port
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
        vts_common::CloseFd(ctrl_fd);
      }
    }

    if (pfds[1].revents & POLLIN) {
      int drv_fd = ::accept(driver_server.fd, nullptr, nullptr);
      if (drv_fd >= 0) {
        HandleDriverConnection(drv_fd, state);
        vts_common::CloseFd(drv_fd);
      }
    }
  }

  vts_common::CloseFd(control_server.fd);
  vts_common::CloseFd(driver_server.fd);
  return 0;
}
