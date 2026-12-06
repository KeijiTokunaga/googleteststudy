# Lesson 4: GoogleMock (`gmock`) によるモックテスト

- 対応テストコード: [tests/04_mocking_gmock_test.cpp](../tests/04_mocking_gmock_test.cpp)
- テスト対象コード: [src/order_service.h](../src/order_service.h), [src/order_service.cpp](../src/order_service.cpp)

```bash
./build/lesson04_mocking_gmock
```

## 1. なぜモックが必要なのか？

`OrderService` は決済ゲートウェイ (`PaymentGateway`) や通知サービス (`Notifier`) に依存しています。単体テストのたびに実際の外部決済 API やメール送信を叩くと、遅く・不安定で・異常系（ネットワークタイムアウトなど）の再現も困難になります。

そこで依存先をインターフェース（抽象クラス）経由で注入（Dependency Injection）し、テスト時だけ **GoogleMock で作った偽オブジェクト（モック）** に差し替えます。

## 2. モッククラスの作り方 (`MOCK_METHOD`)

現在の GoogleMock では、引数の数によらず統一された `MOCK_METHOD` マクロを使います（旧式の `MOCK_METHOD0` / `MOCK_METHOD2` などは非推奨です）。

```cpp
class MockPaymentGateway : public PaymentGateway {
 public:
  MOCK_METHOD(bool, Charge, (const std::string& user_id, int amount), (override));
};
```

書式は `MOCK_METHOD(戻り値の型, メソッド名, (引数リスト), (修飾子))` です。`const` メソッドの場合は `(const, override)` のように書きます。

## 3. `EXPECT_CALL` と `ON_CALL` の使い分け

| マクロ | 役割 | 呼ばれなかった場合 |
|---|---|---|
| `EXPECT_CALL` | **「この引数で何回呼ばれるべきか」を検証する**（モック） | テスト失敗 |
| `ON_CALL` | **「呼ばれたらデフォルトで何を返すか」を定義する**（スタブ） | 失敗しない |

**指針**: テストの本質（検証したい相互作用）だけに `EXPECT_CALL` を使い、テストを成立させるための脇役の振る舞いは `ON_CALL` にすると、変更に強いテストになります。

## 4. `NiceMock` / `NaggyMock` / `StrictMock`

`EXPECT_CALL` を設定していないメソッドが呼ばれたときの挙動を 3 段階から選べます。

- `NiceMock<MockT>`: 警告を出さず、デフォルト値（または `ON_CALL` の結果）を返す
- `NaggyMock<MockT>`（デフォルト）: テストは通るが、"Uninteresting mock function call" の警告を出す
- `StrictMock<MockT>`: 想定外の呼び出しを即座に **テスト失敗** とする（「絶対に呼ばれてはいけない」検証に最適）

## 5. Matchers（引数の条件指定）と Actions（振る舞い指定）

### よく使う Matchers
- `_`: 任意の値にマッチ
- `Eq(x)`, `Ne(x)`, `Gt(x)`, `Ge(x)`, `Lt(x)`, `Le(x)`
- `HasSubstr("...")`, `StartsWith("...")`, `EndsWith("...")`
- `AllOf(m1, m2)` (AND), `AnyOf(m1, m2)` (OR), `Not(m)` (NOT)

### よく使う Actions
- `Return(value)`: 戻り値を返す
- `Throw(exception)`: 例外を送出する（ネットワークエラー等の再現に便利）
- `SaveArg<N>(&var)`: N 番目（0 始まり）の引数を変数に保存して後で詳細検証する
- `Invoke(lambda)`: 任意の関数やラムダを実行する
- `DoAll(action1, action2, ...)`: 複数のアクションを順番に実行する（最後のアクションが戻り値になる）

## 6. 呼び出し順序の検証 (`InSequence`)

通常、`EXPECT_CALL` はどの順序で呼ばれても構いません。順序を厳密に検証したい場合は `::testing::InSequence` オブジェクトをスコープ内に置きます。

```cpp
{
  InSequence seq;
  EXPECT_CALL(payment, Charge("user-2", Gt(0))).WillOnce(Return(false));
  EXPECT_CALL(notifier, Send("user-2", AllOf(StartsWith("Order "), HasSubstr("failed"))));
}
```

## 次のステップ

次は [Lesson 5: 実践テクニック](05_advanced_techniques.md) に進み、実務で役立つカスタムマッチャー、Death Test、CLI フラグを学びましょう。
