# syntax=docker/dockerfile:1

# ==============================================================================
# Stage 1 (builder): ビルド道具を揃えて、テスト対象・モック・VTS 群をコンパイル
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
# Stage 3 (runtime): テスト合格済みの本番ターゲット (device_bridge_service) のみ
#   - コンパイラ・GoogleTest・VTS・mock_driver_service は一切含まれない
# ==============================================================================
FROM debian:bookworm-slim AS runtime

COPY --from=test /app/build/device_bridge_service /usr/local/bin/device_bridge_service

ENTRYPOINT ["/usr/local/bin/device_bridge_service"]
CMD ["--bind-any", "--listen-port", "9001"]
