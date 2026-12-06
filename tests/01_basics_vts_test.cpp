#include <gtest/gtest.h>

#include <string>

#include "cli_utils.h"

namespace {

using vts_common::CliResult;
using vts_common::RunCliBinary;

// ============================================================================
// Lesson 1 (パターン2): 独立 CLI バイナリ (calc_cli_app) に対する基本アサーション
// ============================================================================

// 1. 基本の比較アサーション (EXPECT_EQ, EXPECT_NE, EXPECT_GT, EXPECT_LE)
TEST(CalcCliBasicsVtsTest, PerformsBasicArithmeticViaCli) {
  const CliResult add_res = RunCliBinary(CALC_CLI_BIN, {"add", "2", "3"});
  ASSERT_EQ(add_res.exit_code, 0);
  EXPECT_EQ(std::stoi(add_res.stdout_text), 5);

  const CliResult sub_res = RunCliBinary(CALC_CLI_BIN, {"subtract", "10", "3"});
  ASSERT_EQ(sub_res.exit_code, 0);
  EXPECT_NE(std::stoi(sub_res.stdout_text), 0);

  const CliResult mul_res = RunCliBinary(CALC_CLI_BIN, {"multiply", "3", "4"});
  ASSERT_EQ(mul_res.exit_code, 0);
  EXPECT_GT(std::stoi(mul_res.stdout_text), 10);
  EXPECT_LE(std::stoi(mul_res.stdout_text), 12);
}

// 2. ASSERT_* と EXPECT_* の使い分け
//    まず終了コードが 0 か ASSERT_EQ で確認し、不正なら後続の std::stod を避けて即抜ける
TEST(CalcCliBasicsVtsTest, ComparesFloatingPointResultsSafely) {
  const CliResult div_res = RunCliBinary(CALC_CLI_BIN, {"divide", "1", "2"});
  ASSERT_EQ(div_res.exit_code, 0) << "stderr: " << div_res.stderr_text;
  EXPECT_DOUBLE_EQ(std::stod(div_res.stdout_text), 0.5);

  const CliResult area_res = RunCliBinary(CALC_CLI_BIN, {"circle_area", "2"});
  ASSERT_EQ(area_res.exit_code, 0);
  EXPECT_NEAR(std::stod(area_res.stdout_text), 12.56637, 1e-4);
}

// 3. 文字列の比較 (std::string と C文字列)
TEST(CalcCliBasicsVtsTest, FormatsReceiptOutput) {
  const CliResult res = RunCliBinary(CALC_CLI_BIN, {"receipt", "Coffee", "450"});
  ASSERT_EQ(res.exit_code, 0);

  EXPECT_EQ(res.stdout_text, "Coffee: 450 yen");
  EXPECT_STREQ(res.stdout_text.c_str(), "Coffee: 450 yen");
  EXPECT_STRCASEEQ(res.stdout_text.c_str(), "coffee: 450 YEN");
}

// 4. 異常終了 (非ゼロ終了コードと標準エラー出力) の検証
TEST(CalcCliBasicsVtsTest, ReportsNonZeroExitOnInvalidInput) {
  const CliResult div_zero = RunCliBinary(CALC_CLI_BIN, {"divide", "10", "0"});
  EXPECT_NE(div_zero.exit_code, 0);
  EXPECT_NE(div_zero.stderr_text.find("division by zero"), std::string::npos);

  const CliResult neg_radius = RunCliBinary(CALC_CLI_BIN, {"circle_area", "-1"});
  EXPECT_EQ(neg_radius.exit_code, 1);
  EXPECT_FALSE(neg_radius.stderr_text.empty());
}

}  // namespace
