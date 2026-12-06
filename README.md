# GoogleTest 実践チュートリアル（完全独立バイナリ・サービス VTS 構成）

このリポジトリは、テスト対象をすべて **独立した実行ファイル（CLI / 常駐サービス）** としてビルドし、GoogleTest を **外部の検証テストスイート（VTS）** として接続してテストする実践チュートリアルです。

- **テスト対象側 (`targets/`)**: ライブラリ (`lib`) にはせず、それぞれ単独で動く実行ファイルとしてビルド（GoogleTest 非依存）。
- **テスト側 (`tests/`)**: `GTest::gtest_main` だけを使い、CLI 呼び出しや TCP ソケット通信（プロセス間通信）で対象バイナリを検証。
- **サービス管理 (`services/`, `scripts/`)**: `systemd` 用 `.service` ファイルと、ローカル / コンテナ / CTest で自動起動・停止できるスクリプトを用意。

## 前提環境

- C++17 対応コンパイラ (`clang++`, `g++`)
- CMake 3.16 以上
- インターネット接続（初回ビルド時に CMake の `FetchContent` が GoogleTest `v1.17.0` を自動取得します）

## クイックスタート

```bash
# 1. CMake の構成 (初回のみ GoogleTest を自動取得します)
cmake -S . -B build

# 2. 全ターゲットバイナリと VTS テストをビルド
cmake --build build -j

# 3. CTest で全サービス自動起動 -> 全 VTS 実行 -> サービス停止
ctest --test-dir build --output-on-failure
```

特定のレッスンだけを実行したい場合は、`./scripts/run_vts.sh` を使います（サービス起動・テスト・停止を自動でまとめて実行します）。

```bash
./build/vts01_basics                       # CLI バイナリ単体なのでそのまま実行可
./scripts/run_vts.sh vts02_fixtures        # 常駐サービスを起動して実行
./scripts/run_vts.sh vts03_parameterized
./scripts/run_vts.sh vts04_service_mock
./scripts/run_vts.sh vts05_advanced
```

## カリキュラム

| Lesson | テーマ | 解説 | VTS テスト | 対象バイナリ |
|---|---|---|---|---|
| 0 | **この環境の動かし方 (ステップ・バイ・ステップ)** | [docs/00_getting_started.md](docs/00_getting_started.md) | — | — |
| 1 | 基本とアサーション (`TEST`, `EXPECT_*`, `ASSERT_*`) | [docs/01_basics.md](docs/01_basics.md) | [tests/01_basics_vts_test.cpp](tests/01_basics_vts_test.cpp) | [targets/calc_cli_app.cpp](targets/calc_cli_app.cpp) |
| 2 | フィクスチャ (`TEST_F` によるサービス状態初期化) | [docs/02_fixtures.md](docs/02_fixtures.md) | [tests/02_fixtures_vts_test.cpp](tests/02_fixtures_vts_test.cpp) | [targets/account_service.cpp](targets/account_service.cpp) |
| 3 | 値パラメータ化テスト (`TEST_P`, `PrintTo`) | [docs/03_parameterized.md](docs/03_parameterized.md) | [tests/03_parameterized_vts_test.cpp](tests/03_parameterized_vts_test.cpp) | `calc_cli_app` / `device_bridge_service` |
| 4 | 3 サービス連携 & モックサービス (`VTS` → `Bridge` → `MockDriver`) | [docs/04_service_mock.md](docs/04_service_mock.md) | [tests/04_service_mock_vts_test.cpp](tests/04_service_mock_vts_test.cpp) | [targets/device_bridge_service.cpp](targets/device_bridge_service.cpp), [targets/mock_driver_service.cpp](targets/mock_driver_service.cpp) |
| 5 | 実践テクニック (`AssertionResult`, `SCOPED_TRACE`, `EXPECT_DEATH`, CLI) | [docs/05_advanced_techniques.md](docs/05_advanced_techniques.md) | [tests/05_advanced_vts_test.cpp](tests/05_advanced_vts_test.cpp) | `calc_cli_app` / `account_service` |
| 6 | Apple Container & `systemd` サービス連携 | [docs/06_apple_container.md](docs/06_apple_container.md) | [Dockerfile](Dockerfile) | [services/](services) |
| 演習 | ハンズオン演習 & 解答例 | [exercises/README.md](exercises/README.md) | [exercises/exercises_test.cpp](exercises/exercises_test.cpp) | 全体 |

## よく使う実行オプション (チートシート)

```bash
# テスト一覧を表示するだけ
./build/vts03_parameterized --gtest_list_tests

# パターンに一致するテストだけ実行
./build/vts01_basics --gtest_filter="*Invalid*"
./scripts/run_vts.sh vts04_service_mock --gtest_filter="*Failure*"

# 順序シャッフル + 繰り返し実行で順序依存バグを検出
./scripts/run_vts.sh vts02_fixtures --gtest_shuffle --gtest_repeat=3

# XML レポート出力
./scripts/run_vts.sh vts05_advanced --gtest_output=xml:build/report.xml
```
