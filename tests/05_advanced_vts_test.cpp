#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "tcp_utils.h"

namespace {

using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;

// ============================================================================
// Lesson 5: 実践テクニック (AssertionResult, SCOPED_TRACE, RecordProperty, GTEST_SKIP)
// ============================================================================

// 1. AssertionResult: 失敗時に理由がわかりやすいカスタム検証関数
::testing::AssertionResult IsOkBridgeReply(const std::string& reply) {
  if (reply == "OK" || reply.rfind("OK ", 0) == 0) {
    return ::testing::AssertionSuccess() << "成功応答を受信: '" << reply << "'";
  }
  return ::testing::AssertionFailure()
         << "OK 応答を期待しましたが、実際の応答は '" << reply << "' でした";
}

TEST(AdvancedVtsTest, UsesCustomAssertionResult) {
  const std::string bridge_host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto bridge_port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  const std::string ctrl_host = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
  const auto ctrl_port = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);

  ASSERT_EQ(RequestLine(ctrl_host, ctrl_port, "RESET"), "OK");
  EXPECT_TRUE(IsOkBridgeReply(RequestLine(bridge_host, bridge_port, "RESET")));
  EXPECT_TRUE(IsOkBridgeReply(RequestLine(bridge_host, bridge_port, "SET_SPEED:500")));
  EXPECT_FALSE(IsOkBridgeReply(RequestLine(bridge_host, bridge_port, "SET_SPEED:9999")));
}

// 2. SCOPED_TRACE: ループやヘルパー内で失敗したとき、どの入力ケースか明示する
void VerifySpeedStep(const std::string& host,
                     std::uint16_t port,
                     int speed) {
  const std::string reply = RequestLine(host, port, "SET_SPEED:" + std::to_string(speed));
  EXPECT_EQ(reply, "OK SET_SPEED " + std::to_string(speed));
}

TEST(AdvancedVtsTest, UsesScopedTraceForSequentialSteps) {
  const std::string bridge_host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto bridge_port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  const std::string ctrl_host = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
  const auto ctrl_port = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);
  ASSERT_EQ(RequestLine(ctrl_host, ctrl_port, "RESET"), "OK");

  const std::vector<int> speeds = {0, 300, 1200, 3000};
  for (std::size_t i = 0; i < speeds.size(); ++i) {
    SCOPED_TRACE("step=" + std::to_string(i) + ", speed=" + std::to_string(speeds[i]));
    VerifySpeedStep(bridge_host, bridge_port, speeds[i]);
  }
}

// 3. RecordProperty: XML/JSON レポートへメタデータを付与
TEST(AdvancedVtsTest, RecordsCustomProperties) {
  RecordProperty("lesson", "05_advanced_vts");
  RecordProperty("roles", "VTS_Target_Mock");

  const std::string bridge_host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto bridge_port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  EXPECT_EQ(RequestLine(bridge_host, bridge_port, "PING"), "PONG");
}

// 4. GTEST_SKIP: 条件に応じた明示スキップ
TEST(AdvancedVtsTest, DemonstratesConditionalSkip) {
  constexpr bool kHardwareBoardConnected = false;
  if (!kHardwareBoardConnected) {
    GTEST_SKIP() << "実機ボード未接続のためスキップしました (正常なスキップデモです)";
  }
  FAIL() << "スキップされるため到達しません";
}

}  // namespace
