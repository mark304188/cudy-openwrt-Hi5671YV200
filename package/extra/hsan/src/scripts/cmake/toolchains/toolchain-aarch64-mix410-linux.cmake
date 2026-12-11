#===============================================================================
# @brief    cmake toolchains
# Copyright (c) CompanyNameMagicTag 2022-2023. All rights reserved.
#===============================================================================
set(CONFIG_TOOLCHAIN_NAME "aarch64-mix410-linux")
set(CMAKE_SYSTEM_NAME Linux)

set(CMAKE_SKIP_RPATH TRUE)

set(CMAKE_C_COMPILER ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-gcc)

set(CMAKE_CXX_COMPILER ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-g++)

set(CMAKE_ASM_COMPILER ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-gcc)

set(CMAKE_C_COMPILER_AR ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-ar)
set(CMAKE_C_COMPILER_LINKER ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-ld)
set(CMAKE_C_COMPILER_RANLIB ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-ranlib)
set(CMAKE_OBJDUMP ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-objdump)
set(CMAKE_STRIP ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-strip)
set(CMAKE_OBJCOPY ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-objcopy)
set(CMAKE_TARGET_DIR ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/sysroot/usr)
# lgcc
set(CMAKE_TARGET_LIB_DIR ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/lib/gcc/aarch64-linux-musl/10.3.0)

set(CMAKE_LINKER ${CMAKE_C_COMPILER_LINKER})
set(CMAKE_AR ${CMAKE_C_COMPILER_AR})
set(CMAKE_RANLIB ${CMAKE_C_COMPILER_RANLIB})
set(CONFIG_CROSS_COMPILE ${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/host_bin/aarch64-linux-gnu-)

include_directories(${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/target/usr/include)
include_directories(${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/lib/gcc/aarch64-linux-musl/10.3.0/include)
include_directories(${CONFIG_CROSSTOOLS_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/aarch64-linux-musl/include/c++/10.3.0/aarch64-linux-musl)
