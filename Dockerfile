# syntax=docker/dockerfile:1

# ==============================================================================
# Stage 1 (builder): ビルド道具を揃えて、独立ターゲット群と VTS テスト群をコンパイル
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
COPY common/ common/
COPY targets/ targets/
COPY services/ services/
COPY scripts/ scripts/
COPY tests/ tests/
COPY exercises/ exercises/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
 && cmake --build build -j

# ==============================================================================
# Stage 2 (test): 常駐サービスを起動しながら全 VTS テストを実行する
# ==============================================================================
FROM builder AS test

RUN ctest --test-dir build --output-on-failure

CMD ["ctest", "--test-dir", "build", "--output-on-failure"]

# ==============================================================================
# Stage 3 (runtime): テスト合格済みの本番ターゲットバイナリだけを載せた超軽量イメージ
#   - コンパイラ・GoogleTest・VTS テスト・モックサービスは一切含まれない
# ==============================================================================
FROM debian:bookworm-slim AS runtime

COPY --from=test /app/build/calc_cli_app /usr/local/bin/calc_cli_app
COPY --from=test /app/build/account_service /usr/local/bin/account_service
COPY --from=test /app/build/device_bridge_service /usr/local/bin/device_bridge_service

ENTRYPOINT ["/usr/local/bin/calc_cli_app"]
CMD ["receipt", "Matcha", "520"]
