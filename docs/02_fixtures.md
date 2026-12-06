# Lesson 2: テストフィクスチャ（`TEST_F` でサービス状態を初期化）

- VTS テストコード: [tests/02_fixtures_vts_test.cpp](../tests/02_fixtures_vts_test.cpp)
- テスト対象サービス: [targets/account_service.cpp](../targets/account_service.cpp)

```bash
./scripts/run_vts.sh vts02_fixtures
```

## 1. 常駐サービスのテストで一番怖い「状態汚染」

`account_service` はメモリ上に口座残高を保持する常駐サービスです。
もしテスト1で `Alice` に `300` 円入金したままテスト2が始まると、テスト2の残高が変わってしまい、実行順序によって結果が変わる不安定なテストになります。

そこで `::testing::Test` を継承したフィクスチャクラスの **`SetUp()` の中で必ず `RESET` と初期口座作成を送る** ことで、テストごとに毎回まっさらなサービス状態を作れます。

```cpp
class AccountServiceVtsTest : public ::testing::Test {
 protected:
  void SetUp() override {
    ASSERT_EQ(Send("RESET"), "OK");
    ASSERT_EQ(Send("CREATE Alice 1000"), "OK");
    ASSERT_EQ(Send("CREATE Bob 500"), "OK");
  }
  ...
};
```

## 2. `TEST_F` の紐付けルール

`TEST_F(AccountServiceVtsTest, DepositIncreasesBalance)` と書くと：
- **スイート名** が `AccountServiceVtsTest` になる
- テスト1件ごとに `SetUp()` → テスト本体 → `TearDown()` が自動実行される

## 次のステップ

次は [Lesson 3: 値パラメータ化テスト](03_parameterized.md) で、CLI と常駐サービスの入力パターンを効率よく網羅しましょう。
