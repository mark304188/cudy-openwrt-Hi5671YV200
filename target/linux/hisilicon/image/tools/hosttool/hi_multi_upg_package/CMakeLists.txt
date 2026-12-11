# 指定编译工具链
include(${CONFIG_CMAKE_DIR}/toolchains/toolchain-host.cmake)

add_executable(hi_pkger hi_tools_pkger.c hi_tools_util.c)
find_library(CYRPTO_HOST NAMES crypto REQUIRED)
target_link_libraries(hi_pkger PRIVATE ${CYRPTO_HOST})

add_custom_command(TARGET hi_pkger
    COMMAND cp -af hi_mk_upgpkg
        privatekey.pem
        config_*.ini
        ${CMAKE_CURRENT_BINARY_DIR}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_dependencies(build_all hi_pkger)

add_executable(hi_onetrack_pkger hi_tools_onetrack_pkger.c hi_tools_util.c)
add_custom_command(TARGET hi_onetrack_pkger
    COMMAND cp -af onetrack_sample
        ${CMAKE_CURRENT_BINARY_DIR}
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_dependencies(build_all hi_onetrack_pkger)

add_executable(hi_multiupg_ini hi_tools_multiupg_ini.c)
add_dependencies(build_all hi_multiupg_ini)
