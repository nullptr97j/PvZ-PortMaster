FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

# ── 1. Multiarch setup: amd64 from archive, arm64 from ports ──
RUN dpkg --add-architecture arm64 && \
    printf 'deb [arch=amd64] http://archive.ubuntu.com/ubuntu jammy main universe\ndeb [arch=amd64] http://archive.ubuntu.com/ubuntu jammy-updates main universe\ndeb [arch=amd64] http://security.ubuntu.com/ubuntu jammy-security main universe\ndeb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports jammy main universe\ndeb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports jammy-updates main universe\ndeb [arch=arm64] http://ports.ubuntu.com/ubuntu-ports jammy-security main universe\n' > /etc/apt/sources.list && \
    apt-get update && \
    apt-get install -y --no-install-recommends \
        # ── Host build tools & GCC 11 cross-compiler ──
        build-essential \
        gcc-aarch64-linux-gnu \
        g++-aarch64-linux-gnu \
        cmake \
        ninja-build \
        pkg-config \
        git \
        ca-certificates \
        wget \
        xz-utils \
        # ── Wayland build tools (host-side amd64 for wayland-scanner) ──
        libwayland-bin \
        wayland-protocols \
        # ── SDL3 Audio (arm64) ──
        libasound2-dev:arm64 \
        libpulse-dev:arm64 \
        # ── SDL3 System / Input (arm64) ──
        libudev-dev:arm64 \
        libdbus-1-dev:arm64 \
        libusb-1.0-0-dev:arm64 \
        libhidapi-dev:arm64 \
        # ── SDL3 KMSDRM (arm64) ──
        libdrm-dev:arm64 \
        libgbm-dev:arm64 \
        libegl1-mesa-dev:arm64 \
        libgles2-mesa-dev:arm64 \
        # ── SDL3 Wayland (arm64) ──
        libwayland-dev:arm64 \
        libxkbcommon-dev:arm64 \
        # ── Game dependencies (arm64) ──
        libopenmpt-dev:arm64 \
        zlib1g-dev:arm64 \
        # ── C++20 format alternative: {fmt} (arm64) ──
        libfmt-dev:arm64 && \
    rm -rf /var/lib/apt/lists/*

# ── 2. Force GCC 11 cross-compiler ──
ENV CC=aarch64-linux-gnu-gcc
ENV CXX=aarch64-linux-gnu-g++
ENV AR=aarch64-linux-gnu-gcc-ar
ENV RANLIB=aarch64-linux-gnu-gcc-ranlib

# ── 3. pkg-config: point at arm64 libraries only ──
ENV PKG_CONFIG_PATH=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig
ENV PKG_CONFIG_SYSROOT_DIR=/
ENV PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig:/usr/share/pkgconfig

WORKDIR /workspace
CMD ["/bin/bash"]
