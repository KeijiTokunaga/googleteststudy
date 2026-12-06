# Lesson 1: GoogleTest の基本とアサーション

- 対応テストコード: [tests/01_basics_test.cpp](../tests/01_basics_test.cpp)
- テスト対象コード: [src/calculator.h](../src/calculator.h), [src/calculator.cpp](../src/calculator.cpp)

```bash
./build/lesson01_basics
```

## 1. テストの最小構成 (`TEST` マクロ)

GoogleTest の最も基本的なテストは `TEST(テストスイート名, テスト名)` で定義します。

```cpp
TEST(CalculatorBasicsTest, PerformsBasicArithmetic) {
  EXPECT_EQ(Calculator::Add(2, 3), 5);
}
```

- **第1引数（テストスイート名）**: 関連するテストをグループ化する名前（例: 対象クラス名や機能名）
- **第2引数（テスト名）**: 何を検証するテストかがわかる具体的な名前
- **命名の注意点**: テストスイート名・テスト名にアンダースコア `_` は使わないのが GoogleTest の公式規約です（内部で自動生成される C++ シンボル名と衝突する可能性があるため）。`CamelCase` を使いましょう。

## 2. `EXPECT_*` と `ASSERT_*` の使い分け

GoogleTest のアサーションには `EXPECT_*` 系と `ASSERT_*` 系の 2 種類があります。

| 種類 | 失敗時の動作 | 使いどころ |
|---|---|---|
| `EXPECT_*` | 失敗を記録し、**同じテスト関数の続きを実行する** | 基本はこちらを使う。1回の実行で複数の問題点をまとめて把握できる |
| `ASSERT_*` | 失敗を記録し、**即座にテスト関数を `return` する** | 後続処理がクラッシュする前提条件チェック（ポインタの非 NULL、配列サイズなど） |

```cpp
const std::vector<int> evens = Calculator::FilterEven({1, 2, 3, 4, 5, 6});
ASSERT_EQ(evens.size(), 3u) << "偶数は3つ抽出されるはずです";
EXPECT_EQ(evens[0], 2);
EXPECT_EQ(evens[1], 4);
EXPECT_EQ(evens[2], 6);
```

> **ポイント**: `<<` 演算子で失敗時の補足メッセージを追加できます。テストが落ちたときに原因を素早く特定するのに有効です。

## 3. よく使うアサーション一覧

### 真偽・比較
- `EXPECT_TRUE(cond)` / `EXPECT_FALSE(cond)`
- `EXPECT_EQ(a, b)` (`==`), `EXPECT_NE(a, b)` (`!=`)
- `EXPECT_LT(a, b)` (`<`), `EXPECT_LE(a, b)` (`<=`)
- `EXPECT_GT(a, b)` (`>`), `EXPECT_GE(a, b)` (`>=`)

### 浮動小数点数
浮動小数点数は丸め誤差があるため、`EXPECT_EQ` ではなく専用マクロを使います。
- `EXPECT_FLOAT_EQ(a, b)` / `EXPECT_DOUBLE_EQ(a, b)`: 4 ULP 以内の差を許容
- `EXPECT_NEAR(a, b, abs_error)`: 絶対誤差 `abs_error` 以内であることを検証

```cpp
EXPECT_DOUBLE_EQ(Calculator::Divide(1.0, 2.0), 0.5);
EXPECT_NEAR(Calculator::CircleArea(2.0), 12.56637, 1e-4);
```

### 文字列
- `std::string` 同士の比較は `EXPECT_EQ` が使えます。
- C 文字列 (`const char*`) に `EXPECT_EQ` を使うと**ポインタアドレスの比較**になってしまうため、`EXPECT_STREQ` / `EXPECT_STRCASEEQ` を使います。

### 例外
- `EXPECT_THROW(statement, exception_type)`: 指定した型の例外が投げられること
- `EXPECT_ANY_THROW(statement)`: 何らかの例外が投げられること
- `EXPECT_NO_THROW(statement)`: 例外が投げられないこと

### コンテナ・文字列の高度な検証 (`EXPECT_THAT`)
`<gmock/gmock.h>` をインクルードすると、`EXPECT_THAT(value, matcher)` で非常に読みやすいアサーションが書けます。

```cpp
EXPECT_THAT(Calculator::FilterEven({1, 2, 3, 4}), ElementsAre(2, 4));
EXPECT_THAT(Calculator::FilterEven({1, 3, 5}), IsEmpty());
EXPECT_THAT(receipt, HasSubstr("450 yen"));
```

## 次のステップ

次は [Lesson 2: テストフィクスチャ](02_fixtures.md) に進み、複数テストで共通の初期化処理を再利用する方法を学びましょう。
