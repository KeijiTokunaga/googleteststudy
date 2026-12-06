# Step 0: この環境の動かし方（ステップ・バイ・ステップガイド）

すべてのテスト対象が **独立した実行ファイル／サービス** として動く構成（パターン2）を、順番通りに体験できるガイドです。

---

## Step 1: 必要なツールを確認する

### ルート A: ローカル PC（macOS / Linux）で直接動かす場合
```bash
cmake --version
git --version
clang++ --version   # Linux の場合は g++ --version
```

### ルート B: Apple Container（`container` CLI）で動かす場合
```bash
container --version
container system start --enable-kernel-install
```
- `container` が未導入の場合は `brew install container` でインストールできます（Apple Silicon + macOS 26 以降）。
- セットアップできたら、手元に CMake や C++ コンパイラがなくても Step 10 の手順だけで動かせます。

---

## Step 2: リポジトリを用意してフォルダへ移動する

```bash
git clone https://github.com/KeijiTokunaga/googleteststudy.git
cd googleteststudy
```

---

## Step 3: CMake の構成

```bash
cmake -S . -B build
```

- 初回のみ GitHub から GoogleTest (`v1.17.0`) を自動取得します。

---

## Step 4: 全バイナリと VTS テストをビルドする

```bash
cmake --build build -j
```

コンパイルに成功すると、`build/` に **GoogleTest 非依存のターゲットバイナリ 4 本** と **VTS テストバイナリ群** が作られます。
- ターゲット群: `calc_cli_app`, `account_service`, `device_bridge_service`, `mock_driver_service`
- VTS 群: `vts01_basics` 〜 `vts05_advanced`, `vts_exercises`, `vts_exercises_solutions`

---

## Step 5: まずはターゲットバイナリを単体で動かしてみる

```bash
./build/calc_cli_app receipt Matcha 520
./build/calc_cli_app add 10 25
```

`Matcha: 520 yen` / `35` と出力され、GoogleTest なしの素の実行ファイルとして動くことが確認できます。

---

## Step 6: 全 VTS テストを一括実行する（CTest）

```bash
ctest --test-dir build --output-on-failure
```

CTest が自動で次の流れを実行します：
1. `vts_services_setup` が `mock_driver_service` (`:9002/:9003`), `device_bridge_service` (`:9001`), `account_service` (`:9004`) をバックグラウンド起動
2. Lesson 1〜5 と演習の VTS テストを実行
3. `vts_services_cleanup` が全サービスを安全に停止

`100% tests passed`（未実装演習・スキップデモは `***Skipped`）になれば正常です。

---

## Step 7: レッスン別に VTS を実行する

`vts01_basics` は CLI バイナリを直接叩くためそのまま実行でき、`vts02`〜`vts05` はサービス起動付きヘルパー `./scripts/run_vts.sh` で単体実行できます。

```bash
./build/vts01_basics
./scripts/run_vts.sh vts02_fixtures
./scripts/run_vts.sh vts03_parameterized
./scripts/run_vts.sh vts04_service_mock
./scripts/run_vts.sh vts05_advanced
```

---

## Step 8: わざと 1 つ失敗させてエラーの見方を体験する

1. `tests/01_basics_vts_test.cpp` の `EXPECT_EQ(std::stoi(add_res.stdout_text), 5);` を一時的に `99` に変えて保存します。
2. `cmake --build build --target vts01_basics && ./build/vts01_basics` を実行し、`Expected` と `Actual` が出つつ他のテストは続行することを確認します。
3. 元の `5` に戻して再ビルド・再実行します。

---

## Step 9: ハンズオン演習に挑戦する

1. [exercises/README.md](../exercises/README.md) を読みます。
2. [exercises/exercises_test.cpp](../exercises/exercises_test.cpp) の `GTEST_SKIP()` を削除し、`TODO` に従って実装します。
3. `cmake --build build --target vts_exercises && ./scripts/run_vts.sh vts_exercises` で確認します。

---

## Step 10: Apple Container でも動かしてみる

```bash
# 1. コンテナ内でビルド & 全 VTS テスト実行
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .
container run --rm gtest-tutorial-test

# 2. テストに合格した本番ターゲットバイナリだけを載せた軽量イメージを作って動かす
container build --cpus 4 --memory 4g -t gtest-tutorial-app .
container run --rm gtest-tutorial-app

# 3. イメージサイズを比較する
container image ls --verbose
```

---

## 困ったとき（クリーンビルド）

```bash
rm -rf build
cmake -S . -B build
cmake --build build -j
```
