#===============================================================================
# @brief    public interface library
# Copyright (c) CompanyNameMagicTag 2024-2024. All rights reserved.
#===============================================================================

# 全局编译选项
set(CMAKE_C_FLAGS_DEBUG "-g")
set(CMAKE_C_FLAGS_RELEASE "")
set(CMAKE_C_FLAGS_TRUBO "")
set(CMAKE_C_FLAGS_USER "")

# 链接动态asan使用
add_library(asan.so INTERFACE)
target_compile_options(asan.so INTERFACE
    -fsanitize=address
)
target_link_options(asan.so INTERFACE
    -lasan -latomic
)

add_library(gateway_public_flag INTERFACE)
target_link_options(gateway_public_flag INTERFACE
    -Wl,--warn-once
)
