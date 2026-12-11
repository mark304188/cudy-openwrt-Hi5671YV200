#===============================================================================
# @brief    cmake toolchains
# Copyright (c) CompanyNameMagicTag 2022-2022. All rights reserved.
#===============================================================================
set(CONFIG_TOOLCHAIN_NAME "cc_riscv32_musl")
set(CONFIG_CROSSTOOLS_DIR ${CONFIG_TOOLS_DIR}/cross_toolchain)
set(CONFIG_HOSTTOOLS_DIR ${CONFIG_TOOLS_DIR})

set(CMAKE_C_COMPILER ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-gcc)

set(CMAKE_CXX_COMPILER ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-g++)

set(CMAKE_ASM_COMPILER ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-gcc)

set(CMAKE_CPP_COMPILER ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-cpp)

set(CMAKE_C_COMPILER_AR ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-ar)
set(CMAKE_C_COMPILER_LINKER ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-ld)
set(CMAKE_C_COMPILER_RANLIB ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-ranlib)
set(CMAKE_OBJDUMP ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-objdump)
set(CMAKE_STRIP ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-strip)
set(CMAKE_OBJCOPY ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-objcopy)
set(CMAKE_LINKER ${CMAKE_C_COMPILER_LINKER})
set(CMAKE_AR ${CMAKE_C_COMPILER_AR})
set(CMAKE_RANLIB ${CMAKE_C_COMPILER_RANLIB})
set(CONFIG_CROSS_COMPILE ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/bin/riscv32-linux-musl-)
set(CMAKE_TARGET_DIR ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/sysroot/usr)
set(CMAKE_TARGET_LIB_DIR ${CONFIG_CROSSTOOLS_DIR}/cc_riscv32_musl/lib/gcc/riscv32-linux-musl/7.3.0)

# include_directories(${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/target/usr/include)
