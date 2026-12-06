# ハンズオン演習 (Exercises - パターン2)

このディレクトリでは、Lesson 1〜4 で学んだ「独立実行ファイル・常駐サービスに対する VTS テスト」を自分の手で書いて定着させる演習を用意しています。

## 進め方

1. [exercises/exercises_test.cpp](exercises_test.cpp) を開きます。
2. 各テストの先頭にある `GTEST_SKIP() << ...;` を削除し、`TODO` のコメントに従ってテストを実装します。
3. 再ビルドして、サービスを起動しながら演習テストを実行します:

```bash
cmake --build build --target vts_exercises
./scripts/run_vts.sh vts_exercises
```

4. 全問クリアできたら、[exercises/solutions/exercises_solution_test.cpp](solutions/exercises_solution_test.cpp) の解答例と見比べてみてください。

## 演習一覧

| # | 対応レッスン | テーマ |
|---|---|---|
| Exercise 1 | Lesson 1 | `calc_cli_app` の浮動小数点・異常終了検証 |
| Exercise 2 | Lesson 2 | `account_service` に対するフィクスチャ (`TEST_F`) による異常系検証 |
| Exercise 3 | Lesson 3 | `calc_cli_app strong_password` の値パラメータ化テスト (`TEST_P`) |
| Exercise 4 | Lesson 4 | `device_bridge_service` × `mock_driver_service` の検証用ソケット確認 |
