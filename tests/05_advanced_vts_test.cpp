#include <gtest/gtest.h>

#include <unistd.h>

#include <string>
#include <vector>

#include "cli_utils.h"
#include "tcp_utils.h"

namespace {

using vts_common::CliResult;
using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;
using vts_common::RunCliBinary;

// ============================================================================
// Lesson 5 (パターン2): 実践テクニック
//   - AssertionResult によるカスタム述語アサーション
//   - SCOPED_TRACE による失敗時の文脈付与
//   - RecordProperty と GTEST_SKIP
//   - Death Test (EXPECT_DEATH) による外部バイナリ異常終了の検証
// ============================================================================

// 1. AssertionResult: 失敗時に理由がわかりやすいカスタム検証関数
::testing::AssertionResult IsOkReply(const std::string& reply) {
  if (reply == "OK" || reply.rfind("OK ", 0) == 0) {
    return ::testing::AssertionSuccess() << "成功応答を受信: '" << reply << "'";
  }
  return ::testing::AssertionFailure()
         << "OK 応答を期待しましたが、実際の応答は '" << reply << "' でした";
}

TEST(AdvancedVtsTest, UsesCustomAssertionResultAgainstAccountService) {
  const std::string host = EnvOrDefault("VTS_ACCOUNT_HOST", "127.0.0.1");
  const auto port = EnvOrDefaultPort("VTS_ACCOUNT_PORT", 9004);

  EXPECT_TRUE(IsOkReply(RequestLine(host, port, "RESET")));
  EXPECT_TRUE(IsOkReply(RequestLine(host, port, "CREATE Carol 200")));
  EXPECT_FALSE(IsOkReply(RequestLine(host, port, "WITHDRAW Carol 999")));
  EXPECT_TRUE(IsOkReply(RequestLine(host, port, "RESET")));
}

// 2. SCOPED_TRACE: ループやヘルパー内で失敗したとき、どの入力ケースか明示する
void VerifyCliAdd(int a, int b, int expected) {
  const CliResult res =
      RunCliBinary(CALC_CLI_BIN, {"add", std::to_string(a), std::to_string(b)});
  ASSERT_EQ(res.exit_code, 0);
  EXPECT_EQ(std::stoi(res.stdout_text), expected);
}

TEST(AdvancedVtsTest, UsesScopedTraceForCliLoop) {
  struct Case {
    int a;
    int b;
    int expected;
  };
  const std::vector<Case> cases = {
      {1, 2, 3},
      {-5, 5, 0},
      {100, 250, 350},
  };

  for (std::size_t i = 0; i < cases.size(); ++i) {
    SCOPED_TRACE("case index = " + std::to_string(i));
    VerifyCliAdd(cases[i].a, cases[i].b, cases[i].expected);
  }
}

// 3. RecordProperty: XML/JSON レポートへメタデータを付与
TEST(AdvancedVtsTest, RecordsCustomProperties) {
  RecordProperty("lesson", "05_advanced_vts");
  RecordProperty("architecture", "pattern2_standalone_binaries");
  const CliResult res = RunCliBinary(CALC_CLI_BIN, {"multiply", "6", "7"});
  ASSERT_EQ(res.exit_code, 0);
  EXPECT_EQ(res.stdout_text, "42");
}

// 4. GTEST_SKIP: 条件に応じた明示スキップ
TEST(AdvancedVtsTest, DemonstratesConditionalSkip) {
  constexpr bool kHardwareBoardConnected = false;
  if (!kHardwareBoardConnected) {
    GTEST_SKIP() << "実機ボード未接続のためスキップしました (正常なスキップデモです)";
  }
  FAIL() << "スキップされるため到達しません";
}

// 5. Death Test (EXPECT_DEATH): 外部実行ファイル自体が abort() することを検証
TEST(CalcCliDeathTest, AbortsWhenValueIsNotPositive) {
  const CliResult ok_res = RunCliBinary(CALC_CLI_BIN, {"require_positive", "5"});
  ASSERT_EQ(ok_res.exit_code, 0);
  EXPECT_EQ(ok_res.stdout_text, "5");

  EXPECT_DEATH(
      {
        ::execl(CALC_CLI_BIN, CALC_CLI_BIN, "require_positive", "0", nullptr);
        ::_exit(0);
      },
      "value must be positive, got 0");
}

}  // namespace
