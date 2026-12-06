# Lesson 8: サービスとして常駐起動する 3 プロセス連携テスト

- VTS テストコード: [tests/08_multiprocess_vts_test.cpp](../tests/08_multiprocess_vts_test.cpp)
- ターゲットサービス: [multiprocess/target_app_proc.cpp](../multiprocess/target_app_proc.cpp)
- 下位モックサービス: [multiprocess/mock_driver_app.cpp](../multiprocess/mock_driver_app.cpp)
- `systemd` サービスファイル:
  - [multiprocess/services/mock-driver.service](../multiprocess/services/mock-driver.service)
  - [multiprocess/services/target-app.service](../multiprocess/services/target-app.service)
  - [multiprocess/services/vts-runner.service](../multiprocess/services/vts-runner.service)
- ローカル/コンテナ検証スクリプト: [multiprocess/service_ctl.sh](../multiprocess/service_ctl.sh), [multiprocess/run_services_test.sh](../multiprocess/run_services_test.sh)

## 1. 全体構成（VTS は既存サービスに接続するだけ）

`fork()` / `execv()` で VTS の中から子プロセスを起動するのではなく、**サービスの起動・停止は外側（`systemd` や CTest / 起動スクリプト）に任せ**、VTS（`lesson08_vts_runner`）は純粋にソケット通信と検証だけに集中します。

```text
[ 外側: systemd (.service) / CTest Fixture / service_ctl.sh ]
   │ ① 先に mock_driver_app と target_app_proc を常駐サービスとして起動
   ▼
[ ① lesson08_vts_runner (VTS：GoogleTest 内蔵) ]
   │  SetUp():
   │   ・検証用ソケット (report_port) を開く
   │   ・mock_driver_app の制御ポート (:9003) へ RESET + SET_REPORT_TARGET を送信
   │
   │  (表のルート :9001) TCP: "SET_SPEED:1500"
   ▼
[ ② target_app_proc (常駐サービス :9001) ]
   │  範囲チェック (0..3000) 後、:9002 へ TCP: "EXEC SET_SPEED 1500"
   ▼
[ ③ mock_driver_app (常駐サービス :9002 / 制御 :9003) ]
   ├──▶ (裏のルート) VTS の検証用ソケットへ "EXEC SET_SPEED 1500" を報告！
   └──▶ (表の応答) "OK" → target_app_proc → VTS へ "OK SET_SPEED 1500"
```

## 2. 動かし方

### パターン A: スクリプト / CTest で試す（macOS・コンテナ共通）

```bash
# CTest が自動でサービス起動 (vts_services_setup) -> VTS テスト -> 停止 (vts_services_cleanup) を実行
ctest --test-dir build --output-on-failure

# または Lesson 8 だけをサービス起動付きで実行
./multiprocess/run_services_test.sh
```

### パターン B: `systemd` がある Linux 環境でサービスファイルから起動する

```bash
# 1. バイナリと .service ファイルを配置
sudo cp build/mock_driver_app build/target_app_proc build/lesson08_vts_runner /usr/local/bin/
sudo cp multiprocess/services/*.service /etc/systemd/system/
sudo systemctl daemon-reload

# 2. 常駐サービスを起動 (target-app は Requires=mock-driver.service により連動起動)
sudo systemctl start target-app.service

# 3. VTS を実行 (手動実行 or vts-runner.service として実行)
/usr/local/bin/lesson08_vts_runner
# または: sudo systemctl start vts-runner.service
```

## 3. 常駐モックサービスの制御プロトコル (`--control-port 9003`)

サービスをテストのたびに再起動せずに済むよう、`mock_driver_app` は制御ポートで以下のコマンドを受け付けます。

- `RESET`: 状態を初期化 (`driver_mode = ok`, 報告先クリア)
- `SET_MODE ok` / `SET_MODE fail`: 正常応答 / エラー応答を切り替え
- `SET_REPORT_TARGET <host> <port>`: 検証用ソケットの送信先を登録
