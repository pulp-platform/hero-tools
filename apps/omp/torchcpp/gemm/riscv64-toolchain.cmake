# Minimal cross-compilation toolchain for riscv64 Linux
# Adjust paths below to match your Buildroot output paths

# Set the system name and processor
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR riscv64)

# Set the path to the toolchain executables
set(TOOLCHAIN_PREFIX /scratch/msc25f15/hero-tools/cva6-sdk/buildroot/output/host/bin/riscv64-buildroot-linux-gnu)

# Set the compilers
set(CMAKE_C_COMPILER ${TOOLCHAIN_PREFIX}-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_PREFIX}-g++)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_PREFIX}-gcc)

# Set the sysroot (this is the target root FS used for includes and libraries)
set(CMAKE_SYSROOT /scratch/msc25f15/hero-tools/cva6-sdk/buildroot/output/host/riscv64-buildroot-linux-gnu/sysroot)

# Set include and library search paths to point into the sysroot
set(CMAKE_FIND_ROOT_PATH ${CMAKE_SYSROOT})

# Allow CMake to search both in sysroot and absolute paths
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_PACKAGE ONLY)

# Avoid toolchain file overriding project search paths
set(CMAKE_C_COMPILER_TARGET riscv64-buildroot-linux-gnu)
set(CMAKE_CXX_COMPILER_TARGET riscv64-buildroot-linux-gnu)

# # Optional: avoid warnings about ABI or incompatible settings
# set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)