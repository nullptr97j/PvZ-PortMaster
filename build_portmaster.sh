#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="portmaster-build"

echo "==> Configuring PortMaster ARM64 build..."

# Safe "fast math" flags: aggressive FP optimization without breaking IEEE 754
# - fno-math-errno:     Skip errno checks on sqrt/log/etc (big win for math-heavy code)
# - fno-trapping-math:  Disable FP exception traps (safe for games)
# - fassociative-math:  Allow reordering of FP ops (a+b+c -> (a+b)+c)
# - freciprocal-math:   Allow 1/x optimizations
# - ffp-contract=fast:  Allow FP contraction (a*b+c -> fma)
SAFE_MATH_FLAGS="-fno-math-errno -fno-trapping-math -freciprocal-math -ffp-contract=fast"

# General optimization flags
# - fomit-frame-pointer: Free up one register (risky if you need backtraces on device)
# - fno-semantic-interposition: Allow more aggressive inlining across shared libs
# - fvisibility=hidden: Hide symbols by default (smaller binary, faster loads)
OPT_FLAGS="-fomit-frame-pointer -fno-semantic-interposition -fvisibility=hidden"

CMAKE_CXX_FLAGS="-O3 ${SAFE_MATH_FLAGS} ${OPT_FLAGS}"
CMAKE_C_FLAGS="-O3 ${SAFE_MATH_FLAGS} ${OPT_FLAGS}"

cmake \
    -S . \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/docker-arm64.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DPVZP_PORTMASTER=ON \
    -DLOW_MEMORY=ON \
    -DCMAKE_CXX_FLAGS="${CMAKE_CXX_FLAGS}" \
    -DCMAKE_C_FLAGS="${CMAKE_C_FLAGS}" \
    -DCMAKE_EXE_LINKER_FLAGS="-flto"

echo "==> Building..."

cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "==> Stripping executable..."

aarch64-linux-gnu-strip "$BUILD_DIR/pvz-portable"

echo "==> Build information:"
file "$BUILD_DIR/pvz-portable"
ls -lh "$BUILD_DIR/pvz-portable"

echo "==> PortMaster build completed successfully."