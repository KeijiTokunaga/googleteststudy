#include <gtest/gtest.h>

#include <poll.h>

#include <cstdint>
#include <string>

#include "tcp_utils.h"

namespace {

using vts_common::BoundSocket;
using vts_common::CloseFd;
using vts_common::CreateTcpServer;
using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RecvLine;
using vts_common::RequestLine;

// ============================================================================
// Exercise 1 解答例
// ============================================================================
TEST(Exercise1SolutionBridgeBasicsTest, VerifiesBasicResponses) {
  const std::string host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);

  EXPECT_EQ(RequestLine(host, port, "PING"), "PONG");
  EXPECT_EQ(RequestLine(host, port, "SET_SPEED:400"), "OK SET_SPEED 400");
  EXPECT_EQ(RequestLine(host, port, "SET_SPEED:-5"), "ERR INVALID_COMMAND");
}

// ============================================================================
// Exercise 2 解答例
// ============================================================================
class Exercise2SolutionBridgeFixtureTest : public ::testing::Test {
 protected:
  void SetUp() override {
    bridge_host_ = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
    bridge_port_ = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
    ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);

    ASSERT_EQ(RequestLine(ctrl_host_, ctrl_port_, "RESET"), "OK");
    ASSERT_EQ(RequestLine(bridge_host_, bridge_port_, "RESET"), "OK");
  }

  std::string SendBridge(const std::string& cmd) const {
    return RequestLine(bridge_host_, bridge_port_, cmd);
  }

  std::string bridge_host_;
  std::uint16_t bridge_port_ = 9001;
  std::string ctrl_host_;
  std::uint16_t ctrl_port_ = 9003;
};

TEST_F(Exercise2SolutionBridgeFixtureTest, StartsAtZeroSpeed) {
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 0");
}

TEST_F(Exercise2SolutionBridgeFixtureTest, UpdatesSpeedTo1800) {
  EXPECT_EQ(SendBridge("SET_SPEED:1800"), "OK SET_SPEED 1800");
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 1800");
}

// ============================================================================
// Exercise 3 解答例
// ============================================================================
class Exercise3SolutionValidSpeedsTest : public ::testing::TestWithParam<int> {};

TEST_P(Exercise3SolutionValidSpeedsTest, AcceptsValidSpeeds) {
  const std::string host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  const std::string speed = std::to_string(GetParam());

  EXPECT_EQ(RequestLine(host, port, "SET_SPEED:" + speed), "OK SET_SPEED " + speed);
}

INSTANTIATE_TEST_SUITE_P(
    ValidSpeeds,
    Exercise3SolutionValidSpeedsTest,
    ::testing::Values(0, 500, 1500, 3000));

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
  ASSERT_EQ(RequestLine(bridge_host, bridge_port, "RESET"), "OK");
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
