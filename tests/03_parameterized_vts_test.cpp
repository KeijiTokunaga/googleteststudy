#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>

#include "tcp_utils.h"

namespace {

using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;

// ============================================================================
// Lesson 3: 値パラメータ化テスト (TEST_P) で境界値・異常系を網羅
// ============================================================================
struct SpeedCommandCase {
  std::string name;
  std::string driver_mode;
  std::string command;
  std::string expected_reply;
};

void PrintTo(const SpeedCommandCase& param, std::ostream* os) {
  *os << "{name=" << param.name
      << ", mode=" << param.driver_mode
      << ", cmd='" << param.command << "'"
      << ", expected='" << param.expected_reply << "'}";
}

class BridgeSpeedBoundaryVtsTest : public ::testing::TestWithParam<SpeedCommandCase> {
 protected:
  void SetUp() override {
    bridge_host_ = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
    bridge_port_ = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
    ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);

    ASSERT_EQ(RequestLine(ctrl_host_, ctrl_port_, "RESET"), "OK");
    ASSERT_EQ(RequestLine(bridge_host_, bridge_port_, "RESET"), "OK");
  }

  std::string bridge_host_;
  std::uint16_t bridge_port_ = 9001;
  std::string ctrl_host_;
  std::uint16_t ctrl_port_ = 9003;
};

TEST_P(BridgeSpeedBoundaryVtsTest, ValidatesCommandAndDriverModeOverTcp) {
  const SpeedCommandCase& tc = GetParam();
  ASSERT_EQ(RequestLine(ctrl_host_, ctrl_port_, "SET_MODE " + tc.driver_mode), "OK");
  EXPECT_EQ(RequestLine(bridge_host_, bridge_port_, tc.command), tc.expected_reply);
}

INSTANTIATE_TEST_SUITE_P(
    SpeedBoundaries,
    BridgeSpeedBoundaryVtsTest,
    ::testing::Values(
        SpeedCommandCase{"MinValidZero", "ok", "SET_SPEED:0", "OK SET_SPEED 0"},
        SpeedCommandCase{"NominalValue", "ok", "SET_SPEED:1500", "OK SET_SPEED 1500"},
        SpeedCommandCase{"MaxValid3000", "ok", "SET_SPEED:3000", "OK SET_SPEED 3000"},
        SpeedCommandCase{"BelowZero", "ok", "SET_SPEED:-1", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"AboveMax", "ok", "SET_SPEED:3001", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"EmptyValue", "ok", "SET_SPEED:", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"NonNumeric", "ok", "SET_SPEED:abc", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"ValidCommandDriverError", "fail", "SET_SPEED:1000", "ERR DRIVER_FAILED"}),
    [](const ::testing::TestParamInfo<SpeedCommandCase>& info) {
      return info.param.name;
    });

}  // namespace
