#!/usr/bin/env bash

set -euo pipefail

IMAGE_NAME="pvz-portmaster-build"
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"

echo "==> Building Docker image..."
docker build \
    --tag "$IMAGE_NAME" \
    "$SCRIPT_DIR"

echo "==> Building PortMaster target..."
docker run --rm \
    --mount "type=bind,source=$SCRIPT_DIR,target=/workspace" \
    "$IMAGE_NAME" \
    ./build_portmaster.sh