# ハンズオン演習 (Exercises)

このディレクトリでは、Lesson 1〜4 で学んだ内容を自分の手で書いて定着させるための演習問題を用意しています。

## 進め方

1. `exercises/exercises_test.cpp` を開きます。
2. 各テストの先頭にある `GTEST_SKIP() << ...;` を削除し、`TODO` のコメントに従ってテストを実装します。
3. 再ビルドして演習テストだけを実行します:

```bash
cmake --build build --target exercises
./build/exercises
```

4. 全問クリアできたら、`exercises/solutions/exercises_solution_test.cpp` の解答例と見比べてみてください。

## 演習一覧

| # | 対応レッスン | テーマ |
|---|---|---|
| Exercise 1 | Lesson 1 | `Calculator` の基本・浮動小数点・例外・コンテナアサーション |
| Exercise 2 | Lesson 2 | `BankAccount` のテストフィクスチャ (`TEST_F`) による異常系検証 |
| Exercise 3 | Lesson 3 | `IsStrongPassword` の値パラメータ化テスト (`TEST_P`) |
| Exercise 4 | Lesson 4 | `OrderService` の GoogleMock (`EXPECT_CALL` + `InSequence`) |
