# Step 0: この環境の動かし方（ステップ・バイ・ステップガイド）

登場人物を **「VTS」「テスト対象（`device_bridge_service`）」「Mock（`mock_driver_service`）」** の 3 つに絞った構成を、順番通りに動かせるガイドです。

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

---

## Step 2: リポジトリを用意してフォルダへ移動する

```bash
git clone https://github.com/KeijiTokunaga/googleteststudy.git
cd googleteststudy
```

---

## Step 3: ビルドする

```bash
cmake -S . -B build
cmake --build build -j
```

コンパイルに成功すると、`build/` に次の実行ファイルが作られます。
- **テスト対象 & Mock**: `device_bridge_service`, `mock_driver_service`
- **VTS テスト群**: `vts01_basics` 〜 `vts05_advanced`, `vts_exercises`, `vts_exercises_solutions`

---

## Step 4: 全 VTS テストを一括実行する（CTest）

```bash
ctest --test-dir build --output-on-failure
```

CTest が自動で次の流れを実行します：
1. `vts_services_setup` が `mock_driver_service` (`:9002/:9003`) と `device_bridge_service` (`:9001`) を起動
2. Lesson 1〜5 と演習の VTS テストを実行
3. `vts_services_cleanup` が 2 つのサービスを停止

`100% tests passed`（未実装演習・スキップデモは `***Skipped`）になれば正常です。

---

## Step 5: サービスを手で動かしながら個別のテストを試す

```bash
# 1. サービスを起動
./scripts/service_ctl.sh start

# 2. 好きな VTS テストを実行
./build/vts01_basics
./build/vts04_service_mock

# 3. 終わったらサービスを停止
./scripts/service_ctl.sh stop
```

※ 1 コマンドで起動・実行・停止をまとめたいときは `./scripts/run_vts.sh vts04_service_mock` を使えます。

---

## Step 6: ハンズオン演習に挑戦する

1. [exercises/README.md](../exercises/README.md) を読みます。
2. [exercises/exercises_test.cpp](../exercises/exercises_test.cpp) の `GTEST_SKIP()` を削除し、`TODO` に従って実装します。
3. `cmake --build build --target vts_exercises && ./scripts/run_vts.sh vts_exercises` で確認します。

---

## Step 7: Apple Container でも動かしてみる

```bash
# 1. コンテナ内でビルド & 全 VTS テスト実行
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .
container run --rm gtest-tutorial-test

# 2. テスト合格済みの本番ターゲット (device_bridge_service) だけの軽量イメージを作成
container build --cpus 4 --memory 4g -t gtest-tutorial-app .

# 3. イメージサイズを比較
container image ls --verbose
```
