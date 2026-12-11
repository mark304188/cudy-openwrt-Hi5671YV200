# REQURIE ==================================================== #
if(CONFIG_EXT_LINUX_DIR)
    set(CONFIG_LINUX_KERNEL_DIR ${CONFIG_EXT_LINUX_DIR})
endif()
set(SYMVERS_DIR ${CMAKE_BINARY_DIR}/symvers)
set(BUILD_MODULES_LIST_DIR ${CMAKE_BINARY_DIR}/symvers)
set(LINUX_SDK_TARGET build_linux_sdk)
set(LINUX_SDK_TARGET_CLEAN clean_linux_sdk)
set(KBUILD_FILE ${CONFIG_CMAKE_DIR}/linux_mod_complie_cfg/Kbuild.tempalate)

# REQURIE ================================================END= #

# TARGET STYLE =========================================== #
set(TARGET_BUILD_PREFIX build_)
set(TARGET_CLEAN_PREFIX clean_)
set(TARGET_BUILD_POSTFIX)
set(TARGET_CLEAN_POSTFIX)
# TARGET STYLE ==========================================END= #

# MOD PUBLIC CONFIG =========================================== #
set(LIST_MOD_PUBLIC_INC
    ${LIST_MOD_PUBLIC_INC}
    ${CONFIG_BASIC_DIR}/include
    ${CONFIG_BASIC_DIR}/linux
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/include
    ${PROJECT_SOURCE_DIR}/include
)

string(TOUPPER ${CONFIG_SDK_VER_TYPE} TMP_CONFIG_SDK_VER_TYPE)
set(LIST_MOD_PUBLIC_DEF
    ${LIST_MOD_PUBLIC_DEF}
    HI_VERSION_${TMP_CONFIG_SDK_VER_TYPE}
)

set(LIST_MOD_PUBLIC_OPTIONS
    ${LIST_MOD_PUBLIC_OPTIONS}
    ${CONFIG_PUBLIC_LINUX_SEC_CFLAGS}
)

if (CMAKE_BUILD_TYPE MATCHES release)
    list(APPEND LIST_MOD_PUBLIC_OPTIONS
        -U__FILE__
        '-D__FILE__="NULL"'
        -Wno-builtin-macro-redefined
    )
endif()

# MOD PUBLIC CONFIG ======================================END= #

# CONFIG CHEAK =========================================== #
if (((TARGET_CLEAN_PREFIX STREQUAL TARGET_BUILD_PREFIX) OR (NOT TARGET_CLEAN_PREFIX AND NOT TARGET_BUILD_PREFIX))
AND
((TARGET_CLEAN_POSTFIX STREQUAL TARGET_BUILD_POSTFIX) OR (NOT TARGET_CLEAN_POSTFIX AND NOT TARGET_BUILD_POSTFIX))
)
    string(APPEND TARGET_CLEAN_POSTFIX _clean)
    # string(PREPEND TARGET_CLEAN_PREFIX clean_)
endif()

if (NOT EXISTS ${BUILD_MODULES_LIST_DIR})
    file(MAKE_DIRECTORY ${BUILD_MODULES_LIST_DIR})
endif()

if (NOT TARGET ${LINUX_SDK_TARGET})
    add_custom_target(${LINUX_SDK_TARGET})
    add_dependencies(build_all ${LINUX_SDK_TARGET})
endif()

if (NOT TARGET ${LINUX_SDK_TARGET_CLEAN})
    add_custom_target(${LINUX_SDK_TARGET_CLEAN})
    add_dependencies(clean_all ${LINUX_SDK_TARGET_CLEAN})
endif()

# 增加非项目不必要配置兼容性
if (NOT WHOLE_TAGET_NAME)
    string(REPLACE "${ROOT_DIR}/" "" TMP "${CMAKE_CURRENT_SOURCE_DIR}")
    string(REPLACE "/" "_" WHOLE_TAGET_NAME "${TMP}")
endif()

if (NOT BUILD_MODULES_LIST)
    set(BUILD_MODULES_LIST "undefiend_project_target_list.txt")
endif()
# CONFIG CHEAK ==========================================END= #

# # CONFIG ==================================================== #
file(WRITE ${BUILD_MODULES_LIST_DIR}/${BUILD_MODULES_LIST} "") # 未来特性
if (NOT TARGET ${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX})
    add_custom_target(${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX})
    add_dependencies(${LINUX_SDK_TARGET} ${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX})

    add_custom_target(${TARGET_CLEAN_PREFIX}${WHOLE_TAGET_NAME}${TARGET_CLEAN_POSTFIX})
    add_dependencies(${LINUX_SDK_TARGET_CLEAN} ${TARGET_CLEAN_PREFIX}${WHOLE_TAGET_NAME}${TARGET_CLEAN_POSTFIX})
endif()
# # CONFIG =================================================END= #

include(${CONFIG_CMAKE_DIR}/compile_linux_ko.cmake)
include(${CONFIG_CMAKE_DIR}/toolchains/${CONFIG_TOOLCHAIN_LINUX_DRV}.cmake)
