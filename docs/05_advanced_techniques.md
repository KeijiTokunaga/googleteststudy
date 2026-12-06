# Lesson 5: 実践テクニック（カスタム判定・Death Test・CLI フラグ）

- VTS テストコード: [tests/05_advanced_vts_test.cpp](../tests/05_advanced_vts_test.cpp)

```bash
./scripts/run_vts.sh vts05_advanced
```

## 1. `AssertionResult` で分かりやすいカスタム検証関数を作る
`IsOkReply(const std::string& reply)` のように `::testing::AssertionResult` を返すヘルパーを作ると、サービス応答が想定外だったときに実際の応答文字列を綺麗に表示できます。

## 2. `SCOPED_TRACE` でループ内の失敗箇所を特定する
`SCOPED_TRACE("case index = " + std::to_string(i));` を置いておくと、CLI テストをループで回している途中で失敗したときに、何番目のケースで落ちたかが一目でわかります。

## 3. Death Test (`EXPECT_DEATH`) で外部バイナリの異常終了を検証する
テスト対象バイナリ `calc_cli_app require_positive 0` が `std::abort()` で異常終了し、標準エラー出力に `"value must be positive, got 0"` を出すことを検証しています。

```cpp
TEST(CalcCliDeathTest, AbortsWhenValueIsNotPositive) {
  EXPECT_DEATH(
      {
        ::execl(CALC_CLI_BIN, CALC_CLI_BIN, "require_positive", "0", nullptr);
        ::_exit(0);
      },
      "value must be positive, got 0");
}
```

> **規約**: Death Test を含むテストスイート名は必ず `DeathTest` で終わらせます。

## 4. `GTEST_SKIP()` と `RecordProperty()`
- `GTEST_SKIP()`: 条件を満たさないテストを明示的にスキップ記録する
- `RecordProperty("key", "value")`: `--gtest_output=xml:...` や `json:...` にメタデータを付与する

## 仕上げ: ハンズオン演習へ
[exercises/README.md](../exercises/README.md) に挑戦してみましょう！
