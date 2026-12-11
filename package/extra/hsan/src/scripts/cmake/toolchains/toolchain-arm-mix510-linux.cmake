#===============================================================================
# @brief    cmake toolchains
# Copyright (c) CompanyNameMagicTag 2022-2022. All rights reserved.
#===============================================================================
set(CONFIG_TOOLCHAIN_NAME "arm-mix510-linux")

set(CMAKE_SKIP_RPATH TRUE)

set(CONFIG_TOOLCHAIN_PREFIX arm-mix510-linux-)

set(CONFIG_TOOLCHAIN_ROOT ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux)

set(CMAKE_C_COMPILER ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-gcc)

set(CMAKE_CXX_COMPILER ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-g++)

set(CMAKE_ASM_COMPILER ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-gcc)

set(CMAKE_CPP_COMPILER ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-cpp)

set(CMAKE_C_COMPILER_AR ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-ar)
set(CMAKE_C_COMPILER_RANLIB ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-ranlib)
set(CMAKE_C_COMPILER_LINKER ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-ld)
set(CMAKE_OBJDUMP ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-objdump)
set(CMAKE_STRIP ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-strip)
set(CMAKE_NM ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-nm)
set(CMAKE_OBJCOPY ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-objcopy)
set(CMAKE_TARGET_DIR ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/target/usr)

set(CMAKE_LINKER ${CMAKE_C_COMPILER_LINKER})
set(CMAKE_AR ${CMAKE_C_COMPILER_AR})
set(CMAKE_RANLIB ${CMAKE_C_COMPILER_RANLIB})
# lgcc
set(CMAKE_TARGET_LIB_DIR ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/lib/gcc/arm-linux-musleabi/10.3.0)

set(CONFIG_CROSS_COMPILE ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/bin/arm-mix510-linux-)

include_directories(${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/target/usr/include)
set(CONFIG_CROSS_COMPILE_CXX_INC ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/arm-linux-musleabi/include/c++/10.3.0)
set(CONFIG_CROSS_COMPILE_LIB_DIR ${CONFIG_CROSSTOOLS_DIR}/arm-mix510-linux/arm-mix510-linux/target/usr/lib)
