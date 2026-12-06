# Lesson 5: 実践テクニック & CLI 活用

- 対応テストコード: [tests/05_advanced_techniques_test.cpp](../tests/05_advanced_techniques_test.cpp)

```bash
./build/lesson05_advanced_techniques
```

## 1. `AssertionResult` で分かりやすいカスタム検証関数を作る

単純に `bool` を返すヘルパー関数を `EXPECT_TRUE(IsEven(7))` のように呼ぶと、失敗時に `Expected: true, Actual: false` しか出ません。
`::testing::AssertionResult` を返すと、失敗理由を詳細に出力できます。

```cpp
::testing::AssertionResult IsEvenNumber(int n) {
  if (n % 2 == 0) {
    return ::testing::AssertionSuccess() << n << " は偶数です";
  }
  return ::testing::AssertionFailure() << n << " は奇数です (偶数であるべき)";
}
```

## 2. カスタムマッチャー (`MATCHER` / `MATCHER_P`)

GoogleMock の `MATCHER` / `MATCHER_P` マクロを使うと、`Not(...)` や `Each(...)` など既存マッチャーと自在に合成できるカスタムマッチャーを数行で作れます。

```cpp
MATCHER_P(IsMultipleOf, factor, "") {
  return arg % factor == 0;
}

EXPECT_THAT(evens, Each(IsMultipleOf(2)));
```

## 3. `SCOPED_TRACE` で失敗時の文脈を残す

ヘルパー関数やループ内で `EXPECT_*` が失敗した場合、行番号だけでは「何回目のループ（どの入力）で落ちたのか」がわかりにくくなります。
`SCOPED_TRACE(...)` をスコープに置いておくと、そのスコープ内で失敗が発生したときだけ自動的にスタックトレースへ文脈が追加されます（成功時は何も出力されません）。

```cpp
for (std::size_t i = 0; i < cases.size(); ++i) {
  SCOPED_TRACE("case index = " + std::to_string(i));
  VerifyAdditionPair(cases[i].a, cases[i].b, cases[i].expected);
}
```

## 4. Death Test (`EXPECT_DEATH`)

アサーション失敗や `std::abort()` / `std::exit()` でプロセスが異常終了することを検証するのが **Death Test** です。
GoogleTest は内部で子プロセスを起動（POSIX では `fork` 等）してクラッシュを安全に捕捉し、標準エラー出力 (`stderr`) が指定した正規表現に一致するかを検証します。

```cpp
TEST(CalculatorDeathTest, AbortsWhenValueIsNotPositive) {
  EXPECT_DEATH(Calculator::RequirePositiveOrDie(0), "value must be positive, got 0");
}
```

> **重要規約**: Death Test を含むテストスイート名は必ず `DeathTest` で終わらせてください（例: `CalculatorDeathTest`）。GoogleTest は `*DeathTest` スイートを他のマルチスレッドテストより先に安全に実行するよう特別扱いします。

## 5. `GTEST_SKIP()` と `RecordProperty()`

- `GTEST_SKIP() << "理由";`: 外部環境や OS 条件を満たさないテストを「失敗」でも「無言のパス」でもなく、明示的に **SKIPPED** として記録できます。
- `RecordProperty("key", "value")`: `--gtest_output=xml:...` や `json:...` 出力にカスタムメタデータを埋め込めます。

## 6. 実務でよく使う CLI オプション

```bash
# 失敗したテストだけ絞り込んで再実行
./build/lesson05_advanced_techniques --gtest_filter="AdvancedTechniquesTest.*"

# フレーキーテスト対策 (順序シャッフル + 繰り返し実行)
./build/lesson05_advanced_techniques --gtest_shuffle --gtest_repeat=3

# JSON 形式でテスト結果を保存
./build/lesson05_advanced_techniques --gtest_output=json:build/lesson05.json
```

## 仕上げ: ハンズオン演習に挑戦しよう

ひと通り読み終えたら、[exercises/README.md](../exercises/README.md) に従って自分の手でテストを書いてみましょう！
