#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <future>
#include <memory>
#include <stdexcept>
#include <string>

#include "device_bridge.h"

namespace {

using ::testing::_;
using ::testing::Invoke;
using ::testing::Return;
using ::testing::StrictMock;

using tutorial::DeviceDriver;
using tutorial::DriverCommand;
using tutorial::SocketDeviceBridge;

// ============================================================================
// Lesson 7: 上位 (TCP ソケット) ↔ テスト対象 ↔ 下位 (デバイスドライバモック)
// ============================================================================

// 下位デバイスドライバのモック
class MockDeviceDriver : public DeviceDriver {
 public:
  MOCK_METHOD(bool, Execute, (const DriverCommand& cmd), (override));
  MOCK_METHOD(int, ReadStatus, (), (override));
};

// VTS 側のテスト用 TCP クライアント (RAII で確実にソケットを閉じる)
class TestTcpClient {
 public:
  explicit TestTcpClient(std::uint16_t port) {
    fd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd_ < 0) {
      throw std::runtime_error("Failed to create client socket");
    }

    timeval tv{};
    tv.tv_sec = 2;
    ::setsockopt(fd_, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(port);

    if (::connect(fd_, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
      ::close(fd_);
      fd_ = -1;
      throw std::runtime_error("Failed to connect to bridge");
    }
  }

  ~TestTcpClient() {
    if (fd_ >= 0) {
      ::close(fd_);
    }
  }

  std::string SendAndReceiveLine(const std::string& message) const {
    const std::string payload = message + "\n";
    std::size_t sent = 0;
    while (sent < payload.size()) {
      const ssize_t n = ::send(fd_, payload.data() + sent, payload.size() - sent, 0);
      if (n <= 0) {
        throw std::runtime_error("Failed to send payload");
      }
      sent += static_cast<std::size_t>(n);
    }

    std::string response;
    char ch = '\0';
    while (true) {
      const ssize_t n = ::recv(fd_, &ch, 1, 0);
      if (n <= 0) {
        throw std::runtime_error("Failed or timed out waiting for response");
      }
      if (ch == '\n') {
        break;
      }
      response.push_back(ch);
    }
    return response;
  }

 private:
  int fd_ = -1;
};

// 各テストの前にブリッジを起動し、終了前に必ず停止するフィクスチャ
class SocketDeviceBridgeTest : public ::testing::Test {
 protected:
  void SetUp() override {
    bridge_ = std::make_unique<SocketDeviceBridge>(mock_driver_);
    // ポート 0 を指定し、OS に空きポートを自動割り当てさせる (並列実行でも衝突しない)
    port_ = bridge_->Start(0);
  }

  void TearDown() override {
    // ローカル変数が破棄される前に、必ず待ち受けスレッドを停止 (join) する
    bridge_->Stop();
    bridge_.reset();
  }

  StrictMock<MockDeviceDriver> mock_driver_;
  std::unique_ptr<SocketDeviceBridge> bridge_;
  std::uint16_t port_ = 0;
};

// 1. VTS からソケット送信 → 非同期でドライバモックが呼ばれ、渡された値を VTS 側で検証
TEST_F(SocketDeviceBridgeTest, ForwardsSetSpeedFromSocketToDriverAsynchronously) {
  std::promise<DriverCommand> called_promise;
  auto called_future = called_promise.get_future();

  // 下位ドライバが呼ばれたら、渡された DriverCommand を promise 経由で VTS 側へ持ち帰る
  EXPECT_CALL(mock_driver_, Execute(_))
      .WillOnce(Invoke([&](const DriverCommand& cmd) {
        called_promise.set_value(cmd);
        return true;
      }));

  TestTcpClient vts_client(port_);
  const std::string reply = vts_client.SendAndReceiveLine("SET_SPEED:1500");

  // 非同期スレッドからドライバが呼ばれるまで最大 2 秒待つ (呼ばれたら即進む)
  ASSERT_EQ(called_future.wait_for(std::chrono::seconds(2)),
            std::future_status::ready)
      << "タイムアウト：下位ドライバが呼び出されませんでした";

  // 下位ドライバに渡された値を VTS 側で検証
  const DriverCommand actual = called_future.get();
  EXPECT_EQ(actual.action, "SET_SPEED");
  EXPECT_EQ(actual.value, 1500);

  // 上位ソケットへ返された応答も検証
  EXPECT_EQ(reply, "OK SET_SPEED 1500");
}

// 2. 下位ドライバから読み取ったステータスが上位ソケットへ正しく返ることを検証
TEST_F(SocketDeviceBridgeTest, ReturnsDriverStatusOverSocket) {
  EXPECT_CALL(mock_driver_, ReadStatus())
      .Times(1)
      .WillOnce(Return(42));

  TestTcpClient vts_client(port_);
  EXPECT_EQ(vts_client.SendAndReceiveLine("GET_STATUS"), "STATUS 42");
}

// 3. 下位ドライバが失敗を返した場合、エラー応答がソケットへ返ることを検証
TEST_F(SocketDeviceBridgeTest, ReportsErrorWhenDriverExecutionFails) {
  EXPECT_CALL(mock_driver_, Execute(_))
      .Times(1)
      .WillOnce(Return(false));

  TestTcpClient vts_client(port_);
  EXPECT_EQ(vts_client.SendAndReceiveLine("SET_SPEED:800"), "ERR DRIVER_FAILED");
}

// 4. 範囲外・不正コマンドのとき、下位ドライバが絶対に呼ばれないことを検証 (StrictMock)
TEST_F(SocketDeviceBridgeTest, RejectsInvalidCommandsWithoutCallingDriver) {
  // StrictMock を使っているため、万一 driver_ が呼ばれると即テスト失敗になる
  TestTcpClient vts_client(port_);
  EXPECT_EQ(vts_client.SendAndReceiveLine("SET_SPEED:9999"), "ERR INVALID_COMMAND");
  EXPECT_EQ(vts_client.SendAndReceiveLine("SET_SPEED:-10"), "ERR INVALID_COMMAND");
  EXPECT_EQ(vts_client.SendAndReceiveLine("UNKNOWN"), "ERR INVALID_COMMAND");
}

}  // namespace
