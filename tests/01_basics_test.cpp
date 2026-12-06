#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "calculator.h"

namespace {

using ::testing::ElementsAre;
using ::testing::HasSubstr;
using ::testing::IsEmpty;
using tutorial::Calculator;

// ============================================================================
// Lesson 1: 基本の TEST マクロと各種アサーション
// ============================================================================

// 1. 基本の比較アサーション (EXPECT_EQ, EXPECT_NE, EXPECT_GT など)
TEST(CalculatorBasicsTest, PerformsBasicArithmetic) {
  EXPECT_EQ(Calculator::Add(2, 3), 5);
  EXPECT_EQ(Calculator::Add(-10, 4), -6);
  EXPECT_NE(Calculator::Subtract(10, 3), 0);
  EXPECT_GT(Calculator::Multiply(3, 4), 10);
  EXPECT_LE(Calculator::Multiply(2, 5), 10);
}

// 2. ASSERT_* と EXPECT_* の使い分け
//    - ASSERT_*: 失敗したら即座にこのテスト関数を return する (前提条件チェック向き)
//    - EXPECT_*: 失敗しても後続の検証を続ける (複数項目の確認向き)
TEST(CalculatorBasicsTest, AssertGuardsPreconditionsBeforeIndexing) {
  const std::vector<int> evens = Calculator::FilterEven({1, 2, 3, 4, 5, 6});

  // サイズが 3 未満なら evens[2] へのアクセスが未定義動作になるため ASSERT_EQ を使う
  ASSERT_EQ(evens.size(), 3u) << "偶数は3つ抽出されるはずです";

  // 以降のチェックは独立しているので EXPECT_EQ でまとめて検証する
  EXPECT_EQ(evens[0], 2);
  EXPECT_EQ(evens[1], 4);
  EXPECT_EQ(evens[2], 6);
}

// 3. 浮動小数点数の比較 (EXPECT_DOUBLE_EQ / EXPECT_NEAR)
//    浮動小数点は誤差があるため EXPECT_EQ は避け、専用マクロを使う
TEST(CalculatorBasicsTest, ComparesFloatingPointNumbersSafely) {
  EXPECT_DOUBLE_EQ(Calculator::Divide(1.0, 2.0), 0.5);

  // 許容誤差 (絶対誤差) を明示したい場合は EXPECT_NEAR を使う
  const double area = Calculator::CircleArea(2.0);
  EXPECT_NEAR(area, 12.56637, 1e-4);
}

// 4. 文字列の比較
//    std::string 同士は EXPECT_EQ で比較できる。
//    C文字列 (const char*) の比較には EXPECT_STREQ / EXPECT_STRCASEEQ を使う。
TEST(CalculatorBasicsTest, ComparesStrings) {
  const std::string receipt = Calculator::FormatReceipt("Coffee", 450);

  EXPECT_EQ(receipt, "Coffee: 450 yen");
  EXPECT_STREQ(receipt.c_str(), "Coffee: 450 yen");
  EXPECT_STRCASEEQ(receipt.c_str(), "coffee: 450 YEN");
  EXPECT_THAT(receipt, HasSubstr("450 yen"));
}

// 5. 例外のアサーション (EXPECT_THROW / EXPECT_NO_THROW)
TEST(CalculatorBasicsTest, VerifiesExceptions) {
  EXPECT_THROW(Calculator::Divide(10.0, 0.0), std::invalid_argument);
  EXPECT_THROW(Calculator::CircleArea(-1.0), std::invalid_argument);
  EXPECT_NO_THROW(Calculator::Divide(10.0, 2.0));
}

// 6. コンテナに対する表現力の高いアサーション (EXPECT_THAT + Matchers)
TEST(CalculatorBasicsTest, MatchesContainersExpressively) {
  EXPECT_THAT(Calculator::FilterEven({1, 2, 3, 4}), ElementsAre(2, 4));
  EXPECT_THAT(Calculator::FilterEven({1, 3, 5}), IsEmpty());
}

}  // namespace
