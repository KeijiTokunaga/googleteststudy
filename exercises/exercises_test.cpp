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
// Exercise 1 (Lesson 1): device_bridge_service への基本アサーション
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除する
// 2. RequestLine(host, port, "PING") が "PONG" であることを検証する
// 3. RequestLine(host, port, "SET_SPEED:400") が "OK SET_SPEED 400" であることを検証する
// 4. RequestLine(host, port, "SET_SPEED:-5") が "ERR INVALID_COMMAND" であることを検証する
TEST(Exercise1BridgeBasicsTest, VerifiesBasicResponses) {
  GTEST_SKIP() << "TODO: Exercise 1 を実装してください";
}

// ============================================================================
// Exercise 2 (Lesson 2): フィクスチャ (TEST_F) による状態初期化
// ============================================================================
// TODO:
// 1. 以下の 2 つの TEST_F から GTEST_SKIP() を削除して検証を実装する
//    - 初期状態で "GET_SPEED" が "SPEED 0" を返すこと
//    - "SET_SPEED:1800" のあと "GET_SPEED" が "SPEED 1800" になること
class Exercise2BridgeFixtureTest : public ::testing::Test {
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

TEST_F(Exercise2BridgeFixtureTest, StartsAtZeroSpeed) {
  GTEST_SKIP() << "TODO: Exercise 2-1 を実装してください";
}

TEST_F(Exercise2BridgeFixtureTest, UpdatesSpeedTo1800) {
  GTEST_SKIP() << "TODO: Exercise 2-2 を実装してください";
}

// ============================================================================
// Exercise 3 (Lesson 3): 値パラメータ化テスト (TEST_P)
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除し、有効な速度値 (GetParam()) に対して
//    "OK SET_SPEED <val>" が返ることを検証する
// 2. INSTANTIATE_TEST_SUITE_P にテストしたい速度値を 1 つ追加してみる
class Exercise3ValidSpeedsTest : public ::testing::TestWithParam<int> {};

TEST_P(Exercise3ValidSpeedsTest, AcceptsValidSpeeds) {
  GTEST_SKIP() << "TODO: Exercise 3 を実装してください";
}

INSTANTIATE_TEST_SUITE_P(
    ValidSpeeds,
    Exercise3ValidSpeedsTest,
    ::testing::Values(0, 500, 3000));

// ============================================================================
// Exercise 4 (Lesson 4): 3者連携 & 検証用ソケットでの受信確認
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除する
// 2. VTS で report_server を開き、mock_driver_service (:9003) へ
//    "RESET" と "SET_REPORT_TARGET 127.0.0.1 <port>" を送る
// 3. device_bridge_service (:9001) へ "SET_SPEED:2400" を送り、
//    - 応答が "OK SET_SPEED 2400" であること
//    - report_server に "EXEC SET_SPEED 2400" が届くこと
//    を検証する
TEST(Exercise4ServiceMockVtsTest, CapturesDriverReportFromBridgeService) {
  GTEST_SKIP() << "TODO: Exercise 4 を実装してください";
}

}  // namespace
