#!/usr/bin/env bash

set -e

BUILD_DIR="${BUILD_DIR:-build}"
OUT_DIR="${OUT_DIR:-out}"

# Build configuration
BUILD_TYPE="${BUILD_TYPE:-Debug}"
LOW_MEMORY="${LOW_MEMORY:-ON}"
PVZ_DEBUG="${PVZ_DEBUG:-ON}"

# Sanitizers
ASAN="${ASAN:-0}"
TSAN="${TSAN:-0}"
UBSAN="${UBSAN:-0}"

CMAKE_CXX_FLAGS=""
CMAKE_C_FLAGS=""
CMAKE_EXE_LINKER_FLAGS=""

SANITIZERS=()

if [[ "$ASAN" == "1" ]]; then
    SANITIZERS+=("address")
fi

if [[ "$TSAN" == "1" ]]; then
    SANITIZERS+=("thread")
fi

if [[ "$UBSAN" == "1" ]]; then
    SANITIZERS+=("undefined")
fi

if ((${#SANITIZERS[@]} > 0)); then
    SANITIZER_FLAGS="-fsanitize=$(IFS=,; echo "${SANITIZERS[*]}")"

    CMAKE_CXX_FLAGS="$SANITIZER_FLAGS -fno-omit-frame-pointer"
    CMAKE_C_FLAGS="$SANITIZER_FLAGS -fno-omit-frame-pointer"
    CMAKE_EXE_LINKER_FLAGS="$SANITIZER_FLAGS"

    echo "Sanitizers: ${SANITIZERS[*]}"
else
    echo "Sanitizers: disabled"
fi

echo "Configuring..."
cmake -G Ninja \
    -DCMAKE_BUILD_TYPE="$BUILD_TYPE" \
    -DPVZ_DEBUG="$PVZ_DEBUG" \
    -DLOW_MEMORY="$LOW_MEMORY" \
    -DCMAKE_CXX_FLAGS="$CMAKE_CXX_FLAGS" \
    -DCMAKE_C_FLAGS="$CMAKE_C_FLAGS" \
    -DCMAKE_EXE_LINKER_FLAGS="$CMAKE_EXE_LINKER_FLAGS" \
    -B "$BUILD_DIR"

echo "Building..."
cmake --build "$BUILD_DIR" -j"$(nproc)"

echo "Launching PvZ Portable..."

cd "$BUILD_DIR"

if [[ "$ASAN" == "1" ]]; then
    export ASAN_OPTIONS="detect_leaks=0:halt_on_error=1"
fi

if [[ "$UBSAN" == "1" ]]; then
    export UBSAN_OPTIONS="print_stacktrace=1"
fi

if [[ "$TSAN" == "1" ]]; then
    export TSAN_OPTIONS="suppressions=../out/tsan_suppressions.txt"
fi

perf record -g ./pvz-portable \
    -resdir="../$OUT_DIR/" \
    -savedir="../$OUT_DIR" \
    -cheat