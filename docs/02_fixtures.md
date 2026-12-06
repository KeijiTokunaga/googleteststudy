# Lesson 2: テストフィクスチャ (`TEST_F`)

- 対応テストコード: [tests/02_fixtures_test.cpp](../tests/02_fixtures_test.cpp)
- テスト対象コード: [src/bank_account.h](../src/bank_account.h), [src/bank_account.cpp](../src/bank_account.cpp)

```bash
./build/lesson02_fixtures
```

## 1. テストフィクスチャとは？

状態を持つクラス（今回の `BankAccount` など）をテストするとき、複数のテストケースで同じ初期化処理（口座の作成、初期残高の設定など）を何度も書くのは冗長です。

`::testing::Test` を継承した **フィクスチャクラス** を作り、`TEST_F(フィクスチャクラス名, テスト名)` を使うことで、共通の初期化・後片付け・ヘルパー関数をきれいにまとめられます。

```cpp
class BankAccountTest : public ::testing::Test {
 protected:
  void SetUp() override {
    alice_ = std::make_unique<BankAccount>("Alice", 1000);
    bob_ = std::make_unique<BankAccount>("Bob", 500);
  }

  void TearDown() override {
    alice_.reset();
    bob_.reset();
  }

  std::unique_ptr<BankAccount> alice_;
  std::unique_ptr<BankAccount> bob_;
};

TEST_F(BankAccountTest, DepositIncreasesBalanceAndRecordsHistory) {
  alice_->Deposit(300);
  EXPECT_EQ(alice_->Balance(), 1300);
}
```

> **重要**: `TEST_F` 内でフィクスチャのメンバ変数やヘルパー関数へアクセスできるよう、可視性は `protected:` にします。

## 2. ライフサイクルとテストの独立性

GoogleTest は **`TEST_F` 1つにつき毎回新しいフィクスチャインスタンスを生成・破棄** します。

```text
SetUpTestSuite()          <-- スイート全体で最初に1回だけ実行 (static)
  ├── [テスト1]
  │     コンストラクタ -> SetUp() -> テスト本体 -> TearDown() -> デストラクタ
  ├── [テスト2]
  │     コンストラクタ -> SetUp() -> テスト本体 -> TearDown() -> デストラクタ
  ...
TearDownTestSuite()       <-- スイート全体で最後に1回だけ実行 (static)
```

この仕組みにより、テスト1で `alice_->Deposit(300)` を実行しても、テスト2の `alice_` は常に初期残高 `1000` からスタートします。テストの実行順序に依存しない（独立した）テストを書く上で非常に重要です。

## 3. コンストラクタ / デストラクタ vs `SetUp()` / `TearDown()`

| 場面 | おすすめ | 理由 |
|---|---|---|
| メンバ変数の単純な初期化・RAII | コンストラクタ / デストラクタ | 変数を `const` にできる・C++ 的に自然 |
| 初期化中に `ASSERT_*` を使いたい / 仮想関数を呼びたい | `SetUp()` / `TearDown()` | コンストラクタ内では仮想関数ディスパッチが効かず、`ASSERT_*` の return 挙動も制約がある |

## 4. `SetUpTestSuite()` / `TearDownTestSuite()` の注意点

テスト全体で共有する重いリソース（読み取り専用の大きなデータセット、テスト用サーバ起動など）にだけ使います。
共有したオブジェクトをテスト内で書き換えると **テスト間の状態汚染** を引き起こすため、原則として **不変（immutable）** に保つのがベストプラクティスです。

## 次のステップ

次は [Lesson 3: パラメータ化テストと型テスト](03_parameterized_and_typed.md) で、入力バリエーションや複数型を効率よく網羅する方法を学びましょう。
