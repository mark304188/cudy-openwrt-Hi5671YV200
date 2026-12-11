cmake_minimum_required(VERSION 3.13)

# 工程名称
project(HOSTTOOL)

# 指定编译工具链
include(${CONFIG_CMAKE_DIR}/toolchains/toolchain-host.cmake)

set(LIST_HOSTTOOL)
set(LIST_HOSTTOOL_RELEASE_FILE)
list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt)
string(REPLACE ${CMAKE_SOURCE_DIR} ${CONFIG_RELEASE_DIR} CURRENT_RELEASE_DIR ${CMAKE_CURRENT_SOURCE_DIR})

add_compile_options(-Werror -Wall -Wextra -Wno-deprecated-declarations)

if(CONFIG_HOSTTOOL_FILE_ADD_CRC STREQUAL ON)
    add_executable(addecc hi_tools_file_add_crc32.c)
    list(APPEND LIST_HOSTTOOL fileaddcrc)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_tools_file_add_crc32.c)
endif()

if(CONFIG_HOSTTOOL_CLITRANS STREQUAL ON)
    add_executable(clitrans hi_tools_cli.c)
    list(APPEND LIST_HOSTTOOL clitrans)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_tools_cli.c)
endif()

if(CONFIG_HOSTTOOL_FILEADDCRC STREQUAL ON)
    add_executable(fileaddcrc hi_tools_file_add_crc32.c)
    list(APPEND LIST_HOSTTOOL fileaddcrc)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_tools_file_add_crc32.c)
endif()

if(CONFIG_HOSTTOOL_RSA_GEN STREQUAL ON)
    add_executable(rsa_gen hi_rsa_gen.c)
    list(APPEND LIST_HOSTTOOL rsa_gen)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_rsa_gen.c)
endif()

if(CONFIG_HOSTTOOL_RSA_SIGN STREQUAL ON)
    add_executable(rsa_sign hi_rsa_sign.c)
    list(APPEND LIST_HOSTTOOL rsa_sign)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_rsa_sign.c)
endif()

if(CONFIG_HOSTTOOL_RAND_GEN STREQUAL ON)
    add_executable(rand_gen hi_rand_gen.c)
    list(APPEND LIST_HOSTTOOL rand_gen)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_rand_gen.c)
endif()

if(CONFIG_HOSTTOOL_OS_ENC STREQUAL ON)
    add_executable(os_enc hi_os_encrypt.c)
    list(APPEND LIST_HOSTTOOL os_enc)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_os_encrypt.c)
endif()

if(CONFIG_HOSTTOOL_OS_ENC_TEE STREQUAL ON)
    add_executable(os_enc_tee hi_os_encrypt_tee.c)
    list(APPEND LIST_HOSTTOOL os_enc_tee)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_os_encrypt_tee.c)
endif()

if(CONFIG_HOSTTOOL_BOOT_PACK STREQUAL ON)
    add_executable(boot_pack hi_boot_multi.c)
    list(APPEND LIST_HOSTTOOL boot_pack)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_boot_multi.c)
endif()

if(CONFIG_HOSTTOOL_SEC_BOOT_IMG_PACK STREQUAL ON)
    add_executable(sec_boot_img_pack hi_rsa_gen_image.c)
    list(APPEND LIST_HOSTTOOL sec_boot_img_pack)
    list(APPEND LIST_HOSTTOOL_RELEASE_FILE ${CMAKE_CURRENT_SOURCE_DIR}/hi_rsa_gen_image.c)
endif()

add_custom_target(prebuild_hosttool
    COMMAND cp -rf ${CMAKE_CURRENT_SOURCE_DIR}/mkp ./
    COMMAND mkdir -p ${CONIFG_INSTALL_MIDDLEWARE_DIR}
)
add_dependencies(prebuild_hosttool ${LIST_HOSTTOOL})
add_dependencies(prebuild_all prebuild_hosttool)

add_custom_target(build_hosttool)
add_dependencies(build_hosttool ${LIST_HOSTTOOL})

add_subdirectory(hi_multi_upg_package)
add_subdirectory(hi_shardingimage)
add_subdirectory(hi_makeimage)

if(CONFIG_HOSTTOOL_RELEASE_TYPE STREQUAL BIN)
    add_custom_target(release_hosttool
        COMMAND mkdir -p ${CURRENT_RELEASE_DIR}
        COMMAND cp -rf ${LIST_HOSTTOOL} ${CURRENT_RELEASE_DIR}
    )
    add_dependencies(release_tools release_hosttool)

    add_custom_target(client_build_hosttool
        COMMAND cp -rf ${LIST_HOSTTOOL} ${CMAKE_CURRENT_BINARY_DIR}
    )
else()
    add_custom_target(release_hosttool
        COMMAND mkdir -p ${CURRENT_RELEASE_DIR}
        COMMAND cp -rf ${LIST_HOSTTOOL_RELEASE_FILE} ${CURRENT_RELEASE_DIR}
    )
    add_dependencies(release_tools release_hosttool)
    add_custom_target(client_prebuild_hosttool)
    add_dependencies(client_prebuild_hosttool prebuild_hosttool)
    add_dependencies(client_prebuild_all client_prebuild_hosttool)
endif()
