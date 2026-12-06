#!/usr/bin/env bash
set -euo pipefail

# 指定した VTS バイナリを「サービス起動 -> VTS 実行 -> サービス停止」で単体実行するヘルパー
# 例: ./scripts/run_vts.sh vts04_service_mock
# 引数省略時は全 VTS テスト (ctest) を実行する

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${VTS_BUILD_DIR:-${REPO_ROOT}/build}"

if [[ $# -eq 0 ]]; then
  exec ctest --test-dir "${BUILD_DIR}" --output-on-failure
fi

TARGET_BIN="${1}"
shift

cleanup() {
  "${SCRIPT_DIR}/service_ctl.sh" stop "${BUILD_DIR}" >/dev/null 2>&1 || true
}
trap cleanup EXIT

"${SCRIPT_DIR}/service_ctl.sh" start "${BUILD_DIR}"
"${BUILD_DIR}/${TARGET_BIN}" "$@"
