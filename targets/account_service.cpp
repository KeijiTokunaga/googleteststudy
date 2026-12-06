#include "tcp_utils.h"

#include <csignal>
#include <cstdint>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>

// 常駐サービス: account_service (GoogleTest 非依存)
// - listen_port (既定 9004): 口座の作成・入金・出金・送金・凍結を TCP で受け付ける
namespace {

constexpr std::uint16_t kDefaultListenPort = 9004;

volatile std::sig_atomic_t g_running = 1;

void HandleSignal(int /*sig*/) {
  g_running = 0;
}

struct AccountState {
  int balance = 0;
  bool frozen = false;
};

struct ServiceConfig {
  std::uint16_t listen_port = kDefaultListenPort;
  bool bind_any = false;
};

ServiceConfig ParseArgs(int argc, char** argv) {
  ServiceConfig cfg;
  cfg.listen_port = vts_common::EnvOrDefaultPort("ACCOUNT_LISTEN_PORT", kDefaultListenPort);
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--listen-port" && i + 1 < argc) {
      cfg.listen_port = static_cast<std::uint16_t>(std::stoi(argv[++i]));
    } else if (arg == "--bind-any") {
      cfg.bind_any = true;
    }
  }
  return cfg;
}

std::string HandleCommand(const std::string& line, std::map<std::string, AccountState>& accounts) {
  std::istringstream iss(line);
  std::string cmd;
  if (!(iss >> cmd)) {
    return "ERR EMPTY_COMMAND";
  }

  if (cmd == "PING") {
    return "PONG";
  }
  if (cmd == "RESET") {
    accounts.clear();
    return "OK";
  }
  if (cmd == "CREATE") {
    std::string owner;
    int balance = 0;
    if (!(iss >> owner >> balance) || owner.empty() || balance < 0) {
      return "ERR INVALID_ARGUMENTS";
    }
    if (accounts.count(owner) > 0) {
      return "ERR ALREADY_EXISTS";
    }
    accounts[owner] = AccountState{balance, false};
    return "OK";
  }
  if (cmd == "DEPOSIT") {
    std::string owner;
    int amount = 0;
    if (!(iss >> owner >> amount) || amount <= 0) {
      return "ERR INVALID_ARGUMENTS";
    }
    auto it = accounts.find(owner);
    if (it == accounts.end()) {
      return "ERR NOT_FOUND";
    }
    if (it->second.frozen) {
      return "ERR ACCOUNT_FROZEN";
    }
    it->second.balance += amount;
    return "OK " + std::to_string(it->second.balance);
  }
  if (cmd == "WITHDRAW") {
    std::string owner;
    int amount = 0;
    if (!(iss >> owner >> amount) || amount <= 0) {
      return "ERR INVALID_ARGUMENTS";
    }
    auto it = accounts.find(owner);
    if (it == accounts.end()) {
      return "ERR NOT_FOUND";
    }
    if (it->second.frozen) {
      return "ERR ACCOUNT_FROZEN";
    }
    if (it->second.balance < amount) {
      return "ERR INSUFFICIENT_FUNDS";
    }
    it->second.balance -= amount;
    return "OK " + std::to_string(it->second.balance);
  }
  if (cmd == "TRANSFER") {
    std::string from, to;
    int amount = 0;
    if (!(iss >> from >> to >> amount) || amount <= 0 || from == to) {
      return "ERR INVALID_ARGUMENTS";
    }
    auto it_from = accounts.find(from);
    auto it_to = accounts.find(to);
    if (it_from == accounts.end() || it_to == accounts.end()) {
      return "ERR NOT_FOUND";
    }
    if (it_from->second.frozen || it_to->second.frozen) {
      return "ERR ACCOUNT_FROZEN";
    }
    if (it_from->second.balance < amount) {
      return "ERR INSUFFICIENT_FUNDS";
    }
    it_from->second.balance -= amount;
    it_to->second.balance += amount;
    return "OK";
  }
  if (cmd == "FREEZE" || cmd == "UNFREEZE") {
    std::string owner;
    if (!(iss >> owner)) {
      return "ERR INVALID_ARGUMENTS";
    }
    auto it = accounts.find(owner);
    if (it == accounts.end()) {
      return "ERR NOT_FOUND";
    }
    it->second.frozen = (cmd == "FREEZE");
    return "OK";
  }
  if (cmd == "BALANCE") {
    std::string owner;
    if (!(iss >> owner)) {
      return "ERR INVALID_ARGUMENTS";
    }
    auto it = accounts.find(owner);
    if (it == accounts.end()) {
      return "ERR NOT_FOUND";
    }
    return "BALANCE " + std::to_string(it->second.balance);
  }

  return "ERR UNKNOWN_COMMAND";
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGTERM, HandleSignal);
  std::signal(SIGINT, HandleSignal);

  const ServiceConfig cfg = ParseArgs(argc, argv);
  auto server = vts_common::CreateTcpServer(cfg.listen_port, cfg.bind_any);

  std::cout << "account_service listening: port=" << server.port << '\n' << std::flush;

  std::map<std::string, AccountState> accounts;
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
      const std::string reply = HandleCommand(line, accounts);
      vts_common::SendLine(client_fd, reply);
    }

    vts_common::CloseFd(client_fd);
  }

  vts_common::CloseFd(server.fd);
  return 0;
}
