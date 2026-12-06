# GoogleTest / GoogleMock ハンズオンチュートリアル

C++ の標準的な単体テストフレームワークである **GoogleTest (gtest)** とモックライブラリ **GoogleMock (gmock)** を、実際にビルドして動かしながら段階的に学ぶためのチュートリアルです。

## 前提環境

- C++17 対応コンパイラ (`clang++`, `g++`, MSVC など)
- CMake 3.16 以上
- インターネット接続（初回ビルド時に CMake の `FetchContent` が GoogleTest `v1.17.0` を自動取得します）

## クイックスタート

```bash
# 1. CMake の構成 (初回のみ GoogleTest を自動取得します)
cmake -S . -B build

# 2. 全テストターゲットをビルド
cmake --build build -j

# 3. CTest で全テストを一括実行
ctest --test-dir build --output-on-failure
```

特定のレッスンだけを実行したい場合は、生成されたバイナリを直接叩けます。

```bash
./build/lesson01_basics
./build/lesson02_fixtures
./build/lesson03_parameterized_and_typed
./build/lesson04_mocking_gmock
./build/lesson05_advanced_techniques
./build/lesson07_socket_driver
./multiprocess/run_services_test.sh   # Lesson 8 (サービス起動 + VTS + 停止)
```

## カリキュラム

各レッスンは「解説ドキュメント (`docs/`)」「テスト対象コード (`src/`)」「実行可能なテストコード (`tests/`)」が対応しています。上から順に読むのがおすすめです。

| Lesson | テーマ | 解説 | テストコード | 対象コード |
|---|---|---|---|---|
| 0 | **この環境の動かし方 (ステップ・バイ・ステップ)** | [docs/00_getting_started.md](docs/00_getting_started.md) | — | — |
| 1 | 基本と各種アサーション (`TEST`, `EXPECT_*`, `ASSERT_*`) | [docs/01_basics.md](docs/01_basics.md) | [tests/01_basics_test.cpp](tests/01_basics_test.cpp) | [src/calculator.h](src/calculator.h) |
| 2 | テストフィクスチャ (`TEST_F`, `SetUp` / `TearDown`) | [docs/02_fixtures.md](docs/02_fixtures.md) | [tests/02_fixtures_test.cpp](tests/02_fixtures_test.cpp) | [src/bank_account.h](src/bank_account.h) |
| 3 | パラメータ化テスト & 型テスト (`TEST_P`, `TYPED_TEST`) | [docs/03_parameterized_and_typed.md](docs/03_parameterized_and_typed.md) | [tests/03_parameterized_and_typed_test.cpp](tests/03_parameterized_and_typed_test.cpp) | [src/validator.h](src/validator.h), [src/ring_buffer.h](src/ring_buffer.h) |
| 4 | GoogleMock (`MOCK_METHOD`, `EXPECT_CALL`, Matchers, Actions) | [docs/04_mocking_gmock.md](docs/04_mocking_gmock.md) | [tests/04_mocking_gmock_test.cpp](tests/04_mocking_gmock_test.cpp) | [src/order_service.h](src/order_service.h) |
| 5 | 実践テクニック (カスタムマッチャー, `SCOPED_TRACE`, Death Test, CLI) | [docs/05_advanced_techniques.md](docs/05_advanced_techniques.md) | [tests/05_advanced_techniques_test.cpp](tests/05_advanced_techniques_test.cpp) | [src/calculator.h](src/calculator.h) |
| 6 | Apple Container 連携 (マルチステージビルドでテスト合格品のみ製品化) | [docs/06_apple_container.md](docs/06_apple_container.md) | [Dockerfile](Dockerfile) | [app/main.cpp](app/main.cpp) |
| 7 | 上位ソケット通信 × 下位デバイスドライバモック (非同期・`promise`/`future`) | [docs/07_socket_and_driver.md](docs/07_socket_and_driver.md) | [tests/07_socket_driver_test.cpp](tests/07_socket_driver_test.cpp) | [src/device_bridge.h](src/device_bridge.h) |
| 8 | サービス連携テスト (`systemd` `.service` + `VTS` + `target` + `mock`) | [docs/08_multiprocess_vts.md](docs/08_multiprocess_vts.md) | [tests/08_multiprocess_vts_test.cpp](tests/08_multiprocess_vts_test.cpp) | [multiprocess/services/target-app.service](multiprocess/services/target-app.service) |
| 演習 | ハンズオン演習 & 解答例 | [exercises/README.md](exercises/README.md) | [exercises/exercises_test.cpp](exercises/exercises_test.cpp) | 全体 |

## よく使う実行オプション (チートシート)

GoogleTest のテストバイナリには便利な CLI オプションが標準搭載されています。

```bash
# テスト一覧を表示するだけ (実行しない)
./build/lesson03_parameterized_and_typed --gtest_list_tests

# パターンに一致するテストだけ実行 (* や - で除外も可)
./build/lesson01_basics --gtest_filter="*Exception*"
./build/lesson01_basics --gtest_filter="*:-*String*"

# テストの実行順をランダムにして依存関係バグ (フレーキーテスト) を検出
./build/lesson02_fixtures --gtest_shuffle --gtest_repeat=5

# 失敗した瞬間に中断する
./build/lesson04_mocking_gmock --gtest_break_on_failure

# JUnit 互換 XML レポートを出力 (CI 連携用)
./build/lesson05_advanced_techniques --gtest_output=xml:build/report.xml
```
