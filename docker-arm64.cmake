# Toolchain file for cross-compiling inside the Debian Bullseye Container
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)

# Set compilers to the internal Debian container crossbuild assets
set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)
set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
set(CMAKE_ASM_COMPILER aarch64-linux-gnu-gcc)

# Standard cross-compile search configurations
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# ── ARM64 CPU Tuning ──
# cortex-a55 is the sweet spot for PortMaster: covers RGB30, RG353, RG405, Miyoo Mini+, etc.
# It's still ARMv8.0-A compatible, so it runs on older devices like RG35XX (cortex-a53).
# If you want maximum compatibility, use cortex-a53 instead.
# If you only target newer devices (Retroid Pocket 4 Pro, Odin 2), you could use cortex-a76.
set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS}   -mcpu=cortex-a53 -mtune=cortex-a53")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mcpu=cortex-a53 -mtune=cortex-a53")