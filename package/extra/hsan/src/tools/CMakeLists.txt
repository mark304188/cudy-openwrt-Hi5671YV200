#===============================================================================
# @brief    cmake mod list
# Copyright (c) CompanyNameMagicTag 2022-2022. All rights reserved.
#===============================================================================
cmake_minimum_required(VERSION 3.13)

# 工程名称
project(TOOLS)

set(LIST_TOOLS_RELEASE_FILE)
list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt)
string(REPLACE ${CMAKE_SOURCE_DIR} ${CONFIG_RELEASE_DIR} CURRENT_RELEASE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

set(LIST_TOOLS_INSTALL)
if(CONFIG_COMPONENT_HARMONY_L0 STREQUAL ON)
    list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/harmony)
    list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/harmony)
endif()

if(CONFIG_COMPONENT_MICRO STREQUAL ON)
    list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/micro)
    list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/micro)
endif()

if(CONFIG_COMPONENT_DTS STREQUAL ON)
    list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/dtbotool.py)
    list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/mkdtboimg.py)
    list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/dtbotool.py)
    list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/mkdtboimg.py)
endif()

if(CONFIG_COMPONENT_TEE STREQUAL ON)
    list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/itrustee_signtools)
    list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/itrustee_signtools)
endif()

list(APPEND LIST_TOOLS_INSTALL ${CMAKE_CURRENT_SOURCE_DIR}/image_sign_pack)
list(APPEND LIST_TOOLS_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/image_sign_pack)

# add_custom_target(prebuild_tools
#     COMMAND cp ${LIST_TOOLS_INSTALL} ${CMAKE_CURRENT_BINARY_DIR}
# )
# add_dependencies(prebuild_all prebuild_tools)

add_custom_target(release_tools
    COMMAND mkdir -p ${CURRENT_RELEASE_DIR}
    COMMAND cp -rf ${LIST_TOOLS_RELEASE_FILE} ${CURRENT_RELEASE_DIR}
)
add_dependencies(release_all release_tools)

if (CONFIG_COMPONENT_HOSTTOOL STREQUAL ON)
    add_subdirectory(hosttool)
endif()

add_subdirectory(cross_toolchain)
