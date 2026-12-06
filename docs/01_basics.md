# Lesson 1: GoogleTest の基本とアサーション

- VTS テストコード: [tests/01_basics_vts_test.cpp](../tests/01_basics_vts_test.cpp)
- テスト対象: [targets/device_bridge_service.cpp](../targets/device_bridge_service.cpp)

```bash
./scripts/run_vts.sh vts01_basics
```

## 1. テストの最小構成 (`TEST` マクロ)

`TEST(テストスイート名, テスト名)` でテストを定義し、常駐している `device_bridge_service` (`:9001`) へ `PING` や `SET_SPEED:1200` を TCP で送って返事を検証します。

## 2. `ASSERT_*` と `EXPECT_*` の使い分け

```cpp
const std::string reply = SendBridge("GET_SPEED");
ASSERT_EQ(reply.rfind("SPEED ", 0), 0u) << "想定外の応答形式: " << reply;

const int actual_speed = std::stoi(reply.substr(6));
EXPECT_EQ(actual_speed, 750);
```

- `ASSERT_*`: 失敗したらそのテスト関数を即中断（前提チェック向き。`std::stoi` でクラッシュするのを防ぐ）
- `EXPECT_*`: 失敗を記録して後続のアサーションも続行

## 次のステップ

次は [Lesson 2: テストフィクスチャ](02_fixtures.md) に進みましょう。
