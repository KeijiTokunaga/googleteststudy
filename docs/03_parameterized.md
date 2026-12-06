# Lesson 3: 値パラメータ化テスト（`TEST_P`）

- VTS テストコード: [tests/03_parameterized_vts_test.cpp](../tests/03_parameterized_vts_test.cpp)
- テスト対象: [targets/calc_cli_app.cpp](../targets/calc_cli_app.cpp), [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)

```bash
./scripts/run_vts.sh vts03_parameterized
```

## 1. `TEST_P` で大量の入力バリエーションをテストする

`TEST_P` を使うと、CLI コマンドやソケットコマンドの境界値・異常系パターンを「表データ」として並べるだけで、GoogleTest が 1 ケースずつ独立したテストとして実行・レポートしてくれます。

- **`WeakPasswordVtsTest`**: `::testing::Values(...)` で弱いパスワード 8 パターンを網羅
- **`ShippingFeeVtsTest`**: 構造体 `ShippingCase` + `PrintTo` + カスタム名前生成ラムダで可読性の高いテスト名を生成
- **`BridgeSpeedBoundaryVtsTest`**: `TestWithParam` を継承したフィクスチャの `SetUp()` で `RESET` し、常駐サービス `device_bridge_service` の境界値（`0`, `1500`, `3000`, `-1`, `3001`, `abc`）を TCP 越しに検証

```bash
./build/vts03_parameterized --gtest_list_tests
```

## 次のステップ

次は [Lesson 4: 3 サービス連携 & モックサービス](04_service_mock.md) に進みましょう。
