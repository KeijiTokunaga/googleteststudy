#!/usr/bin/env bash
set -euo pipefail

# サービス起動 -> lesson08_vts_runner 実行 -> サービス停止 を一括実行するスクリプト
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
BUILD_DIR="${1:-${REPO_ROOT}/build}"

cleanup() {
  "${SCRIPT_DIR}/service_ctl.sh" stop "${BUILD_DIR}" >/dev/null 2>&1 || true
}
trap cleanup EXIT

"${SCRIPT_DIR}/service_ctl.sh" start "${BUILD_DIR}"
"${BUILD_DIR}/lesson08_vts_runner"
