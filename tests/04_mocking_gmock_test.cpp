#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "order_service.h"

namespace {

using ::testing::_;
using ::testing::AllOf;
using ::testing::DoAll;
using ::testing::Gt;
using ::testing::HasSubstr;
using ::testing::InSequence;
using ::testing::Invoke;
using ::testing::NiceMock;
using ::testing::Return;
using ::testing::SaveArg;
using ::testing::StartsWith;
using ::testing::StrictMock;
using ::testing::Throw;

using tutorial::Notifier;
using tutorial::Order;
using tutorial::OrderService;
using tutorial::PaymentGateway;

// ============================================================================
// Lesson 4: GoogleMock (MOCK_METHOD, EXPECT_CALL, ON_CALL, Matchers, Actions)
// ============================================================================

// 1. モッククラスの定義 (モダンな MOCK_METHOD マクロを使う)
class MockPaymentGateway : public PaymentGateway {
 public:
  MOCK_METHOD(bool, Charge, (const std::string& user_id, int amount), (override));
};

class MockNotifier : public Notifier {
 public:
  MOCK_METHOD(void, Send, (const std::string& user_id, const std::string& message), (override));
};

// 2. 基本的な EXPECT_CALL と Return
TEST(OrderServiceMockTest, ConfirmsOrderWhenPaymentSucceeds) {
  MockPaymentGateway payment;
  MockNotifier notifier;
  OrderService service(payment, notifier);

  EXPECT_CALL(payment, Charge("user-1", 1500))
      .Times(1)
      .WillOnce(Return(true));
  EXPECT_CALL(notifier, Send("user-1", "Order ORD-100 confirmed"))
      .Times(1);

  const bool result = service.PlaceOrder({"ORD-100", "user-1", 1500});
  EXPECT_TRUE(result);
}

// 3. 引数マッチャー (_ / Gt / HasSubstr / AllOf) と呼び出し順序検証 (InSequence)
TEST(OrderServiceMockTest, SendsFailureNotificationAfterFailedCharge) {
  MockPaymentGateway payment;
  MockNotifier notifier;
  OrderService service(payment, notifier);

  {
    // InSequence スコープ内に書いた EXPECT_CALL は記述順の呼び出しを強制する
    InSequence seq;
    EXPECT_CALL(payment, Charge("user-2", Gt(0)))
        .WillOnce(Return(false));
    EXPECT_CALL(notifier,
                Send("user-2", AllOf(StartsWith("Order "), HasSubstr("failed"))));
  }

  EXPECT_FALSE(service.PlaceOrder({"ORD-200", "user-2", 500}));
}

// 4. StrictMock を使い、想定外の呼び出しを即座に失敗させる
TEST(OrderServiceMockTest, RejectsNonPositiveAmountWithoutCallingDependencies) {
  StrictMock<MockPaymentGateway> payment;
  StrictMock<MockNotifier> notifier;
  OrderService service(payment, notifier);

  // StrictMock では EXPECT_CALL のない呼び出しがあると即座に失敗する
  EXPECT_THROW(service.PlaceOrder({"ORD-BAD", "user-1", 0}), std::invalid_argument);
}

// 5. ON_CALL + NiceMock でスタブのデフォルト振る舞いを設定する
TEST(OrderServiceMockTest, BulkOrdersCountsOnlySuccessfulCharges) {
  NiceMock<MockPaymentGateway> payment;
  NiceMock<MockNotifier> notifier;
  OrderService service(payment, notifier);

  // NiceMock は明示的な EXPECT_CALL がない呼び出しでも警告を出さない
  // ON_CALL でデフォルトの戻り値を決めておける
  ON_CALL(payment, Charge(_, _)).WillByDefault(Return(true));
  ON_CALL(payment, Charge("blocked-user", _)).WillByDefault(Return(false));

  const std::vector<Order> orders = {
      {"ORD-1", "alice", 1000},
      {"ORD-2", "blocked-user", 2000},
      {"ORD-3", "bob", 3000},
  };

  EXPECT_EQ(service.PlaceBulkOrders(orders), 2);
}

// 6. SaveArg でモックに渡された引数をキャプチャし、後で詳細検証する
TEST(OrderServiceMockTest, CapturesNotificationMessageWithSaveArg) {
  MockPaymentGateway payment;
  MockNotifier notifier;
  OrderService service(payment, notifier);

  std::string captured_message;
  EXPECT_CALL(payment, Charge("alice", 800)).WillOnce(Return(true));
  EXPECT_CALL(notifier, Send("alice", _))
      .WillOnce(SaveArg<1>(&captured_message));

  EXPECT_TRUE(service.PlaceOrder({"ORD-777", "alice", 800}));
  EXPECT_EQ(captured_message, "Order ORD-777 confirmed");
}

// 7. Actions: Throw (例外送出) や Invoke (カスタムラムダ実行)
TEST(OrderServiceMockTest, PropagatesPaymentGatewayExceptionAndSkipsNotification) {
  MockPaymentGateway payment;
  StrictMock<MockNotifier> notifier;
  OrderService service(payment, notifier);

  EXPECT_CALL(payment, Charge("alice", 1200))
      .WillOnce(Throw(std::runtime_error("network timeout")));

  EXPECT_THROW(service.PlaceOrder({"ORD-ERR", "alice", 1200}), std::runtime_error);
}

TEST(OrderServiceMockTest, SupportsCustomLogicWithInvokeAndDoAll) {
  MockPaymentGateway payment;
  NiceMock<MockNotifier> notifier;
  OrderService service(payment, notifier);

  int last_amount = 0;
  int total_charged = 0;
  EXPECT_CALL(payment, Charge(_, _))
      .Times(2)
      .WillRepeatedly(DoAll(
          SaveArg<1>(&last_amount),
          Invoke([&total_charged](const std::string& /*user*/, int amount) {
            total_charged += amount;
            return amount <= 5000;
          })));

  const int ok = service.PlaceBulkOrders({
      {"ORD-A", "u1", 3000},
      {"ORD-B", "u2", 6000},
  });

  EXPECT_EQ(ok, 1);
  EXPECT_EQ(total_charged, 9000);
  EXPECT_EQ(last_amount, 6000);
}

}  // namespace
