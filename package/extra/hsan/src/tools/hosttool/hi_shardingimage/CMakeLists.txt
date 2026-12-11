include(${CONFIG_CMAKE_DIR}/toolchains/toolchain-host.cmake)

add_executable(hi_shardingimage hi_shardingimage.c)
add_dependencies(build_all hi_shardingimage)