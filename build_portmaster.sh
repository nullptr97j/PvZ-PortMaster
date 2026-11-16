#!/usr/bin/env bash

set -euo pipefail

BUILD_DIR="portmaster-build"

echo "==> Configuring PortMaster ARM64 build..."

cmake \
    -S . \
    -B "$BUILD_DIR" \
    -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE="$PWD/docker-arm64.cmake" \
    -DCMAKE_BUILD_TYPE=Release \
    -DPVZP_PORTMASTER=ON \
    -DLOW_MEMORY=ON \
    -DCMAKE_CXX_FLAGS="-fno-omit-frame-pointer" \
    -DCMAKE_C_FLAGS="-fno-omit-frame-pointer"

echo "==> Building..."

cmake --build "$BUILD_DIR" --parallel "$(nproc)"

echo "==> Stripping executable..."

aarch64-linux-gnu-strip "$BUILD_DIR/pvz-portable"

echo "==> Build information:"
file "$BUILD_DIR/pvz-portable"
ls -lh "$BUILD_DIR/pvz-portable"

echo "==> PortMaster build completed successfully."