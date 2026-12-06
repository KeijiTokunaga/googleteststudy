#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>
#include <string>

#include "bank_account.h"

namespace {

using ::testing::ElementsAre;
using tutorial::BankAccount;

// ============================================================================
// Lesson 2: テストフィクスチャ (TEST_F / SetUp / TearDown / SetUpTestSuite)
// ============================================================================

// 複数のテストで共通する初期状態・ヘルパー関数をフィクスチャクラスにまとめる。
// GoogleTest は各 TEST_F ごとに新しいフィクスチャインスタンスを生成するため、
// テスト間の状態汚染が起きない。
class BankAccountTest : public ::testing::Test {
 protected:
  // テストスイート全体で最初に1回だけ呼ばれる (重い共有リソースの初期化など)
  static void SetUpTestSuite() {
    shared_bank_code_ = "JP-001";
  }

  // テストスイート全体で最後に1回だけ呼ばれる
  static void TearDownTestSuite() {
    shared_bank_code_.clear();
  }

  // 各 TEST_F の直前に毎回呼ばれる
  void SetUp() override {
    alice_ = std::make_unique<BankAccount>("Alice", 1000);
    bob_ = std::make_unique<BankAccount>("Bob", 500);
  }

  // 各 TEST_F の直後に毎回呼ばれる (必要な後片付けがあればここに書く)
  void TearDown() override {
    alice_.reset();
    bob_.reset();
  }

  // フィクスチャ内にヘルパーメソッドを用意するとテストが読みやすくなる
  void ExpectBalances(int expected_alice, int expected_bob) const {
    EXPECT_EQ(alice_->Balance(), expected_alice);
    EXPECT_EQ(bob_->Balance(), expected_bob);
  }

  static std::string shared_bank_code_;
  std::unique_ptr<BankAccount> alice_;
  std::unique_ptr<BankAccount> bob_;
};

std::string BankAccountTest::shared_bank_code_;

TEST_F(BankAccountTest, StartsWithInitialBalanceAndHistory) {
  EXPECT_EQ(shared_bank_code_, "JP-001");
  EXPECT_EQ(alice_->Owner(), "Alice");
  ExpectBalances(1000, 500);
  EXPECT_THAT(alice_->History(), ElementsAre("OPEN:1000"));
}

TEST_F(BankAccountTest, DepositIncreasesBalanceAndRecordsHistory) {
  alice_->Deposit(300);

  EXPECT_EQ(alice_->Balance(), 1300);
  EXPECT_THAT(alice_->History(), ElementsAre("OPEN:1000", "DEPOSIT:300"));
}

TEST_F(BankAccountTest, WithdrawDecreasesBalance) {
  // 前のテストでの Deposit(300) はこのテストに影響しない (毎回 SetUp される)
  alice_->Withdraw(400);

  EXPECT_EQ(alice_->Balance(), 600);
  EXPECT_THAT(alice_->History(), ElementsAre("OPEN:1000", "WITHDRAW:400"));
}

TEST_F(BankAccountTest, WithdrawMoreThanBalanceThrowsWithoutChangingBalance) {
  EXPECT_THROW(alice_->Withdraw(1500), std::runtime_error);
  EXPECT_EQ(alice_->Balance(), 1000);
}

TEST_F(BankAccountTest, TransferMovesFundsBetweenAccounts) {
  alice_->TransferTo(*bob_, 250);

  ExpectBalances(750, 750);
}

TEST_F(BankAccountTest, FrozenAccountRejectsTransactionsUntilUnfrozen) {
  alice_->Freeze();
  EXPECT_TRUE(alice_->IsFrozen());
  EXPECT_THROW(alice_->Deposit(100), std::runtime_error);
  EXPECT_THROW(alice_->Withdraw(100), std::runtime_error);
  EXPECT_THROW(alice_->TransferTo(*bob_, 100), std::runtime_error);

  alice_->Unfreeze();
  EXPECT_FALSE(alice_->IsFrozen());
  EXPECT_NO_THROW(alice_->Deposit(100));
  EXPECT_EQ(alice_->Balance(), 1100);
}

}  // namespace
