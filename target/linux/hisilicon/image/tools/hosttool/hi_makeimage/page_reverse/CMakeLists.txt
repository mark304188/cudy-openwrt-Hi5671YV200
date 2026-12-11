# 指定编译工具链
include(${CONFIG_CMAKE_DIR}/toolchains/toolchain-host.cmake)

add_executable(hi_page_reverse page_reverse.c)
add_dependencies(build_all hi_page_reverse)
