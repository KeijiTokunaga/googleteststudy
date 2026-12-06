# Lesson 4: 常駐サービス連携 & モックサービス検証

- VTS テストコード: [tests/04_service_mock_vts_test.cpp](../tests/04_service_mock_vts_test.cpp)
- ターゲットサービス: [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)
- モックサービス: [targets/mock_driver_service.cpp](../targets/mock_driver_service.cpp)

```bash
./scripts/run_vts.sh vts04_service_mock
```

## 1. 全体構成（3 つの独立プロセスが TCP で連携）

```text
[ ① vts04_service_mock (VTS：GoogleTest) ]
   │  SetUp():
   │   ・検証用ソケット (report_server_) を開く
   │   ・mock_driver_service (:9003) へ RESET + SET_REPORT_TARGET を送信
   │
   │ (表のルート :9001) "SET_SPEED:1500"
   ▼
[ ② device_bridge_service (:9001) ]
   │  範囲検証 (0..3000) のあと、:9002 へ "EXEC SET_SPEED 1500" を転送
   ▼
[ ③ mock_driver_service (:9002 / 制御 :9003) ]
   ├──▶ (裏のルート) VTS の検証用ソケットへ "EXEC SET_SPEED 1500" を報告！
   └──▶ (表の応答) "OK" → device_bridge_service → VTS へ "OK SET_SPEED 1500"
```

## 2. ポイント

- **VTS はプロセス起動 (`fork`/`exec`) を持たない**: 起動と停止は `systemd`（`services/*.service`）や CTest / `scripts/service_ctl.sh` が担当し、VTS は既存サービスへの接続・検証だけに専念します。
- **制御ポート (`:9003`) でモックの挙動をテストごとに切り替え**: `SET_MODE fail` を送ることで、サービスを再起動せずにドライバ異常時のテストができます。
- **検証用ソケットで「下位へ本当に届いたか／届いていないか」を判定**: 不正値（`SET_SPEED:9999`）のときは `WaitForDriverReport` が何も受け取らないことを検証します。

## 次のステップ

次は [Lesson 5: 実践テクニック](05_advanced_techniques.md) に進みましょう。
