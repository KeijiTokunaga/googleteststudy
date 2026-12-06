#!/usr/bin/env bash
set -euo pipefail

# systemd がない環境 (macOS / 軽量コンテナ / CTest) で
# mock_driver_app と target_app_proc を常駐サービスとして起動・停止するヘルパー

ACTION="${1:-}"
BUILD_DIR="${2:-build}"
PID_FILE="${BUILD_DIR}/vts_services.pid"

DRIVER_PORT="${MOCK_DRIVER_PORT:-9002}"
CONTROL_PORT="${MOCK_CONTROL_PORT:-9003}"
TARGET_PORT="${TARGET_LISTEN_PORT:-9001}"

wait_tcp() {
  local host="$1"
  local port="$2"
  local retries=50
  for ((i = 0; i < retries; i++)); do
    if (echo > "/dev/tcp/${host}/${port}") >/dev/null 2>&1; then
      return 0
    fi
    sleep 0.05
  done
  echo "Timed out waiting for ${host}:${port}" >&2
  return 1
}

stop_services() {
  if [[ -f "${PID_FILE}" ]]; then
    while read -r pid; do
      if [[ -n "${pid}" ]] && kill -0 "${pid}" >/dev/null 2>&1; then
        kill -TERM "${pid}" >/dev/null 2>&1 || true
        wait "${pid}" 2>/dev/null || true
      fi
    done < "${PID_FILE}"
    rm -f "${PID_FILE}"
  fi
}

case "${ACTION}" in
  start)
    stop_services
    mkdir -p "${BUILD_DIR}"

    "${BUILD_DIR}/mock_driver_app" \
      --driver-port "${DRIVER_PORT}" \
      --control-port "${CONTROL_PORT}" \
      >"${BUILD_DIR}/mock_driver_app.log" 2>&1 &
    MOCK_PID=$!

    wait_tcp 127.0.0.1 "${CONTROL_PORT}"
    wait_tcp 127.0.0.1 "${DRIVER_PORT}"

    "${BUILD_DIR}/target_app_proc" \
      --listen-port "${TARGET_PORT}" \
      --driver-host 127.0.0.1 \
      --driver-port "${DRIVER_PORT}" \
      >"${BUILD_DIR}/target_app_proc.log" 2>&1 &
    TARGET_PID=$!

    wait_tcp 127.0.0.1 "${TARGET_PORT}"

    # 停止時は target -> mock の順に止まるよう先に TARGET_PID を記録
    printf "%s\n%s\n" "${TARGET_PID}" "${MOCK_PID}" > "${PID_FILE}"
    echo "Started services: target_app_proc=${TARGET_PID} (:${TARGET_PORT}), mock_driver_app=${MOCK_PID} (:${DRIVER_PORT}/:${CONTROL_PORT})"
    ;;
  stop)
    stop_services
    echo "Stopped services."
    ;;
  *)
    echo "Usage: $0 {start|stop} [build_dir]" >&2
    exit 2
    ;;
esac
