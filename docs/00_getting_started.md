# Step 0: この環境の動かし方（ステップ・バイ・ステップガイド）

このガイドでは、リポジトリを手元に用意してから **「ビルド → アプリ実行 → テスト実行 → 演習 → Apple Container 実行」** までを、順番通りに体験できるよう手順化しています。

---

## Step 1: 必要なツールを確認する

ターミナルを開き、次のどちらか一方のルートが使えるか確認します。

### ルート A: ローカル PC（macOS / Linux）で直接動かす場合
```bash
cmake --version
git --version
clang++ --version   # Linux の場合は g++ --version でも可
```
- CMake `3.16` 以上、C++17 対応コンパイラ、インターネット接続（初回のみ GoogleTest を自動取得するため）が必要です。

### ルート B: Apple Container（`container` CLI）で動かす場合
```bash
container --version
container system start --enable-kernel-install
```
- `container` が未導入の場合は `brew install container` でインストールできます（Apple Silicon + macOS 26 以降）。
- セットアップできたら、手元に CMake や C++ コンパイラがなくても Step 10 の手順だけで動かせます。

---

## Step 2: リポジトリを用意してフォルダへ移動する

まだクローンしていない場合は、手元に取得します（すでにローカルにある場合はプロジェクトルートへ `cd` するだけで OK です）。

```bash
git clone -b KeijiTokunaga/create-googletest-tutorial https://github.com/KeijiTokunaga/googleteststudy.git
cd googleteststudy
```

`ls` を実行して `CMakeLists.txt` や `src/`、`tests/` が見えていれば準備完了です。

---

## Step 3: ビルドの準備をする（CMake の構成）

```bash
cmake -S . -B build
```

### ここで何が起きている？
- `-S .`（ソースの場所）にある `CMakeLists.txt` を読み取り、`-B build`（ビルド用フォルダ）へ設計図を作成します。
- **初回だけ** GitHub から GoogleTest (`v1.17.0`) を自動でダウンロードし、`build/_deps/` に保存します（2 回目以降はキャッシュが使われるため一瞬で終わります）。

---

## Step 4: 本番アプリと全テストをビルドする

```bash
cmake --build build -j
```

コンパイルに成功すると、`build/` フォルダの中に次の実行ファイルが作られます。
- `tutorial_app`（GoogleTest に依存しない本番サンプルアプリ）
- `lesson01_basics` 〜 `lesson05_advanced_techniques`（各レッスンのテスト）
- `exercises`（ハンズオン演習用）
- `exercises_solutions`（演習の解答例）

---

## Step 5: まずは「本番アプリ」を動かしてみる

テスト対象（`src/`）が、GoogleTest なしの普通のアプリとして動くことを確認します。

```bash
./build/tutorial_app
```

次のような出力が表示されれば成功です。

```text
=== GoogleTest Tutorial Sample App ===
Receipt: Matcha: 520 yen
CircleArea(r=2): 12.5664
Hanako's balance: 1500 yen
```

---

## Step 6: 全テストを一括実行する（CTest）

```bash
ctest --test-dir build --output-on-failure
```

初期状態では **全 69 件** が実行され、次のように表示されれば正常です。
- **61 件: `Passed`**（Lesson 1〜5 と演習解答例 `exercises_solutions`）
- **8 件: `Skipped`**（`DemonstratesConditionalSkip` 1 件 ＋ 未実装の演習 `exercises` 7 件）
- 最後が `100% tests passed out of 69` になっていれば OK です。

---

## Step 7: レッスンごとのテストを個別に実行する

各レッスンの解説ドキュメント（`docs/`）を読みながら、対応するテストバイナリを直接実行してみましょう。

```bash
./build/lesson01_basics
./build/lesson02_fixtures
./build/lesson03_parameterized_and_typed
./build/lesson04_mocking_gmock
./build/lesson05_advanced_techniques
```

### 便利な CLI オプションも試してみよう
```bash
# テストの一覧だけ表示する（実行しない）
./build/lesson03_parameterized_and_typed --gtest_list_tests

# 名前に "Strict" が含まれるテストだけ実行する
./build/lesson04_mocking_gmock --gtest_filter="*Strict*"

# テストの実行順をランダムにして 3 回繰り返す（順序依存バグの発見用）
./build/lesson02_fixtures --gtest_shuffle --gtest_repeat=3
```

---

## Step 8: わざとテストを落として「失敗の見え方」を体験する

テストが落ちたときの出力を体験しておくと、あとでとても役立ちます。

1. `tests/01_basics_test.cpp` の `EXPECT_EQ(Calculator::Add(2, 3), 5);` を一時的に `99` などに書き換えて保存します。
2. Lesson 1 だけ再ビルドして実行します。
   ```bash
   cmake --build build --target lesson01_basics && ./build/lesson01_basics
   ```
3. `Expected equality of these values: ... Which is: 5` と `99` が表示され、さらに **他のテストは止まらず最後まで実行される** ことを確認します。
4. 確認できたら `tests/01_basics_test.cpp` を元の `5` に戻し、もう一度ビルド＆実行して緑（`PASSED`）に戻します。

---

## Step 9: ハンズオン演習に挑戦する

1. [exercises/README.md](../exercises/README.md) を開き、進め方を確認します。
2. [exercises/exercises_test.cpp](../exercises/exercises_test.cpp) の `GTEST_SKIP() << ...;` を消して、`TODO` に沿ってテストを書きます。
3. 演習バイナリだけを再ビルドして実行します。
   ```bash
   cmake --build build --target exercises && ./build/exercises
   ```
4. すべて `PASSED` になったら、[exercises/solutions/exercises_solution_test.cpp](../exercises/solutions/exercises_solution_test.cpp) の解答例と見比べます。

---

## Step 10: Apple Container でも動かしてみる（環境を汚さず Linux で検証）

手元の環境の違いに左右されず、Apple Container の軽量 Linux VM 内でテストと本番イメージ作成を行う手順です（詳しくは [docs/06_apple_container.md](06_apple_container.md) を参照）。

```bash
# 1. コンテナ内で全テストをビルド＆実行するイメージを作る
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .
container run --rm gtest-tutorial-test

# 2. テストに合格した本番アプリだけを載せた軽量イメージを作って動かす
container build --cpus 4 --memory 4g -t gtest-tutorial-app .
container run --rm gtest-tutorial-app

# 3. テスト入りイメージと本番イメージのサイズ差を見る
container image ls --verbose
```

---

## 困ったとき（クリーンビルド）

CMake の設定を変えたあと調子がおかしいときは、`build/` フォルダを丸ごと消してやり直せます（ソースコードには影響しません）。

```bash
rm -rf build
cmake -S . -B build
cmake --build build -j
```
