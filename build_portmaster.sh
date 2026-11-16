#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="portmaster-build"

echo "==> Configuring PortMaster ARM64 build..."

# Safe "fast math" flags: aggressive FP optimization without breaking IEEE 754
SAFE_MATH_FLAGS="-fno-math-errno -fno-trapping-math -freciprocal-math -ffp-contract=fast"

# General optimization flags
OPT_FLAGS="-fomit-frame-pointer -fno-semantic-interposition -fvisibility=hidden"

# LTO (Link-Time Optimization) flags
# -flto enables whole-program optimization across translation units
# -flto=auto uses all available CPU cores for parallel LTO processing
LTO_FLAGS="-flto=auto"

# Combine all flags
CMAKE_CXX_FLAGS="-O2 ${SAFE_MATH_FLAGS} ${OPT_FLAGS} ${LTO_FLAGS}"
CMAKE_C_FLAGS="-O2 ${SAFE_MATH_FLAGS} ${OPT_FLAGS} ${LTO_FLAGS}"
CMAKE_EXE_LINKER_FLAGS="${LTO_FLAGS} -Wl,--gc-sections"

echo "==> Build configuration:"
echo "    CXX Flags: ${CMAKE_CXX_FLAGS}"
echo "    C Flags: ${CMAKE_C_FLAGS}"
echo "    Linker Flags: ${CMAKE_EXE_LINKER_FLAGS}"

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
    -DCMAKE_EXE_LINKER_FLAGS="${CMAKE_EXE_LINKER_FLAGS}"

echo "==> Building with LTO (this may take longer than usual)..."

cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "==> Stripping executable..."

aarch64-linux-gnu-strip "$BUILD_DIR/pvz-portable"

echo "==> Build information:"
file "$BUILD_DIR/pvz-portable"
ls -lh "$BUILD_DIR/pvz-portable"

echo "==> PortMaster build completed successfully.""