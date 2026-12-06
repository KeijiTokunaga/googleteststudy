#include <gtest/gtest.h>

#include <poll.h>

#include <cstdint>
#include <stdexcept>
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
// Lesson 4: 3者連携テスト (VTS -> device_bridge_service -> mock_driver_service -> 検証用ソケット)
// ============================================================================
class ServiceMockVtsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    bridge_host_ = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
    bridge_port_ = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
    driver_ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    driver_ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);
    report_host_ = EnvOrDefault("VTS_REPORT_HOST", "127.0.0.1");
    const bool bind_any = (report_host_ != "127.0.0.1");

    // 1. VTS 側で「検証用ソケット」を開いて待機開始
    report_server_ = CreateTcpServer(0, bind_any);

    // 2. 常駐サービスの初期化と報告先の登録
    ASSERT_EQ(SendDriverControl("RESET"), "OK")
        << "mock_driver_service (" << driver_ctrl_host_ << ":" << driver_ctrl_port_
        << ") に接続できません。先にサービスを起動してください。";
    ASSERT_EQ(SendCommandToBridge("RESET"), "OK");
    ASSERT_EQ(
        SendDriverControl("SET_REPORT_TARGET " + report_host_ + " " +
                          std::to_string(report_server_.port)),
        "OK");
  }

  void TearDown() override {
    try {
      SendDriverControl("RESET");
      SendCommandToBridge("RESET");
    } catch (const std::exception&) {
    }
    CloseFd(report_server_.fd);
  }

  std::string SendDriverControl(const std::string& command) const {
    return RequestLine(driver_ctrl_host_, driver_ctrl_port_, command);
  }

  std::string SendCommandToBridge(const std::string& command) const {
    return RequestLine(bridge_host_, bridge_port_, command);
  }

  bool WaitForDriverReport(std::string& out_report, int timeout_ms = 2000) const {
    pollfd pfd{};
    pfd.fd = report_server_.fd;
    pfd.events = POLLIN;
    if (::poll(&pfd, 1, timeout_ms) <= 0) {
      return false;
    }

    int report_fd = ::accept(report_server_.fd, nullptr, nullptr);
    if (report_fd < 0) {
      return false;
    }
    const bool ok = RecvLine(report_fd, out_report, timeout_ms);
    CloseFd(report_fd);
    return ok;
  }

  std::string bridge_host_;
  std::uint16_t bridge_port_ = 9001;
  std::string driver_ctrl_host_;
  std::uint16_t driver_ctrl_port_ = 9003;
  std::string report_host_;
  BoundSocket report_server_;
};

// 1. 正常系: VTS -> device_bridge_service -> mock_driver_service -> 検証用ソケット報告
TEST_F(ServiceMockVtsTest, VerifiesValueDeliveredToSeparateMockDriverService) {
  const std::string reply = SendCommandToBridge("SET_SPEED:1500");

  std::string reported_to_vts;
  ASSERT_TRUE(WaitForDriverReport(reported_to_vts, 2000))
      << "タイムアウト：mock_driver_service からの検証用報告が届きませんでした";

  EXPECT_EQ(reported_to_vts, "EXEC SET_SPEED 1500");
  EXPECT_EQ(reply, "OK SET_SPEED 1500");
}

// 2. 下位モックの応答値 (STATUS) が上位へ返ることを検証
TEST_F(ServiceMockVtsTest, ReturnsStatusFromMockDriverService) {
  ASSERT_EQ(SendDriverControl("SET_STATUS 42"), "OK");

  const std::string reply = SendCommandToBridge("GET_STATUS");

  std::string reported_to_vts;
  ASSERT_TRUE(WaitForDriverReport(reported_to_vts, 2000));
  EXPECT_EQ(reported_to_vts, "READ_STATUS");
  EXPECT_EQ(reply, "STATUS 42");
}

// 3. 異常系1: 制御ソケット経由でモックを失敗モードに切り替え、エラー応答を検証
TEST_F(ServiceMockVtsTest, ReportsDriverFailureAcrossServices) {
  ASSERT_EQ(SendDriverControl("SET_MODE fail"), "OK");

  const std::string reply = SendCommandToBridge("SET_SPEED:800");

  std::string reported_to_vts;
  ASSERT_TRUE(WaitForDriverReport(reported_to_vts, 2000));
  EXPECT_EQ(reported_to_vts, "EXEC SET_SPEED 800");
  EXPECT_EQ(reply, "ERR DRIVER_FAILED");
}

// 4. 異常系2: 不正コマンドのとき、下位モックサービスには何も送られない
TEST_F(ServiceMockVtsTest, RejectsInvalidCommandWithoutNotifyingMockDriver) {
  EXPECT_EQ(SendCommandToBridge("SET_SPEED:9999"), "ERR INVALID_COMMAND");
  EXPECT_EQ(SendCommandToBridge("UNKNOWN"), "ERR INVALID_COMMAND");

  std::string unexpected_report;
  EXPECT_FALSE(WaitForDriverReport(unexpected_report, 100))
      << "不正コマンドなのに下位モックへ送信されました: " << unexpected_report;
}

}  // namespace
