#include <gtest/gtest.h>

#include <poll.h>

#include <cstdint>
#include <string>

#include "cli_utils.h"
#include "tcp_utils.h"

namespace {

using vts_common::BoundSocket;
using vts_common::CliResult;
using vts_common::CloseFd;
using vts_common::CreateTcpServer;
using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RecvLine;
using vts_common::RequestLine;
using vts_common::RunCliBinary;

// ============================================================================
// Exercise 1 解答例
// ============================================================================
TEST(Exercise1SolutionVtsTest, VerifiesCalcCliBehavior) {
  const CliResult area_res = RunCliBinary(CALC_CLI_BIN, {"circle_area", "3"});
  ASSERT_EQ(area_res.exit_code, 0);
  EXPECT_NEAR(std::stod(area_res.stdout_text), 28.27433, 1e-4);

  const CliResult div_zero = RunCliBinary(CALC_CLI_BIN, {"divide", "5", "0"});
  EXPECT_NE(div_zero.exit_code, 0);
}

// ============================================================================
// Exercise 2 解答例
// ============================================================================
class Exercise2SolutionAccountServiceTest : public ::testing::Test {
 protected:
  void SetUp() override {
    host_ = EnvOrDefault("VTS_ACCOUNT_HOST", "127.0.0.1");
    port_ = EnvOrDefaultPort("VTS_ACCOUNT_PORT", 9004);
    ASSERT_EQ(RequestLine(host_, port_, "RESET"), "OK");
    ASSERT_EQ(RequestLine(host_, port_, "CREATE Sender 1000"), "OK");
    ASSERT_EQ(RequestLine(host_, port_, "CREATE Receiver 200"), "OK");
  }

  void TearDown() override {
    try {
      RequestLine(host_, port_, "RESET");
    } catch (...) {
    }
  }

  std::string Send(const std::string& cmd) const {
    return RequestLine(host_, port_, cmd);
  }

  std::string host_;
  std::uint16_t port_ = 9004;
};

TEST_F(Exercise2SolutionAccountServiceTest, RejectsSelfTransfer) {
  EXPECT_EQ(Send("TRANSFER Sender Sender 100"), "ERR INVALID_ARGUMENTS");
  EXPECT_EQ(Send("BALANCE Sender"), "BALANCE 1000");
}

TEST_F(Exercise2SolutionAccountServiceTest, DoesNotDeductWhenDestinationIsFrozen) {
  EXPECT_EQ(Send("FREEZE Receiver"), "OK");
  EXPECT_EQ(Send("TRANSFER Sender Receiver 300"), "ERR ACCOUNT_FROZEN");
  EXPECT_EQ(Send("BALANCE Sender"), "BALANCE 1000");
  EXPECT_EQ(Send("BALANCE Receiver"), "BALANCE 200");
}

// ============================================================================
// Exercise 3 解答例
// ============================================================================
class Exercise3SolutionStrongPasswordVtsTest : public ::testing::TestWithParam<std::string> {};

TEST_P(Exercise3SolutionStrongPasswordVtsTest, AcceptsStrongPassword) {
  const CliResult res = RunCliBinary(CALC_CLI_BIN, {"strong_password", GetParam()});
  ASSERT_EQ(res.exit_code, 0);
  EXPECT_EQ(res.stdout_text, "STRONG");
}

INSTANTIATE_TEST_SUITE_P(
    ValidPasswords,
    Exercise3SolutionStrongPasswordVtsTest,
    ::testing::Values("Abcdef12", "Passw0rd!", "Z9aBcDeF", "LongSecure2026"));

// ============================================================================
// Exercise 4 解答例
// ============================================================================
TEST(Exercise4SolutionServiceMockVtsTest, CapturesDriverReportFromBridgeService) {
  const std::string bridge_host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto bridge_port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  const std::string ctrl_host = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
  const auto ctrl_port = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);
  const std::string report_host = EnvOrDefault("VTS_REPORT_HOST", "127.0.0.1");

  BoundSocket report_server = CreateTcpServer(0, report_host != "127.0.0.1");
  ASSERT_EQ(RequestLine(ctrl_host, ctrl_port, "RESET"), "OK");
  ASSERT_EQ(
      RequestLine(ctrl_host, ctrl_port,
                  "SET_REPORT_TARGET " + report_host + " " + std::to_string(report_server.port)),
      "OK");

  EXPECT_EQ(RequestLine(bridge_host, bridge_port, "SET_SPEED:2400"), "OK SET_SPEED 2400");

  pollfd pfd{};
  pfd.fd = report_server.fd;
  pfd.events = POLLIN;
  ASSERT_GT(::poll(&pfd, 1, 2000), 0);

  int report_fd = ::accept(report_server.fd, nullptr, nullptr);
  ASSERT_GE(report_fd, 0);
  std::string reported;
  ASSERT_TRUE(RecvLine(report_fd, reported, 2000));
  CloseFd(report_fd);
  CloseFd(report_server.fd);

  EXPECT_EQ(reported, "EXEC SET_SPEED 2400");
  RequestLine(ctrl_host, ctrl_port, "RESET");
}

}  // namespace
