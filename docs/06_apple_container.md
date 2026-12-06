# Lesson 6: Apple Container と GoogleTest の融合（マルチステージビルド）

- 関連ファイル: [Dockerfile](../Dockerfile), [.dockerignore](../.dockerignore), [app/main.cpp](../app/main.cpp), [CMakeLists.txt](../CMakeLists.txt)

Apple のネイティブコンテナツール（`apple/container`）を使い、macOS 上の軽量 Linux VM の中で GoogleTest のビルド・テスト・本番イメージ化を一貫して行います。

---

## 1. 初回セットアップ（macOS / Apple Silicon）

```bash
# 1. Homebrew で Apple Container CLI をインストール
brew install container

# 2. バックグラウンドサービス起動 + 推奨 Linux カーネルのセットアップ
container system start --enable-kernel-install
```

---

## 2. この構成で体験できること

[app/main.cpp](../app/main.cpp) は GoogleTest に一切依存しない「本番アプリ (`tutorial_app`)」です。
[Dockerfile](../Dockerfile) ではマルチステージビルドを使い、次の 3 段階を自動実行します（`apple/container` は標準の `Dockerfile` と `.dockerignore` をそのまま利用できます）。

```text
1. builder : OS + g++ + CMake + GoogleTest を用意し、tutorial_app と全テストをビルド
2. test    : ctest で全テストを実行（1つでも失敗したらここでビルド中断）
3. runtime : テスト合格済みの tutorial_app だけを最小イメージへコピー
```

---

## 3. 実際に動かしてみよう

C++ の並列コンパイル（`cmake --build build -j`）でビルダー VM がメモリ不足にならないよう、`--cpus 4 --memory 4g` を指定してビルドするのがおすすめです。

### (A) テストを実行し、合格したら本番イメージを作成する

```bash
container build --cpus 4 --memory 4g -t gtest-tutorial-app .
```

ビルドログの途中で `ctest` が全テストを実行し、合格したあとで最小の `runtime` イメージが生成されます。
作成した本番コンテナを実行してみましょう。

```bash
container run --rm gtest-tutorial-app
```

### (B) テスト専用コンテナとして起動し、オプションを試す

`--target test` を指定すると、テスト実行ファイルが入ったコンテナイメージだけを作れます。

```bash
container build --cpus 4 --memory 4g --target test -t gtest-tutorial-test .

# 全テストを CTest 経由で実行
container run --rm gtest-tutorial-test

# 個別のテストバイナリをフィルタ付きで実行 (Linux コンテナ上)
container run --rm gtest-tutorial-test ./build/lesson04_mocking_gmock --gtest_filter="*RejectsNonPositive*"
```

### (C) 本番イメージに GoogleTest やコンパイラが入っていないことを確認する

```bash
container image ls --verbose
```

`gtest-tutorial-test`（コンパイラ + GoogleTest 入り: 約 `179.1 MB`）に比べて、`gtest-tutorial-app`（本番アプリのみ: 約 `28.2 MB`）のイメージサイズが圧倒的に小さいことを確認できます。

---

## 4. 補足: `.dockerignore` と Docker 互換性

- **`.dockerignore` の役割**: macOS 上で作った `build/` フォルダ（Darwin バイナリ）をそのまま Linux コンテナに持ち込まないよう、[.dockerignore](../.dockerignore) で除外しています。
- **Docker との互換性**: 同じ [Dockerfile](../Dockerfile) をそのまま使っているため、Linux や CI（GitHub Actions 等）ではコマンドを `docker build` / `docker run` に置き換えるだけで動作します。
