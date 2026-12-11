cmake_minimum_required(VERSION 3.13)

project(OPEN_SOURCE)

execute_process( COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CONFIG_OPENSRC_INCLUDE_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CONFIG_OPENSRC_PUB_ROOTFS_DIR}
    COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CONFIG_OPENSRC_PUB_ROOTFS_DIR}/bin
    COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CONFIG_OPENSRC_PUB_ROOTFS_DIR}/lib
    COMMAND ${CMAKE_COMMAND} -E make_directory
    ${CONFIG_OPENSRC_PUB_ROOTFS_DIR}/usr
)

add_custom_target(prebuild_open_source)
add_custom_target(build_open_source)
add_custom_target(client_prebuild_open_source)
add_custom_target(client_build_open_source)
add_subdirectory(local)
#add_subdirectory(center)

add_dependencies(prebuild_all prebuild_open_source)
add_dependencies(build_all build_open_source)
add_dependencies(client_prebuild_all client_prebuild_open_source)
add_dependencies(client_build_all client_build_open_source)
