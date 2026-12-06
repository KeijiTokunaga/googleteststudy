#include <gtest/gtest.h>

#include <poll.h>

#include <cstdint>
#include <cstdlib>
#include <stdexcept>
#include <string>

#include "tcp_utils.h"

namespace {

using multiprocess_demo::BoundSocket;
using multiprocess_demo::CloseFd;
using multiprocess_demo::ConnectTcp;
using multiprocess_demo::CreateLoopbackServer;
using multiprocess_demo::RecvLine;
using multiprocess_demo::SendLine;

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

// ============================================================================
// Lesson 8: サービスとして常駐起動された target_app_proc / mock_driver_app に対する VTS テスト
//   - VTS 自身はプロセス起動 (fork/exec) を行わず、既存サービスへ接続して検証するだけ
// ============================================================================
class MultiProcessVtsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    target_host_ = EnvOrDefault("VTS_TARGET_HOST", "127.0.0.1");
    target_port_ = EnvOrDefaultPort("VTS_TARGET_PORT", 9001);
    driver_ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    driver_ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);
    report_host_ = EnvOrDefault("VTS_REPORT_HOST", "127.0.0.1");
    const bool bind_any = (report_host_ != "127.0.0.1");

    // 1. VTS 側で「検証用ソケット」を開いて待機開始
    report_server_ = CreateLoopbackServer(0, bind_any);

    // 2. 常駐サービス (mock_driver_app) の状態を初期化し、報告先ソケットを登録する
    ASSERT_EQ(SendDriverControl("RESET"), "OK")
        << "mock_driver_app サービス (" << driver_ctrl_host_ << ":" << driver_ctrl_port_
        << ") に接続できません。先にサービスを起動してください。";
    ASSERT_EQ(
        SendDriverControl("SET_REPORT_TARGET " + report_host_ + " " +
                          std::to_string(report_server_.port)),
        "OK");
  }

  void TearDown() override {
    try {
      SendDriverControl("RESET");
    } catch (const std::exception&) {
      // 後片付け中の接続エラーは握りつぶす
    }
    CloseFd(report_server_.fd);
  }

  std::string SendDriverControl(const std::string& command) const {
    int fd = ConnectTcp(driver_ctrl_host_, driver_ctrl_port_, 2);
    if (!SendLine(fd, command)) {
      CloseFd(fd);
      throw std::runtime_error("Failed to send control command: " + command);
    }
    std::string reply;
    const bool ok = RecvLine(fd, reply, 2000);
    CloseFd(fd);
    if (!ok) {
      throw std::runtime_error("Timed out waiting for mock_driver_app control reply");
    }
    return reply;
  }

  std::string SendCommandToTarget(const std::string& command) const {
    int fd = ConnectTcp(target_host_, target_port_, 2);
    if (!SendLine(fd, command)) {
      CloseFd(fd);
      throw std::runtime_error("Failed to send command to target_app_proc");
    }
    std::string reply;
    const bool ok = RecvLine(fd, reply, 2000);
    CloseFd(fd);
    if (!ok) {
      throw std::runtime_error("Timed out waiting for target_app_proc reply");
    }
    return reply;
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

  std::string target_host_;
  std::uint16_t target_port_ = 9001;
  std::string driver_ctrl_host_;
  std::uint16_t driver_ctrl_port_ = 9003;
  std::string report_host_;
  BoundSocket report_server_;
};

// 1. 正常系: VTS -> target_app_proc サービス -> mock_driver_app サービス -> 検証用ソケット報告
TEST_F(MultiProcessVtsTest, VerifiesValueDeliveredToSeparateMockDriverProcess) {
  const std::string reply = SendCommandToTarget("SET_SPEED:1500");

  std::string reported_to_vts;
  ASSERT_TRUE(WaitForDriverReport(reported_to_vts, 2000))
      << "タイムアウト：mock_driver_app からの検証用報告が届きませんでした";

  EXPECT_EQ(reported_to_vts, "EXEC SET_SPEED 1500");
  EXPECT_EQ(reply, "OK SET_SPEED 1500");
}

// 2. 異常系1: 制御ソケット経由でドライバをエラーモードに切り替え、失敗応答を検証
TEST_F(MultiProcessVtsTest, ReportsDriverFailureAcrossProcesses) {
  ASSERT_EQ(SendDriverControl("SET_MODE fail"), "OK");

  const std::string reply = SendCommandToTarget("SET_SPEED:800");

  std::string reported_to_vts;
  ASSERT_TRUE(WaitForDriverReport(reported_to_vts, 2000));
  EXPECT_EQ(reported_to_vts, "EXEC SET_SPEED 800");
  EXPECT_EQ(reply, "ERR DRIVER_FAILED");
}

// 3. 異常系2: 不正コマンドのとき、下位ドライバサービスには何も送られない
TEST_F(MultiProcessVtsTest, RejectsInvalidCommandWithoutNotifyingMockDriver) {
  EXPECT_EQ(SendCommandToTarget("SET_SPEED:9999"), "ERR INVALID_COMMAND");
  EXPECT_EQ(SendCommandToTarget("UNKNOWN"), "ERR INVALID_COMMAND");

  std::string unexpected_report;
  EXPECT_FALSE(WaitForDriverReport(unexpected_report, 100))
      << "不正コマンドなのに下位ドライバへ送信されました: " << unexpected_report;
}

}  // namespace
