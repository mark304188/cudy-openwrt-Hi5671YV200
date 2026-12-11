#===============================================================================
# @brief    cmake toolchains
# Copyright (c) CompanyNameMagicTag 2022-2022. All rights reserved.
#===============================================================================
set(CONFIG_TOOLCHAIN_NAME "linx_llvm_binary_release")
set(CMAKE_SYSTEM_NAME Linux)

set(CMAKE_C_COMPILER ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/clang)

set(CMAKE_CXX_COMPILER ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/clang++)

set(CMAKE_ASM_COMPILER ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/clang)

set(CMAKE_CPP_COMPILER ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/clang-cpp)

set(CMAKE_C_COMPILER_AR ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-ar)
set(CMAKE_C_COMPILER_LINKER ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-ld)
set(CMAKE_C_COMPILER_RANLIB ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-ranlib)
set(CMAKE_OBJDUMP ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-objdump)
set(CMAKE_STRIP ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-strip)
set(CMAKE_OBJCOPY ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-objcopy)
set(CMAKE_LINKER ${CMAKE_C_COMPILER_LINKER})
set(CMAKE_AR ${CMAKE_C_COMPILER_AR})
set(CMAKE_RANLIB ${CMAKE_C_COMPILER_RANLIB})

set(CONFIG_CROSS_COMPILE ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/bin/riscv32/riscv32-unknown-elf-)

set(CONFIG_CROSSTOOLS_LIB_DIR ${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/riscv32-elf/lib/rv32imc_ilp32)

include_directories(${CONFIG_CROSSTOOLS_DIR}/linx-llvm-binary-release/riscv32-elf/include)
# linx-llvm-binary-release/riscv32-elf/lib/rv32imfc_ilp32/libgloss.a
# linx-llvm-binary-release/riscv32-elf/lib/rv32imc_ilp32/libgloss.a
