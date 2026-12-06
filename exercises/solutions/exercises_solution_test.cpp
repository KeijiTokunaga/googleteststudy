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
using tutorial::IsStrongPassword;
using tutorial::Notifier;
using tutorial::OrderService;
using tutorial::PaymentGateway;

// ============================================================================
// Exercise 1 解答例
// ============================================================================
TEST(Exercise1SolutionTest, VerifiesCalculatorBehavior) {
  EXPECT_NEAR(Calculator::CircleArea(3.0), 28.27433, 1e-4);
  EXPECT_THROW(Calculator::Divide(5.0, 0.0), std::invalid_argument);
  EXPECT_THAT(Calculator::FilterEven({-2, -1, 0, 1, 2}), ElementsAre(-2, 0, 2));
}

// ============================================================================
// Exercise 2 解答例
// ============================================================================
class Exercise2SolutionBankAccountTest : public ::testing::Test {
 protected:
  void SetUp() override {
    sender_ = std::make_unique<BankAccount>("Sender", 1000);
    receiver_ = std::make_unique<BankAccount>("Receiver", 200);
  }

  std::unique_ptr<BankAccount> sender_;
  std::unique_ptr<BankAccount> receiver_;
};

TEST_F(Exercise2SolutionBankAccountTest, RejectsSelfTransfer) {
  EXPECT_THROW(sender_->TransferTo(*sender_, 100), std::invalid_argument);
  EXPECT_EQ(sender_->Balance(), 1000);
}

TEST_F(Exercise2SolutionBankAccountTest, DoesNotDeductWhenDestinationIsFrozen) {
  receiver_->Freeze();

  EXPECT_THROW(sender_->TransferTo(*receiver_, 300), std::runtime_error);
  EXPECT_EQ(sender_->Balance(), 1000);
  EXPECT_EQ(receiver_->Balance(), 200);
}

// ============================================================================
// Exercise 3 解答例
// ============================================================================
class Exercise3SolutionStrongPasswordTest : public ::testing::TestWithParam<std::string> {};

TEST_P(Exercise3SolutionStrongPasswordTest, AcceptsStrongPassword) {
  EXPECT_TRUE(IsStrongPassword(GetParam()));
}

INSTANTIATE_TEST_SUITE_P(
    ValidPasswords,
    Exercise3SolutionStrongPasswordTest,
    ::testing::Values("Abcdef12", "Passw0rd!", "Z9aBcDeF", "LongSecure2026"));

// ============================================================================
// Exercise 4 解答例
// ============================================================================
class MockPaymentGateway : public PaymentGateway {
 public:
  MOCK_METHOD(bool, Charge, (const std::string& user_id, int amount), (override));
};

class MockNotifier : public Notifier {
 public:
  MOCK_METHOD(void, Send, (const std::string& user_id, const std::string& message), (override));
};

TEST(Exercise4SolutionMockTest, VerifiesBulkOrderNotificationsInOrder) {
  MockPaymentGateway payment;
  MockNotifier notifier;
  OrderService service(payment, notifier);

  {
    InSequence seq;
    EXPECT_CALL(payment, Charge("u1", 500)).WillOnce(Return(false));
    EXPECT_CALL(notifier, Send("u1", HasSubstr("failed")));
    EXPECT_CALL(payment, Charge("u2", 800)).WillOnce(Return(true));
    EXPECT_CALL(notifier, Send("u2", HasSubstr("confirmed")));
  }

  const int succeeded = service.PlaceBulkOrders({
      {"ORD-1", "u1", 500},
      {"ORD-2", "u2", 800},
  });

  EXPECT_EQ(succeeded, 1);
}

}  // namespace
