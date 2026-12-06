# syntax=docker/dockerfile:1

# ==============================================================================
# Stage 1 (builder): ビルド道具を揃えて、本番アプリと全テストをコンパイルする
# ==============================================================================
FROM debian:bookworm-slim AS builder

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential \
    ca-certificates \
    cmake \
    git \
 && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY CMakeLists.txt ./
COPY app/ app/
COPY multiprocess/ multiprocess/
COPY src/ src/
COPY tests/ tests/
COPY exercises/ exercises/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j

# ==============================================================================
# Stage 2 (test): コンテナ内で全テストを実行する (合格しないと次ステージへ進めない)
# ==============================================================================
FROM builder AS test

RUN ctest --test-dir build --output-on-failure

# `container build --target test` で作ったイメージを `container run` したときの既定動作
CMD ["ctest", "--test-dir", "build", "--output-on-failure"]

# ==============================================================================
# Stage 3 (runtime): テスト合格済みの本番アプリだけを載せた超軽量イメージ
#   - コンパイラ (g++/cmake) や GoogleTest / tests/ は一切含まれない
# ==============================================================================
FROM debian:bookworm-slim AS runtime

COPY --from=test /app/build/tutorial_app /usr/local/bin/tutorial_app

ENTRYPOINT ["/usr/local/bin/tutorial_app"]
