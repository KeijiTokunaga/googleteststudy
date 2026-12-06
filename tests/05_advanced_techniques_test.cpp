#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "calculator.h"
#include "validator.h"

namespace {

using ::testing::AssertionFailure;
using ::testing::AssertionResult;
using ::testing::AssertionSuccess;
using ::testing::Each;
using ::testing::Not;

using tutorial::Calculator;
using tutorial::IsStrongPassword;

// ============================================================================
// Lesson 5: 実践テクニック
//   - AssertionResult によるカスタム述語アサーション
//   - MATCHER / MATCHER_P によるカスタムマッチャー
//   - SCOPED_TRACE による失敗時の文脈付与
//   - Death Test (EXPECT_DEATH)
//   - GTEST_SKIP と RecordProperty
// ============================================================================

// 1. AssertionResult: 失敗時にわかりやすいメッセージを返すカスタムアサーション
AssertionResult IsEvenNumber(int n) {
  if (n % 2 == 0) {
    return AssertionSuccess() << n << " は偶数です";
  }
  return AssertionFailure() << n << " は奇数です (偶数であるべき)";
}

TEST(AdvancedTechniquesTest, UsesCustomAssertionResult) {
  EXPECT_TRUE(IsEvenNumber(4));
  EXPECT_FALSE(IsEvenNumber(7));
}

// 2. カスタムマッチャー (MATCHER / MATCHER_P)
//    EXPECT_THAT や Each(...) などの既存マッチャーと自在に組み合わせられる
MATCHER(IsStrongPasswordMatcher,
        negation ? "is a weak password" : "is a strong password") {
  return IsStrongPassword(arg);
}

MATCHER_P(IsMultipleOf, factor, "") {
  return arg % factor == 0;
}

TEST(AdvancedTechniquesTest, UsesCustomMatchers) {
  EXPECT_THAT(std::string("Str0ngPass"), IsStrongPasswordMatcher());
  EXPECT_THAT(std::string("weak"), Not(IsStrongPasswordMatcher()));

  const std::vector<int> evens = Calculator::FilterEven({1, 2, 3, 4, 6, 8});
  EXPECT_THAT(evens, Each(IsMultipleOf(2)));
}

// 3. SCOPED_TRACE: ループや共通ヘルパー内で失敗したとき、どの入力か一目でわかるようにする
void VerifyAdditionPair(int a, int b, int expected) {
  EXPECT_EQ(Calculator::Add(a, b), expected);
}

TEST(AdvancedTechniquesTest, UsesScopedTraceForClearFailureContext) {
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
    VerifyAdditionPair(cases[i].a, cases[i].b, cases[i].expected);
  }
}

// 4. RecordProperty: XML/JSON レポートに任意のメタデータを付与する
TEST(AdvancedTechniquesTest, RecordsCustomProperties) {
  RecordProperty("lesson", "05_advanced");
  RecordProperty("owner", "tutorial");
  EXPECT_EQ(Calculator::Multiply(6, 7), 42);
}

// 5. GTEST_SKIP: 実行環境や前提条件に応じてテストを明示的にスキップする
TEST(AdvancedTechniquesTest, DemonstratesConditionalSkip) {
  constexpr bool kExternalDatabaseAvailable = false;
  if (!kExternalDatabaseAvailable) {
    GTEST_SKIP() << "外部DBが未起動のためスキップしました (これは正常なスキップ例です)";
  }
  FAIL() << "スキップされるためここには到達しません";
}

// 6. Death Test (EXPECT_DEATH)
//    命名規約: Death Test を含むテストスイート名は必ず "DeathTest" で終わらせるのが推奨
//    (GoogleTest が他のテストより先に安全なシングルスレッド状態で実行するため)
TEST(CalculatorDeathTest, AbortsWhenValueIsNotPositive) {
  EXPECT_EQ(Calculator::RequirePositiveOrDie(5), 5);

  // 第2引数は標準エラー出力 (stderr) にマッチさせる正規表現
  EXPECT_DEATH(Calculator::RequirePositiveOrDie(0), "value must be positive, got 0");
  EXPECT_DEATH(Calculator::RequirePositiveOrDie(-3), "Fatal error:.*-3");
}

}  // namespace
