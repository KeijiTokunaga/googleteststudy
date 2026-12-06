# Lesson 1: GoogleTest の基本とアサーション（CLI バイナリ検証）

- VTS テストコード: [tests/01_basics_vts_test.cpp](../tests/01_basics_vts_test.cpp)
- テスト対象バイナリ: [targets/calc_cli_app.cpp](../targets/calc_cli_app.cpp)

```bash
./build/vts01_basics
```

## 1. パターン2におけるテストの基本

テスト対象（`calc_cli_app`）は GoogleTest を一切含まない独立した実行ファイルです。
VTS 側（`vts01_basics`）は `RunCliBinary(CALC_CLI_BIN, {"add", "2", "3"})` で別プロセスとして対象バイナリを起動し、**終了コード (`exit_code`)・標準出力 (`stdout_text`)・標準エラー出力 (`stderr_text`)** を GoogleTest のアサーションで検証します。

## 2. `ASSERT_*` と `EXPECT_*` の使い分け

CLI の実行結果を数値変換（`std::stoi` / `std::stod`）する前に、まず終了コードが `0` であることを `ASSERT_EQ` で確認します。

```cpp
const CliResult div_res = RunCliBinary(CALC_CLI_BIN, {"divide", "1", "2"});
ASSERT_EQ(div_res.exit_code, 0) << "stderr: " << div_res.stderr_text;
EXPECT_DOUBLE_EQ(std::stod(div_res.stdout_text), 0.5);
```

- `ASSERT_*`: 失敗したらそのテスト関数を即中断（前提条件のガード）
- `EXPECT_*`: 失敗を記録して後続のアサーションも続行

## 3. よく使うアサーション

- **整数・真偽**: `EXPECT_EQ`, `EXPECT_NE`, `EXPECT_GT`, `EXPECT_LE`, `EXPECT_TRUE`, `EXPECT_FALSE`
- **浮動小数点**: `EXPECT_DOUBLE_EQ`, `EXPECT_NEAR(actual, expected, abs_error)`
- **文字列**: `EXPECT_EQ` (`std::string`), `EXPECT_STREQ` / `EXPECT_STRCASEEQ` (`const char*`)

## 次のステップ

次は [Lesson 2: テストフィクスチャ](02_fixtures.md) で、常駐サービスに対してテストごとに初期状態を作り直す方法を学びましょう。
