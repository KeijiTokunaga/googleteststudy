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
// Exercise 1 (Lesson 1): 独立 CLI バイナリのアサーション
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除する
// 2. RunCliBinary(CALC_CLI_BIN, {"circle_area", "3"}) の exit_code が 0 で、
//    出力が約 28.27433 (誤差 1e-4 以内) であることを検証する
// 3. RunCliBinary(CALC_CLI_BIN, {"divide", "5", "0"}) の exit_code が 0 以外であることを検証する
TEST(Exercise1BasicsVtsTest, VerifiesCalcCliBehavior) {
  GTEST_SKIP() << "TODO: Exercise 1 を実装してください";
}

// ============================================================================
// Exercise 2 (Lesson 2): account_service へのテストフィクスチャ (TEST_F)
// ============================================================================
// TODO:
// 1. 以下の 2 つの TEST_F から GTEST_SKIP() を削除して検証を実装する
//    - 同一口座への送金 ("TRANSFER Sender Sender 100") が "ERR INVALID_ARGUMENTS" になること
//    - 凍結済み口座への送金 ("FREEZE Receiver" 後に "TRANSFER Sender Receiver 300") が
//      "ERR ACCOUNT_FROZEN" になり、"BALANCE Sender" が "BALANCE 1000" のまま変わらないこと
class Exercise2AccountServiceTest : public ::testing::Test {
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

TEST_F(Exercise2AccountServiceTest, RejectsSelfTransfer) {
  GTEST_SKIP() << "TODO: Exercise 2-1 を実装してください";
}

TEST_F(Exercise2AccountServiceTest, DoesNotDeductWhenDestinationIsFrozen) {
  GTEST_SKIP() << "TODO: Exercise 2-2 を実装してください";
}

// ============================================================================
// Exercise 3 (Lesson 3): 値パラメータ化テスト (TEST_P)
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除し、calc_cli_app の strong_password が "STRONG" を返すことを検証する
// 2. INSTANTIATE_TEST_SUITE_P に強いパスワードの例を 1 つ追加してみる
class Exercise3StrongPasswordVtsTest : public ::testing::TestWithParam<std::string> {};

TEST_P(Exercise3StrongPasswordVtsTest, AcceptsStrongPassword) {
  GTEST_SKIP() << "TODO: Exercise 3 を実装してください";
}

INSTANTIATE_TEST_SUITE_P(
    ValidPasswords,
    Exercise3StrongPasswordVtsTest,
    ::testing::Values("Abcdef12", "Passw0rd!", "Z9aBcDeF"));

// ============================================================================
// Exercise 4 (Lesson 4): サービス連携 & 検証用ソケットでの受信確認
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除する
// 2. VTS で report_server_ を開き、mock_driver_service (:9003) へ
//    "RESET" と "SET_REPORT_TARGET 127.0.0.1 <port>" を送る
// 3. device_bridge_service (:9001) へ "SET_SPEED:2400" を送り、
//    - 応答が "OK SET_SPEED 2400" であること
//    - report_server_ に "EXEC SET_SPEED 2400" が届くこと
//    を検証する
TEST(Exercise4ServiceMockVtsTest, CapturesDriverReportFromBridgeService) {
  GTEST_SKIP() << "TODO: Exercise 4 を実装してください";
}

}  // namespace
