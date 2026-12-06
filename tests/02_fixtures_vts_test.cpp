#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "tcp_utils.h"

namespace {

using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;

// ============================================================================
// Lesson 2: テストフィクスチャ (TEST_F) でテストごとにサービス状態を初期化
// ============================================================================
class BridgeFixtureVtsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    bridge_host_ = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
    bridge_port_ = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
    ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);

    // 各 TEST_F の前に必ずテスト対象とモックの状態を初期化する
    ASSERT_EQ(SendCtrl("RESET"), "OK")
        << "mock_driver_service に接続できません。先にサービスを起動してください。";
    ASSERT_EQ(SendBridge("RESET"), "OK")
        << "device_bridge_service に接続できません。先にサービスを起動してください。";
  }

  void TearDown() override {
    try {
      SendCtrl("RESET");
      SendBridge("RESET");
    } catch (...) {
    }
  }

  std::string SendBridge(const std::string& command) const {
    return RequestLine(bridge_host_, bridge_port_, command);
  }

  std::string SendCtrl(const std::string& command) const {
    return RequestLine(ctrl_host_, ctrl_port_, command);
  }

  std::string bridge_host_;
  std::uint16_t bridge_port_ = 9001;
  std::string ctrl_host_;
  std::uint16_t ctrl_port_ = 9003;
};

TEST_F(BridgeFixtureVtsTest, StartsAtZeroSpeedAfterReset) {
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 0");
}

TEST_F(BridgeFixtureVtsTest, UpdatesCurrentSpeedOnSuccess) {
  EXPECT_EQ(SendBridge("SET_SPEED:1500"), "OK SET_SPEED 1500");
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 1500");
}

TEST_F(BridgeFixtureVtsTest, RunsIsolatedFromPreviousTest) {
  // 前のテストで 1500 を設定していても、SetUp() の RESET により必ず 0 から始まる
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 0");
  EXPECT_EQ(SendBridge("SET_SPEED:600"), "OK SET_SPEED 600");
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 600");
}

TEST_F(BridgeFixtureVtsTest, KeepsPreviousSpeedWhenDriverFails) {
  ASSERT_EQ(SendBridge("SET_SPEED:500"), "OK SET_SPEED 500");
  ASSERT_EQ(SendCtrl("SET_MODE fail"), "OK");

  EXPECT_EQ(SendBridge("SET_SPEED:900"), "ERR DRIVER_FAILED");
  EXPECT_EQ(SendBridge("GET_SPEED"), "SPEED 500");
}

}  // namespace
