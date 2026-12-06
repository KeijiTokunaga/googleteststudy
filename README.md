# GoogleTest 実践チュートリアル（VTS × テスト対象 × Mock の 3 者構成）

登場人物を **「VTS（GoogleTest）」「テスト対象（`device_bridge_service`）」「Mock（`mock_driver_service`）」** の 3 つだけに絞ったシンプルな実践チュートリアルです。

```text
[ VTS (GoogleTest) ] ──TCP :9001──▶ [ テスト対象 (device_bridge_service) ] ──TCP :9002──▶ [ Mock (mock_driver_service) ]
         ▲                                                                                          │
         └────────────────────────── TCP (検証用ソケット / :9003 制御) ──────────────────────────────┘
```

- **テスト対象 (`targets/device_bridge_service.cpp`)**: GoogleTest 非依存の独立実行ファイル（本番アプリ）。
- **下位モック (`targets/mock_driver_service.cpp`)**: GoogleTest 非依存の独立実行ファイル（下位ドライバ模擬）。
- **VTS (`tests/`)**: `GTest::gtest_main` だけを使い、ソケット通信でテスト対象とモックを検証。

## クイックスタート

```bash
# 1. CMake の構成 (初回のみ GoogleTest を自動取得します)
cmake -S . -B build

# 2. ビルド
cmake --build build -j

# 3. CTest でサービス自動起動 -> 全 VTS テスト実行 -> サービス停止
ctest --test-dir build --output-on-failure
```

特定のレッスンだけを実行したい場合は、`./scripts/run_vts.sh` を使います（サービス起動・テスト・停止をまとめて実行）。

```bash
./scripts/run_vts.sh vts01_basics
./scripts/run_vts.sh vts02_fixtures
./scripts/run_vts.sh vts03_parameterized
./scripts/run_vts.sh vts04_service_mock
./scripts/run_vts.sh vts05_advanced
```

## カリキュラム

| Lesson | テーマ | 解説 | VTS テスト |
|---|---|---|---|
| 0 | **この環境の動かし方 (ステップ・バイ・ステップ)** | [docs/00_getting_started.md](docs/00_getting_started.md) | — |
| 1 | 基本とアサーション (`TEST`, `EXPECT_*`, `ASSERT_*`) | [docs/01_basics.md](docs/01_basics.md) | [tests/01_basics_vts_test.cpp](tests/01_basics_vts_test.cpp) |
| 2 | フィクスチャ (`TEST_F` によるサービス状態リセット) | [docs/02_fixtures.md](docs/02_fixtures.md) | [tests/02_fixtures_vts_test.cpp](tests/02_fixtures_vts_test.cpp) |
| 3 | 値パラメータ化テスト (`TEST_P`, `PrintTo`) | [docs/03_parameterized.md](docs/03_parameterized.md) | [tests/03_parameterized_vts_test.cpp](tests/03_parameterized_vts_test.cpp) |
| 4 | 3 者連携 & 検証用ソケット (`VTS` → `Target` → `Mock` → `VTS`) | [docs/04_service_mock.md](docs/04_service_mock.md) | [tests/04_service_mock_vts_test.cpp](tests/04_service_mock_vts_test.cpp) |
| 5 | 実践テクニック (`AssertionResult`, `SCOPED_TRACE`, `GTEST_SKIP`) | [docs/05_advanced_techniques.md](docs/05_advanced_techniques.md) | [tests/05_advanced_vts_test.cpp](tests/05_advanced_vts_test.cpp) |
| 6 | Apple Container & `systemd` サービス連携 | [docs/06_apple_container.md](docs/06_apple_container.md) | [Dockerfile](Dockerfile) |
| 演習 | ハンズオン演習 & 解答例 | [exercises/README.md](exercises/README.md) | [exercises/exercises_test.cpp](exercises/exercises_test.cpp) |

## よく使う実行オプション (チートシート)

```bash
# テスト一覧を表示するだけ
./build/vts03_parameterized --gtest_list_tests

# サービスを手動起動して、好きな VTS テストを絞り込み実行
./scripts/service_ctl.sh start
./build/vts04_service_mock --gtest_filter="*Status*"
./scripts/service_ctl.sh stop
```
