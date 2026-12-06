# Lesson 4: 3 者連携 & 検証用ソケット（VTS × テスト対象 × Mock）

- VTS テストコード: [tests/04_service_mock_vts_test.cpp](../tests/04_service_mock_vts_test.cpp)
- テスト対象: [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)
- 下位モック: [targets/mock_driver_service.cpp](../targets/mock_driver_service.cpp)

```bash
./scripts/run_vts.sh vts04_service_mock
```

## 1. 全体構成

```text
[ ① VTS (vts04_service_mock) ]
   │  SetUp(): 検証用ソケット (report_server_) を開き、mock_driver_service (:9003) に登録
   │
   │ (表のルート :9001) "SET_SPEED:1500"
   ▼
[ ② テスト対象 (device_bridge_service :9001) ]
   │  範囲検証 (0..3000) のあと、:9002 へ "EXEC SET_SPEED 1500" を転送
   ▼
[ ③ Mock (mock_driver_service :9002 / 制御 :9003) ]
   ├──▶ (裏のルート) VTS の検証用ソケットへ "EXEC SET_SPEED 1500" を報告！
   └──▶ (表の応答) "OK" → テスト対象 → VTS へ "OK SET_SPEED 1500"
```

## 2. このレッスンで確認している 4 パターン

1. `SET_SPEED:1500` がモックまで届き、検証用ソケットに `"EXEC SET_SPEED 1500"` が報告されること
2. `SET_STATUS 42` で設定したモックの値が、`GET_STATUS` 経由で VTS に `"STATUS 42"` として返ること
3. `SET_MODE fail` のとき、`ERR DRIVER_FAILED` が返ること
4. `SET_SPEED:9999` などの不正コマンドのとき、下位モックへ一切届かないこと

## 次のステップ

次は [Lesson 5: 実践テクニック](05_advanced_techniques.md) に進みましょう。
