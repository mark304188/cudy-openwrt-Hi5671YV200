# 指定编译工具链
include(${CONFIG_CMAKE_DIR}/toolchains/toolchain-host.cmake)

add_executable(hi_addecc addecc.c)
add_dependencies(build_all hi_addecc)
