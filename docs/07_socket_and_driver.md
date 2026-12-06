# Lesson 7: 上位ソケット通信 × 下位デバイスドライバモックのテスト

- 対応テストコード: [tests/07_socket_driver_test.cpp](../tests/07_socket_driver_test.cpp)
- テスト対象コード: [src/device_bridge.h](../src/device_bridge.h), [src/device_bridge.cpp](../src/device_bridge.cpp)

```bash
./build/lesson07_socket_driver
```

## 1. このサンプルの構成（サンドイッチ検証）

組み込み・ミドルウェア・デーモン開発でよくある、**「上位からソケットで命令を受け取り、下位のデバイスドライバを呼び出す」** コンポーネントをテストする構成です。

```text
[ VTS（テストコード側：TestTcpClient）]
   │ ① 実際に 127.0.0.1 へ TCP で "SET_SPEED:1500\n" を送信
   ▼
[ テスト対象（SocketDeviceBridge）]
   │ ② 別スレッドで受信・解析・バリデーションしてドライバを呼ぶ
   ▼
[ 下位ドライバのモック（MockDeviceDriver）]
   │ ③ 渡された DriverCommand を std::promise で VTS 側へ渡す
   └──▶ VTS 側で「ドライバへ届いた値」と「ソケット返信」の両方を検証！
```

## 2. ハマらないための 4 つのポイント

### ① ポート番号は `0`（自動割り当て）を使う
テストで固定ポート（例: `8080`）を使うと、他プロセスや並列テストと衝突して失敗します。
`Start(0)` で OS に空きポートを選ばせ、`getsockname()` で割り当てられたポート番号を `TestTcpClient` に渡すのが定石です。

### ② 下位ドライバへの呼び出し値は `std::promise` / `std::future` で受け取る
別スレッドで `SocketDeviceBridge` が動くため、`sleep` で待つのではなく、`MockDeviceDriver` の `Invoke` 内で `promise.set_value(cmd)` を呼び、テスト本体（VTS）側で `future.wait_for(2s)` します。
これにより **普段は数ミリ秒で終わり、未呼び出しバグのときだけタイムアウト失敗する** テストになります。

### ③ `StrictMock` で「不正コマンド時にドライバを呼ばない」ことを保証する
`SET_SPEED:9999` のような危険な値や不正フォーマットを受け取ったときに、下位ドライバ（ハードウェア）を絶対に叩かないことを `StrictMock<MockDeviceDriver>` で検証しています。

### ④ `TearDown()` で必ずスレッドを停止 (`Stop()`) する
テスト関数が終わって `mock_driver_` や `called_promise` が破棄される前に、必ず `bridge_->Stop()`（`join()`）を完了させます。これで終了時のクラッシュを防げます。

## 3. モジュール分割の別解（さらに単体テストを軽くしたい場合）

今回のように実際のループバック TCP ソケットを通すテストは結合度が高く安心感がある一方、**「コマンド解析ロジックだけ」** を大量にテストしたい場合は、プロトコル解析関数（`HandleLine` 相当）をソケットから切り離して `TEST_P` でテストし、ソケット通信部分は数本のスモークテストに絞るのも実務でよく使われます。
