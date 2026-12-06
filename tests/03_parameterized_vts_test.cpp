#include <gtest/gtest.h>

#include <cstdint>
#include <ostream>
#include <string>

#include "cli_utils.h"
#include "tcp_utils.h"

namespace {

using vts_common::CliResult;
using vts_common::EnvOrDefault;
using vts_common::EnvOrDefaultPort;
using vts_common::RequestLine;
using vts_common::RunCliBinary;

// ============================================================================
// Lesson 3 (パターン2): 値パラメータ化テスト (TEST_P)
//   - 独立 CLI バイナリ (calc_cli_app) と常駐サービス (device_bridge_service) を網羅検証
// ============================================================================

// 例1: 弱いパスワードの網羅チェック (calc_cli_app)
class WeakPasswordVtsTest : public ::testing::TestWithParam<std::string> {};

TEST_P(WeakPasswordVtsTest, RejectsWeakPassword) {
  const CliResult res = RunCliBinary(CALC_CLI_BIN, {"strong_password", GetParam()});
  ASSERT_EQ(res.exit_code, 0);
  EXPECT_EQ(res.stdout_text, "WEAK") << "password='" << GetParam() << "'";
}

INSTANTIATE_TEST_SUITE_P(
    InvalidCases,
    WeakPasswordVtsTest,
    ::testing::Values(
        "",
        "Ab1",
        "abcdefgh",
        "ABCDEFGH",
        "12345678",
        "Abcdefgh",
        "abcdefg1",
        "ABCDEFG1"));

// 例2: 構造体パラメータ + 可読なテスト名 (calc_cli_app shipping)
struct ShippingCase {
  std::string name;
  int weight_grams;
  std::string mode;
  std::string expected_fee;
};

void PrintTo(const ShippingCase& param, std::ostream* os) {
  *os << "{name=" << param.name
      << ", weight=" << param.weight_grams
      << ", mode=" << param.mode
      << ", expected=" << param.expected_fee << "}";
}

class ShippingFeeVtsTest : public ::testing::TestWithParam<ShippingCase> {};

TEST_P(ShippingFeeVtsTest, CalculatesExpectedFeeViaCli) {
  const ShippingCase& tc = GetParam();
  const CliResult res = RunCliBinary(
      CALC_CLI_BIN, {"shipping", std::to_string(tc.weight_grams), tc.mode});
  ASSERT_EQ(res.exit_code, 0) << res.stderr_text;
  EXPECT_EQ(res.stdout_text, tc.expected_fee);
}

INSTANTIATE_TEST_SUITE_P(
    BoundaryAndExpressCases,
    ShippingFeeVtsTest,
    ::testing::Values(
        ShippingCase{"MinWeightRegular", 1, "regular", "300"},
        ShippingCase{"SmallUpperBoundRegular", 500, "regular", "300"},
        ShippingCase{"MediumLowerBoundRegular", 501, "regular", "600"},
        ShippingCase{"MediumUpperBoundRegular", 2000, "regular", "600"},
        ShippingCase{"LargeLowerBoundRegular", 2001, "regular", "1000"},
        ShippingCase{"SmallExpress", 500, "express", "700"},
        ShippingCase{"MediumExpress", 1000, "express", "1000"},
        ShippingCase{"LargeExpress", 3000, "express", "1400"}),
    [](const ::testing::TestParamInfo<ShippingCase>& info) {
      return info.param.name;
    });

// 例3: 常駐サービス (device_bridge_service) に対する境界値テスト
struct SpeedCommandCase {
  std::string name;
  std::string command;
  std::string expected_reply;
};

class BridgeSpeedBoundaryVtsTest : public ::testing::TestWithParam<SpeedCommandCase> {
 protected:
  void SetUp() override {
    bridge_host_ = EnvOrDefault("VTS_BRIDGE_HOST", "127.0.0.1");
    bridge_port_ = EnvOrDefaultPort("VTS_BRIDGE_PORT", 9001);
    ctrl_host_ = EnvOrDefault("VTS_DRIVER_CTRL_HOST", "127.0.0.1");
    ctrl_port_ = EnvOrDefaultPort("VTS_DRIVER_CTRL_PORT", 9003);

    ASSERT_EQ(RequestLine(ctrl_host_, ctrl_port_, "RESET"), "OK");
  }

  std::string bridge_host_;
  std::uint16_t bridge_port_ = 9001;
  std::string ctrl_host_;
  std::uint16_t ctrl_port_ = 9003;
};

TEST_P(BridgeSpeedBoundaryVtsTest, ValidatesSpeedBoundariesOverTcp) {
  const SpeedCommandCase& tc = GetParam();
  EXPECT_EQ(RequestLine(bridge_host_, bridge_port_, tc.command), tc.expected_reply);
}

INSTANTIATE_TEST_SUITE_P(
    SpeedBoundaries,
    BridgeSpeedBoundaryVtsTest,
    ::testing::Values(
        SpeedCommandCase{"MinValidZero", "SET_SPEED:0", "OK SET_SPEED 0"},
        SpeedCommandCase{"NominalValue", "SET_SPEED:1500", "OK SET_SPEED 1500"},
        SpeedCommandCase{"MaxValid3000", "SET_SPEED:3000", "OK SET_SPEED 3000"},
        SpeedCommandCase{"BelowZero", "SET_SPEED:-1", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"AboveMax", "SET_SPEED:3001", "ERR INVALID_COMMAND"},
        SpeedCommandCase{"NonNumeric", "SET_SPEED:abc", "ERR INVALID_COMMAND"}),
    [](const ::testing::TestParamInfo<SpeedCommandCase>& info) {
      return info.param.name;
    });

}  // namespace
