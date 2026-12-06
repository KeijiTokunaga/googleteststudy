#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "tcp_utils.h"

namespace {

using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;

// ============================================================================
// Lesson 2 (パターン2): テストフィクスチャ (TEST_F) で常駐サービスの状態を初期化
// ============================================================================
class AccountServiceVtsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    host_ = EnvOrDefault("VTS_ACCOUNT_HOST", "127.0.0.1");
    port_ = EnvOrDefaultPort("VTS_ACCOUNT_PORT", 9004);

    // 各 TEST_F の前に必ずサービスの状態をリセットして初期口座を作る
    ASSERT_EQ(Send("RESET"), "OK")
        << "account_service (" << host_ << ":" << port_
        << ") に接続できません。先にサービスを起動してください。";
    ASSERT_EQ(Send("CREATE Alice 1000"), "OK");
    ASSERT_EQ(Send("CREATE Bob 500"), "OK");
  }

  void TearDown() override {
    try {
      Send("RESET");
    } catch (...) {
    }
  }

  std::string Send(const std::string& command) const {
    return RequestLine(host_, port_, command);
  }

  void ExpectBalances(const std::string& expected_alice,
                      const std::string& expected_bob) const {
    EXPECT_EQ(Send("BALANCE Alice"), "BALANCE " + expected_alice);
    EXPECT_EQ(Send("BALANCE Bob"), "BALANCE " + expected_bob);
  }

  std::string host_;
  std::uint16_t port_ = 9004;
};

TEST_F(AccountServiceVtsTest, StartsWithInitialBalances) {
  ExpectBalances("1000", "500");
}

TEST_F(AccountServiceVtsTest, DepositIncreasesBalance) {
  EXPECT_EQ(Send("DEPOSIT Alice 300"), "OK 1300");
  ExpectBalances("1300", "500");
}

TEST_F(AccountServiceVtsTest, WithdrawRunsIsolatedFromPreviousTest) {
  // 前のテストで入金した 300 は SetUp() の RESET により影響しない
  EXPECT_EQ(Send("WITHDRAW Alice 400"), "OK 600");
  ExpectBalances("600", "500");
}

TEST_F(AccountServiceVtsTest, RejectsOverdraftWithoutChangingBalance) {
  EXPECT_EQ(Send("WITHDRAW Alice 1500"), "ERR INSUFFICIENT_FUNDS");
  ExpectBalances("1000", "500");
}

TEST_F(AccountServiceVtsTest, TransfersFundsBetweenAccounts) {
  EXPECT_EQ(Send("TRANSFER Alice Bob 250"), "OK");
  ExpectBalances("750", "750");
}

TEST_F(AccountServiceVtsTest, FrozenAccountRejectsTransactionsUntilUnfrozen) {
  EXPECT_EQ(Send("FREEZE Alice"), "OK");
  EXPECT_EQ(Send("DEPOSIT Alice 100"), "ERR ACCOUNT_FROZEN");
  EXPECT_EQ(Send("WITHDRAW Alice 100"), "ERR ACCOUNT_FROZEN");
  EXPECT_EQ(Send("TRANSFER Alice Bob 100"), "ERR ACCOUNT_FROZEN");

  EXPECT_EQ(Send("UNFREEZE Alice"), "OK");
  EXPECT_EQ(Send("DEPOSIT Alice 100"), "OK 1100");
}

}  // namespace
