#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

BUILD_DIR="/tmp/lora-diy-network-host-tests"
BIN_PATH="${BUILD_DIR}/host_tests"

mkdir -p "${BUILD_DIR}"

g++ \
  -std=c++17 \
  -Wall \
  -Wextra \
  -Werror \
  -I"${ROOT_DIR}/firmware/components/core/include" \
  "${ROOT_DIR}/firmware/components/core/src/frame.cpp" \
  "${ROOT_DIR}/firmware/components/core/src/p2p_service.cpp" \
  "${ROOT_DIR}/firmware/components/core/src/radio_parameters.cpp" \
  "${ROOT_DIR}/tests/unit/frame_test.cpp" \
  -o "${BIN_PATH}"

"${BIN_PATH}"
