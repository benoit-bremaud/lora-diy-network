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
  -I"${ROOT_DIR}/firmware/components/platform/include" \
  -I"${ROOT_DIR}/firmware/components/radio/include" \
  "${ROOT_DIR}/firmware/components/core/src/frame.cpp" \
  "${ROOT_DIR}/firmware/components/core/src/p2p_service.cpp" \
  "${ROOT_DIR}/firmware/components/core/src/radio_parameters.cpp" \
  "${ROOT_DIR}/firmware/components/core/src/tracing_radio.cpp" \
  "${ROOT_DIR}/firmware/components/platform/src/clock_stub.cpp" \
  "${ROOT_DIR}/firmware/components/platform/src/gpio_pin_stub.cpp" \
  "${ROOT_DIR}/firmware/components/platform/src/gpio_interrupt_pin_stub.cpp" \
  "${ROOT_DIR}/firmware/components/platform/src/spi_bus_stub.cpp" \
  "${ROOT_DIR}/firmware/components/radio/src/sx1276_radio.cpp" \
  "${ROOT_DIR}/tests/unit/frame_test.cpp" \
  "${ROOT_DIR}/tests/unit/sx1276_radio_test.cpp" \
  -o "${BIN_PATH}"

"${BIN_PATH}"
