#include <gtest/gtest.h>

#include <ostream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>

#include "ring_buffer.h"
#include "validator.h"

namespace {

using tutorial::CalculateShippingFee;
using tutorial::IsStrongPassword;
using tutorial::RingBuffer;

// ============================================================================
// Lesson 3-A: 値パラメータ化テスト (TEST_P / INSTANTIATE_TEST_SUITE_P)
// ============================================================================

// 例1: シンプルな値リストを使うケース (弱いパスワードの網羅検証)
class WeakPasswordTest : public ::testing::TestWithParam<std::string> {};

TEST_P(WeakPasswordTest, RejectsWeakPassword) {
  const std::string& password = GetParam();
  EXPECT_FALSE(IsStrongPassword(password)) << "password='" << password << "'";
}

INSTANTIATE_TEST_SUITE_P(
    InvalidCases,
    WeakPasswordTest,
    ::testing::Values(
        "",
        "Ab1",          // 8文字未満
        "abcdefgh",     // 大文字・数字なし
        "ABCDEFGH",     // 小文字・数字なし
        "12345678",     // 英字なし
        "Abcdefgh",     // 数字なし
        "abcdefg1",     // 大文字なし
        "ABCDEFG1"));   // 小文字なし

// 例2: 構造体をパラメータにし、テスト名もわかりやすくカスタマイズするケース
struct ShippingCase {
  std::string name;
  int weight_grams;
  bool is_express;
  int expected_fee;
};

// テスト失敗時に構造体の中身を見やすく出力するための定義
void PrintTo(const ShippingCase& param, std::ostream* os) {
  *os << "{name=" << param.name
      << ", weight=" << param.weight_grams
      << ", express=" << std::boolalpha << param.is_express
      << ", expected=" << param.expected_fee << "}";
}

class ShippingFeeTest : public ::testing::TestWithParam<ShippingCase> {};

TEST_P(ShippingFeeTest, CalculatesExpectedFee) {
  const ShippingCase& tc = GetParam();
  EXPECT_EQ(CalculateShippingFee(tc.weight_grams, tc.is_express), tc.expected_fee);
}

INSTANTIATE_TEST_SUITE_P(
    BoundaryAndExpressCases,
    ShippingFeeTest,
    ::testing::Values(
        ShippingCase{"MinWeightRegular", 1, false, 300},
        ShippingCase{"SmallUpperBoundRegular", 500, false, 300},
        ShippingCase{"MediumLowerBoundRegular", 501, false, 600},
        ShippingCase{"MediumUpperBoundRegular", 2000, false, 600},
        ShippingCase{"LargeLowerBoundRegular", 2001, false, 1000},
        ShippingCase{"SmallExpress", 500, true, 700},
        ShippingCase{"MediumExpress", 1000, true, 1000},
        ShippingCase{"LargeExpress", 3000, true, 1400}),
    // 4番目の引数に名前生成関数を渡すと、テスト結果の可読性が大幅に向上する
    [](const ::testing::TestParamInfo<ShippingCase>& info) {
      return info.param.name;
    });

// 例3: ::testing::Combine による直積テスト (全組み合わせを自動生成)
class ShippingExpressDeltaTest
    : public ::testing::TestWithParam<std::tuple<int, bool>> {};

TEST_P(ShippingExpressDeltaTest, ExpressAlwaysAdds400Yen) {
  const auto [weight, check_positive] = GetParam();
  ASSERT_TRUE(check_positive);

  const int regular = CalculateShippingFee(weight, false);
  const int express = CalculateShippingFee(weight, true);
  EXPECT_EQ(express - regular, 400);
}

INSTANTIATE_TEST_SUITE_P(
    WeightMatrix,
    ShippingExpressDeltaTest,
    ::testing::Combine(
        ::testing::Values(100, 500, 1500, 2500),
        ::testing::Values(true)));

// ============================================================================
// Lesson 3-B: 型パラメータ化テスト (TYPED_TEST_SUITE / TYPED_TEST)
// ============================================================================

// 型ごとにサンプル値を作るヘルパー
template <typename T>
T MakeSampleValue(int index);

template <>
int MakeSampleValue<int>(int index) {
  return index * 10;
}

template <>
double MakeSampleValue<double>(int index) {
  return index * 1.5;
}

template <>
std::string MakeSampleValue<std::string>(int index) {
  return "item-" + std::to_string(index);
}

template <typename T>
class RingBufferTypedTest : public ::testing::Test {
 protected:
  RingBuffer<T> buffer_{3};
};

struct RingBufferTypeNames {
  template <typename T>
  static std::string GetName(int /*index*/) {
    if constexpr (std::is_same_v<T, int>) return "int";
    if constexpr (std::is_same_v<T, double>) return "double";
    if constexpr (std::is_same_v<T, std::string>) return "string";
    return "unknown";
  }
};

using TestedTypes = ::testing::Types<int, double, std::string>;
TYPED_TEST_SUITE(RingBufferTypedTest, TestedTypes, RingBufferTypeNames);

TYPED_TEST(RingBufferTypedTest, PushesAndPopsInFifoOrder) {
  // TYPED_TEST 内では型パラメータを TypeParam、メンバを this-> で参照する
  const TypeParam v1 = MakeSampleValue<TypeParam>(1);
  const TypeParam v2 = MakeSampleValue<TypeParam>(2);

  this->buffer_.Push(v1);
  this->buffer_.Push(v2);

  EXPECT_EQ(this->buffer_.Size(), 2u);
  EXPECT_EQ(this->buffer_.Pop(), v1);
  EXPECT_EQ(this->buffer_.Pop(), v2);
  EXPECT_TRUE(this->buffer_.Empty());
}

TYPED_TEST(RingBufferTypedTest, OverwritesOldestElementWhenFull) {
  const TypeParam v1 = MakeSampleValue<TypeParam>(1);
  const TypeParam v2 = MakeSampleValue<TypeParam>(2);
  const TypeParam v3 = MakeSampleValue<TypeParam>(3);
  const TypeParam v4 = MakeSampleValue<TypeParam>(4);

  this->buffer_.Push(v1);
  this->buffer_.Push(v2);
  this->buffer_.Push(v3);
  EXPECT_TRUE(this->buffer_.Full());

  // 容量 3 に対して 4 つ目を追加すると最古の v1 が上書きされる
  this->buffer_.Push(v4);
  EXPECT_EQ(this->buffer_.Size(), 3u);
  EXPECT_EQ(this->buffer_.Pop(), v2);
  EXPECT_EQ(this->buffer_.Pop(), v3);
  EXPECT_EQ(this->buffer_.Pop(), v4);
}

TYPED_TEST(RingBufferTypedTest, PopOnEmptyThrowsOutOfRange) {
  EXPECT_THROW(this->buffer_.Pop(), std::out_of_range);
}

}  // namespace
