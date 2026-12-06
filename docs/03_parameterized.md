# Lesson 3: 値パラメータ化テスト（`TEST_P`）

- VTS テストコード: [tests/03_parameterized_vts_test.cpp](../tests/03_parameterized_vts_test.cpp)
- テスト対象: [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)

```bash
./scripts/run_vts.sh vts03_parameterized
```

## 1. `TEST_P` で境界値とモック状態を一気に網羅する

`SpeedCommandCase` 構造体に「テスト名」「モックのモード (`ok`/`fail`)」「送信コマンド」「期待応答」を並べるだけで、GoogleTest が 1 ケースずつ独立したテストとして実行・レポートしてくれます。

```bash
./build/vts03_parameterized --gtest_list_tests
```

## 次のステップ

次は [Lesson 4: 3 者連携 & 検証用ソケット](04_service_mock.md) に進みましょう。
