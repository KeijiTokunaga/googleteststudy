#include <gtest/gtest.h>

#include <cstdint>
#include <string>

#include "tcp_utils.h"

namespace {

using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;

// ============================================================================
// Lesson 1: 基本の TEST マクロと各種アサーション (対 device_bridge_service)
// ============================================================================

std::string SendBridge(const std::string& command) {
  const std::string host = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
  const auto port = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
  return RequestLine(host, port, command);
}

// 1. 基本の文字列比較と疎通確認 (EXPECT_EQ, EXPECT_NE, EXPECT_STREQ, EXPECT_STRCASEEQ)
TEST(BridgeBasicsVtsTest, RespondsToPingAndSetSpeed) {
  const std::string ping_reply = SendBridge("PING");
  EXPECT_EQ(ping_reply, "PONG");
  EXPECT_STREQ(ping_reply.c_str(), "PONG");
  EXPECT_STRCASEEQ(ping_reply.c_str(), "pong");

  const std::string speed_reply = SendBridge("SET_SPEED:1200");
  EXPECT_EQ(speed_reply, "OK SET_SPEED 1200");
  EXPECT_NE(speed_reply, "ERR INVALID_COMMAND");
}

// 2. ASSERT_* と EXPECT_* の使い分け
//    先頭が "SPEED " で始まるか ASSERT_EQ で確認してから数値パースへ進む
TEST(BridgeBasicsVtsTest, AssertGuardsBeforeParsingSpeedReply) {
  ASSERT_EQ(SendBridge("SET_SPEED:750"), "OK SET_SPEED 750");

  const std::string reply = SendBridge("GET_SPEED");
  ASSERT_EQ(reply.rfind("SPEED ", 0), 0u) << "想定外の応答形式: " << reply;

  const int actual_speed = std::stoi(reply.substr(6));
  EXPECT_EQ(actual_speed, 750);
  EXPECT_GT(actual_speed, 0);
  EXPECT_LE(actual_speed, 3000);
}

// 3. 異常系 (範囲外・不正フォーマット) のエラー応答確認
TEST(BridgeBasicsVtsTest, RejectsInvalidCommands) {
  EXPECT_EQ(SendBridge("SET_SPEED:-1"), "ERR INVALID_COMMAND");
  EXPECT_EQ(SendBridge("SET_SPEED:3001"), "ERR INVALID_COMMAND");
  EXPECT_EQ(SendBridge("UNKNOWN"), "ERR INVALID_COMMAND");
}

}  // namespace
