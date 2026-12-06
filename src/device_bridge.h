#pragma once

#include <atomic>
#include <cstdint>
#include <string>
#include <thread>

namespace tutorial {

// 下位デバイスドライバへ渡すコマンド
struct DriverCommand {
  std::string action;
  int value = 0;
};

// 下位デバイスドライバのインターフェース (テスト時は GoogleMock で差し替える)
class DeviceDriver {
 public:
  virtual ~DeviceDriver() = default;
  virtual bool Execute(const DriverCommand& cmd) = 0;
  virtual int ReadStatus() = 0;
};

// 上位から TCP ソケットでコマンドを受け取り、下位の DeviceDriver を呼び出すブリッジ
// (テスト対象 SUT)
class SocketDeviceBridge {
 public:
  explicit SocketDeviceBridge(DeviceDriver& driver);
  ~SocketDeviceBridge();

  SocketDeviceBridge(const SocketDeviceBridge&) = delete;
  SocketDeviceBridge& operator=(const SocketDeviceBridge&) = delete;

  // 127.0.0.1 の指定ポート (0 の場合は OS による自動割り当て) で待ち受けを開始し、
  // 実際に割り当てられたポート番号を返す。
  std::uint16_t Start(std::uint16_t port = 0);

  // 待ち受けスレッドを安全に停止・回収する
  void Stop();

 private:
  void RunServerLoop();
  std::string HandleLine(const std::string& line);

  DeviceDriver& driver_;
  int listen_fd_ = -1;
  std::atomic<bool> running_{false};
  std::thread worker_;
};

}  // namespace tutorial
