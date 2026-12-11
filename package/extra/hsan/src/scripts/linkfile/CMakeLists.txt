cmake_minimum_required(VERSION 3.14.1)

project(HSAN)
# set(CMAKE_VERBOSE_MAKEFILE ON)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
find_program (CCACHE ccache)
if(CCACHE)
    set(CMAKE_CXX_COMPILER_LAUNCHER ${CCACHE} CACHE STRING "CXX compiler launcher" FORCE)
    set(CMAKE_C_COMPILER_LAUNCHER ${CCACHE} CACHE STRING "C compiler launcher" FORCE)
    set(CMAKE_C_LINKER_LAUNCHER ${CCACHE} CACHE STRING "C link launcher" FORCE)
else()
    message(WARNING CCACHE-NOTFOUND)
endif()

set(NEW_CIE_CLI True)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)
set(CONFIG_OPENSRC_HOST_PLATFORM arm-hsan-linux)
set(ROOT_DIR "${PROJECT_SOURCE_DIR}")
# 开启支持asan功能
# set(CONFIG_ASAN ON)

set(CONFIG_HSAN_OH OFF)

# top target for client
add_custom_target(client_prebuild_all)
add_custom_target(client_build_all)

# top target for HSAN
add_custom_target(prebuild_all)
add_custom_target(build_all)
add_custom_target(clean_all)
add_custom_target(delete_all)
add_custom_target(release_all)

include(CMakeDependentOption)
include(${ROOT_DIR}/scripts/cmake/pubilic_compile_flags.cmake)
include("${ROOT_DIR}/scripts/cmake/const_variable.cmake")
include("${ROOT_DIR}/scripts/cmake/basic_func.cmake")
include("${ROOT_DIR}/scripts/cmake/release_func.cmake")
include("${CONFIG_CHIP_DIR}/common/cmake/component_list.cmake")
inculde_if_exists("${CONFIG_CHIP_DIR}/common/cmake/parameter_info.cmake")
include("${ROOT_DIR}/scripts/cmake/build_type_cfg.cmake")
include("${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/cmake/product_info.cmake")
include("${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/cmake/mod_list.cmake")
include("${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/cmake/compile_flags.cmake")
inculde_if_exists("${CONFIG_CHIP_DIR}/product_${CONFIG_DEVICE_NAME}/cmake/mod_list.cmake")
inculde_if_exists("${CONFIG_CHIP_DIR}/product_${CONFIG_DEVICE_NAME}/cmake/compile_flags.cmake")

include(${ROOT_DIR}/scripts/cmake/build_sys_cfg.cmake)
include("${ROOT_DIR}/scripts/cmake/linux_config.cmake")
include(${CONFIG_CMAKE_DIR}/compile_app.cmake)

replace_extern_config()

if (CONFIG_COMPONENT_DTS STREQUAL ON)
    add_subdirectory(${CONFIG_DTS_DIR})
endif()
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/interim_bin)
    add_subdirectory(interim_bin)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/hi5622v100)
    include(${ROOT_DIR}/scripts/linkfile/hi5622v100/5622v100_build.cmake)
endif()
if (CONFIG_WUYI STREQUAL ON AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/hi5620v100)
    add_subdirectory(hi5620v100)
endif()

add_subdirectory(hisilicon)
add_subdirectory(open_source)

add_subdirectory(solution)
add_subdirectory(platform)
add_subdirectory(tools)
if (CONFIG_COMPONENT_GATEWAY STREQUAL ON AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/gateway)
    add_subdirectory(gateway)
endif()
if (CONFIG_COMPONENT_VENDORS STREQUAL ON)
    add_subdirectory(vendors)
endif()

if (CONFIG_INNER_CHIP STREQUAL ON)
    add_subdirectory(${CONFIG_CHIP_DIR})
endif()

if (CONFIG_LLT STREQUAL ON AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/llt)
    add_subdirectory(llt)
endif()

include("${ROOT_DIR}/scripts/cmake/mkp.cmake")

release_self()
release_dir(scripts chip/${CONFIG_CHIP_NAME})

file(REAL_PATH ${CMAKE_BINARY_DIR} DELETE_BUILD_DIR)
if("${DELETE_BUILD_DIR}" STREQUAL "" OR "${DELETE_BUILD_DIR}" STREQUAL "/")
    message(FATAL_ERROR "Modification of (CMAKE_BINARY_DIR) is prohibited or use '/' as cmake build directory")
endif()
add_custom_command(TARGET delete_all
    COMMAND ${CMAKE_COMMAND} -E rm -r ${CONFIG_INSTALL_DIR}
    COMMENT "delete ${CONFIG_INSTALL_DIR}"
)
add_custom_command(TARGET delete_all
    COMMAND ${CMAKE_COMMAND} -E rm -r ${DELETE_BUILD_DIR}/*
    COMMENT "delete ${DELETE_BUILD_DIR}/*"
)
add_custom_command(TARGET delete_all
    COMMENT "The output and build directories have been deleted. Rebuild the directories"
)

add_custom_target(codecheck
    DEPENDS build_gateway_app
)
 
add_custom_target(pre_codecheck
    DEPENDS prebuild_open_source
)