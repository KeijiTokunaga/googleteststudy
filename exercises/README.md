# ハンズオン演習 (Exercises - VTS × テスト対象 × Mock)

このディレクトリでは、**VTS → `device_bridge_service` → `mock_driver_service`** の 3 者構成を使って、Lesson 1〜4 で学んだ内容を自分の手で書いて定着させる演習を用意しています。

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
| Exercise 1 | Lesson 1 | `device_bridge_service` の基本応答 (`PING` / `SET_SPEED` / 不正コマンド) |
| Exercise 2 | Lesson 2 | `TEST_F` による `device_bridge_service` の速度状態リセットと保持 |
| Exercise 3 | Lesson 3 | `TEST_P` による有効な速度コマンドのパラメータ化検証 |
| Exercise 4 | Lesson 4 | 検証用ソケットを使った `mock_driver_service` 到達確認 |
