# Lesson 6: Docker と GoogleTest の融合（マルチステージビルド）

- 関連ファイル: [Dockerfile](../Dockerfile), [.dockerignore](../.dockerignore), [app/main.cpp](../app/main.cpp), [CMakeLists.txt](../CMakeLists.txt)

## 1. この構成で体験できること

[app/main.cpp](../app/main.cpp) は GoogleTest に一切依存しない「本番アプリ (`tutorial_app`)」です。
[Dockerfile](../Dockerfile) ではマルチステージビルドを使い、次の 3 段階を自動実行します。

```text
1. builder : OS + g++ + CMake + GoogleTest を用意し、tutorial_app と全テストをビルド
2. test    : ctest で全テストを実行（1つでも失敗したらここでビルド中断）
3. runtime : テスト合格済みの tutorial_app だけを最小イメージへコピー
```

## 2. 実際に動かしてみよう

### (A) テストを実行し、合格したら本番イメージを作成する

```bash
docker build -t gtest-tutorial-app .
```

ビルドログの途中で `ctest` が全テストを実行し、合格したあとで最小の `runtime` イメージが生成されます。
作成した本番コンテナを実行してみましょう。

```bash
docker run --rm gtest-tutorial-app
```

### (B) テスト専用コンテナとして起動し、オプションを試す

`--target test` を指定すると、テスト実行ファイルが入ったコンテナイメージだけを作れます。

```bash
docker build --target test -t gtest-tutorial-test .

# 全テストを CTest 経由で実行
docker run --rm gtest-tutorial-test

# 個別のテストバイナリをフィルタ付きで実行 (Linux コンテナ上)
docker run --rm gtest-tutorial-test ./build/lesson04_mocking_gmock --gtest_filter="*Strict*"
```

### (C) 本番イメージに GoogleTest やコンパイラが入っていないことを確認する

```bash
docker images 'gtest-tutorial-*'
```

`gtest-tutorial-test`（コンパイラ + GoogleTest 入り）に比べて、`gtest-tutorial-app`（本番アプリのみ）のイメージサイズが圧倒的に小さいことを確認できます。

## 3. `.dockerignore` が重要な理由

Mac や Windows 上でビルドした `build/` フォルダをそのまま Docker コンテナにコピーすると、OS や CPU アーキテクチャが異なる中間ファイルが混ざってビルドに失敗します。
[.dockerignore](../.dockerignore) で `build/` や `.git/` を除外しておくことで、どの PC からでもクリーンかつ高速にビルドできます。
