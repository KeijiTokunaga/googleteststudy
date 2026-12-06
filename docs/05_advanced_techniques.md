# Lesson 5: 実践テクニック

- VTS テストコード: [tests/05_advanced_vts_test.cpp](../tests/05_advanced_vts_test.cpp)

```bash
./scripts/run_vts.sh vts05_advanced
```

## 1. `AssertionResult` で分かりやすいカスタム判定を作る
`IsOkBridgeReply(const std::string& reply)` のように `::testing::AssertionResult` を返すと、失敗時に実際の応答文字列を分かりやすく表示できます。

## 2. `SCOPED_TRACE` でループ内の失敗箇所を特定する
`SCOPED_TRACE("step=..., speed=...")` を置いておくと、ループ内で失敗したときにどのステップの値で落ちたかが出力されます。

## 3. `RecordProperty()` と `GTEST_SKIP()`
- `RecordProperty("key", "value")`: XML/JSON レポートへメタデータを付与する
- `GTEST_SKIP()`: 条件を満たさないテストを明示的にスキップ記録する

## 仕上げ: ハンズオン演習へ
[exercises/README.md](../exercises/README.md) に挑戦してみましょう！
