# Lesson 2: テストフィクスチャ（`TEST_F` でサービス状態を初期化）

- VTS テストコード: [tests/02_fixtures_vts_test.cpp](../tests/02_fixtures_vts_test.cpp)
- テスト対象: [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)

```bash
./scripts/run_vts.sh vts02_fixtures
```

## 1. 常駐サービスの「状態汚染」を防ぐ

`device_bridge_service` は現在設定中の速度（`current_speed`）を内部に記憶しています。
`TEST_F` の `SetUp()` の中で毎回 `device_bridge_service` と `mock_driver_service` の両方に `RESET` を送ることで、前のテストの影響を受けずにどのテストも `SPEED 0` から始められます。

## 次のステップ

次は [Lesson 3: 値パラメータ化テスト](03_parameterized.md) に進みましょう。
