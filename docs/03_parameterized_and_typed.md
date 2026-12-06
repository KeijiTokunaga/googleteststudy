# Lesson 3: パラメータ化テスト & 型テスト (`TEST_P` / `TYPED_TEST`)

- 対応テストコード: [tests/03_parameterized_and_typed_test.cpp](../tests/03_parameterized_and_typed_test.cpp)
- テスト対象コード: [src/validator.h](../src/validator.h), [src/ring_buffer.h](../src/ring_buffer.h)

```bash
./build/lesson03_parameterized_and_typed
```

## 1. 値パラメータ化テスト (`TEST_P`)

「テストロジックは同じで、入力値と期待値の組み合わせだけを大量に試したい」場合に使うのが **値パラメータ化テスト** です。ループで書くのと違い、**各パラメータが独立した 1 テストとして実行・レポートされる** ため、1件落ちても他のケースの結果がすべて見え、`--gtest_filter` で個別実行もできます。

### 基本の 3 ステップ

1. `::testing::TestWithParam<T>` を継承したフィクスチャクラスを定義する
2. `TEST_P` 内で `GetParam()` からパラメータを取得して検証する
3. `INSTANTIATE_TEST_SUITE_P` でパラメータ一覧を登録する

```cpp
class WeakPasswordTest : public ::testing::TestWithParam<std::string> {};

TEST_P(WeakPasswordTest, RejectsWeakPassword) {
  EXPECT_FALSE(IsStrongPassword(GetParam()));
}

INSTANTIATE_TEST_SUITE_P(
    InvalidCases,
    WeakPasswordTest,
    ::testing::Values("", "Ab1", "abcdefgh", "12345678"));
```

### 構造体パラメータ + 可読性の高いテスト名

実務では入力と期待値をまとめた `struct` をパラメータにすることが多く、以下の 2 つをセットで定義するとデバッグ性が劇的に向上します。

1. `void PrintTo(const MyParam& param, std::ostream* os)`: 失敗時に構造体の中身を人間が読める形式で表示する
2. `INSTANTIATE_TEST_SUITE_P` の第4引数に名前生成ラムダを渡す: テスト名が `/0`, `/1` ではなく `/SmallExpress` のように表示される

```bash
# テスト名がどう展開されるか確認してみよう
./build/lesson03_parameterized_and_typed --gtest_list_tests
```

### よく使うパラメータ生成器
- `::testing::Values(v1, v2, ...)`: 列挙した値
- `::testing::ValuesIn(container)`: `std::vector` や配列から供給
- `::testing::Range(begin, end, step)`: 数値範囲
- `::testing::Bool()`: `false`, `true`
- `::testing::Combine(gen1, gen2, ...)`: 複数の生成器の直積 (`std::tuple`)

## 2. 型パラメータ化テスト (`TYPED_TEST`)

テンプレートクラス（今回の `RingBuffer<T>` など）を `int`, `double`, `std::string` など複数の型に対して同じテストスイートで検証したい場合は `TYPED_TEST` を使います。

```cpp
template <typename T>
class RingBufferTypedTest : public ::testing::Test {
 protected:
  RingBuffer<T> buffer_{3};
};

using TestedTypes = ::testing::Types<int, double, std::string>;
TYPED_TEST_SUITE(RingBufferTypedTest, TestedTypes);

TYPED_TEST(RingBufferTypedTest, PushesAndPopsInFifoOrder) {
  // 型パラメータは TypeParam で参照し、基底クラスメンバは this-> で参照する
  const TypeParam v1 = MakeSampleValue<TypeParam>(1);
  this->buffer_.Push(v1);
  EXPECT_EQ(this->buffer_.Pop(), v1);
}
```

> **C++ の注意点**: `TYPED_TEST` の中身はクラステンプレートのメンバ関数として展開されるため、フィクスチャのメンバ変数・メソッドへは `this->` を付けてアクセスする必要があります（二段階名前探索の仕様）。

## 次のステップ

次は [Lesson 4: GoogleMock によるモックテスト](04_mocking_gmock.md) に進み、外部依存を切り離してテストする手法を学びましょう。
