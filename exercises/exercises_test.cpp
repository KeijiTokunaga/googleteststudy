#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "bank_account.h"
#include "calculator.h"
#include "order_service.h"
#include "validator.h"

namespace {

using ::testing::ElementsAre;
using ::testing::HasSubstr;
using ::testing::InSequence;
using ::testing::Return;

using tutorial::BankAccount;
using tutorial::Calculator;
using tutorial::Notifier;
using tutorial::Order;
using tutorial::OrderService;
using tutorial::PaymentGateway;

// ============================================================================
// Exercise 1 (Lesson 1): アサーションの基礎
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除する
// 2. Calculator::CircleArea(3.0) が約 28.27433 (誤差 1e-4 以内) であることを検証する
// 3. Calculator::Divide(5.0, 0.0) が std::invalid_argument を投げることを検証する
// 4. Calculator::FilterEven({-2, -1, 0, 1, 2}) が {-2, 0, 2} であることを検証する
TEST(Exercise1BasicsTest, VerifiesCalculatorBehavior) {
  GTEST_SKIP() << "TODO: Exercise 1 を実装してください";
}

// ============================================================================
// Exercise 2 (Lesson 2): テストフィクスチャ (TEST_F)
// ============================================================================
// TODO:
// 1. SetUp() で sender_(残高 1000) と receiver_(残高 200) を初期化する
// 2. 以下の 2 つの TEST_F から GTEST_SKIP() を削除して検証を実装する
//    - 同一口座への送金 (sender_->TransferTo(*sender_, 100)) が std::invalid_argument を投げること
//    - 凍結済み口座への送金が std::runtime_error を投げ、送金元残高が 1000 のまま変わらないこと
class Exercise2BankAccountTest : public ::testing::Test {
 protected:
  void SetUp() override {
    sender_ = std::make_unique<BankAccount>("Sender", 1000);
    receiver_ = std::make_unique<BankAccount>("Receiver", 200);
  }

  std::unique_ptr<BankAccount> sender_;
  std::unique_ptr<BankAccount> receiver_;
};

TEST_F(Exercise2BankAccountTest, RejectsSelfTransfer) {
  GTEST_SKIP() << "TODO: Exercise 2-1 を実装してください";
}

TEST_F(Exercise2BankAccountTest, DoesNotDeductWhenDestinationIsFrozen) {
  GTEST_SKIP() << "TODO: Exercise 2-2 を実装してください";
}

// ============================================================================
// Exercise 3 (Lesson 3): 値パラメータ化テスト (TEST_P)
// ============================================================================
// TODO:
// 1. GTEST_SKIP() を削除し、tutorial::IsStrongPassword(GetParam()) が true になることを検証する
// 2. INSTANTIATE_TEST_SUITE_P に強いパスワードの例を 3 つ以上追加してみる
class Exercise3StrongPasswordTest : public ::testing::TestWithParam<std::string> {};

TEST_P(Exercise3StrongPasswordTest, AcceptsStrongPassword) {
  GTEST_SKIP() << "TODO: Exercise 3 を実装してください";
}

INSTANTIATE_TEST_SUITE_P(
    ValidPasswords,
    Exercise3StrongPasswordTest,
    ::testing::Values("Abcdef12", "Passw0rd!", "Z9aBcDeF"));

// ============================================================================
// Exercise 4 (Lesson 4): GoogleMock による振る舞い検証
// ============================================================================
class MockPaymentGateway : public PaymentGateway {
 public:
  MOCK_METHOD(bool, Charge, (const std::string& user_id, int amount), (override));
};

class MockNotifier : public Notifier {
 public:
  MOCK_METHOD(void, Send, (const std::string& user_id, const std::string& message), (override));
};

// TODO:
// 1. GTEST_SKIP() を削除する
// 2. PlaceBulkOrders で 2 件の注文を処理するとき:
//    - 1件目 ("ORD-1", "u1", 500) は決済失敗 (Return(false)) -> "failed" を含む通知
//    - 2件目 ("ORD-2", "u2", 800) は決済成功 (Return(true))  -> "confirmed" を含む通知
//    となることを InSequence で順序含めて検証し、戻り値が 1 であることを確認する
TEST(Exercise4MockTest, VerifiesBulkOrderNotificationsInOrder) {
  GTEST_SKIP() << "TODO: Exercise 4 を実装してください";
}

}  // namespace
