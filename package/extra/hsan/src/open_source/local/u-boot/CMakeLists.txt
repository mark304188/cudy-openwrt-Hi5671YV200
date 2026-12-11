add_custom_target(prebuild_uboot_unzip
    COMMAND ${CMAKE_COMMAND} -E rm -rf
        ${CMAKE_CURRENT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
    COMMAND ${CMAKE_COMMAND} -E tar -xf
        ${CMAKE_CURRENT_SOURCE_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}.tar.bz2
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

if(EXISTS
    ${CMAKE_CURRENT_SOURCE_DIR}/patch-u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/board/hisilicon/${CONFIG_CHIP_NAME}
)
    message(WARNING ${CMAKE_CURRENT_SOURCE_DIR}/patch-u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/board/hisilicon/${CONFIG_CHIP_NAME})
    add_custom_target(prebuild_uboot_patch
        DEPENDS prebuild_uboot_unzip
        COMMAND bash ${CONFIG_SHELL_DIR}/gen_patch.sh ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_BINARY_DIR} u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
    )

elseif(EXISTS ${CONFIG_CHIP_DIR}/u-boot/patch_hisi)
    add_custom_target(prebuild_uboot_patch
        DEPENDS prebuild_uboot_unzip
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CONFIG_CHIP_DIR}/u-boot/patch_hisi/
            ${CMAKE_CURRENT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/
        COMMAND patch -p0 < ${CONFIG_CHIP_DIR}/u-boot/patch-cmake/${CONFIG_OPENSRC_VERSION_UBOOT}-patch.patch
        COMMAND ${CMAKE_COMMAND} -E copy ${CONFIG_CHIP_DIR}/u-boot/patch-cmake/Makefile
            ${CMAKE_CURRENT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/Makefile
        COMMENT "patching ${CONFIG_CHIP_DIR}/u-boot/patch_hisi"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )
else()
    message(FATAL_ERROR "${CONFIG_CHIP_NAME} doesn't exist patch!")
endif()

add_custom_target(prebuild_uboot
    DEPENDS
        prebuild_uboot_patch
        prebuild_uboot_unzip
)

add_dependencies(prebuild_all prebuild_uboot)
