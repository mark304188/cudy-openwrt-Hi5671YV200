# cmake 最低版本需求
cmake_minimum_required(VERSION 3.13)

# 工程名称
project(HI_UBOOT)

# set(CUSTOM_PROJECT_TARGET build_static_src_hisi_lib)
# add_custom_target(${CUSTOM_PROJECT_TARGET})

if (NOT NEW_CIE_CLI)
# Do Nothing
set(CUSTOM_PROJECT_TARGET build_static_src_hisi_lib)
add_custom_target(${CUSTOM_PROJECT_TARGET})
add_custom_target(build_mbedtls)
# 接受上层传下来的环境变量
message(STATUS "PLAT_KERNEL_ARCH=${PLAT_KERNEL_ARCH}")
message(STATUS "CONFIG_CHIP_NAME=${CONFIG_CHIP_NAME}")
message(STATUS "UBOOT_VERSION=${UBOOT_VERSION_DIR}")
message(STATUS "CONFIG_UBOOT_BOOT_TAGS=${CONFIG_UBOOT_BOOT_TAGS}")
message(STATUS "CONFIG_UBOOT_CLK=${CONFIG_UBOOT_CLK}")
message(STATUS "CONFIG_UBOOT_USB=${CONFIG_UBOOT_USB}")
message(STATUS "CONFIG_UBOOT_CRG=${CONFIG_UBOOT_CRG}")
message(STATUS "CONFIG_UBOOT_FASTBOOT=${CONFIG_UBOOT_FASTBOOT}")
message(STATUS "CONFIG_UBOOT_FLASH=${CONFIG_UBOOT_FLASH}")
message(STATUS "CONFIG_UBOOT_GET_RSTINFO=${CONFIG_UBOOT_GET_RSTINFO}")
message(STATUS "CONFIG_UBOOT_IRQ=${CONFIG_UBOOT_IRQ}")
message(STATUS "CONFIG_UBOOT_LSW_PSA=${CONFIG_UBOOT_LSW_PSA}")
message(STATUS "CONFIG_UBOOT_LSW_PFE=${CONFIG_UBOOT_LSW_PFE}")
message(STATUS "CONFIG_UBOOT_LSW_DP=${CONFIG_UBOOT_LSW_DP}")
message(STATUS "CONFIG_UBOOT_NET=${CONFIG_UBOOT_NET}")
message(STATUS "CONFIG_UBOOT_NET_PCU=${CONFIG_UBOOT_NET_PCU}")
message(STATUS "CONFIG_UBOOT_NET_PIE=${CONFIG_UBOOT_NET_PIE}")
message(STATUS "CONFIG_UBOOT_QSPI=${CONFIG_UBOOT_QSPI}")
message(STATUS "CONFIG_UBOOT_RESET=${CONFIG_UBOOT_RESET}")
message(STATUS "CONFIG_UBOOT_TIMER=${CONFIG_UBOOT_TIMER}")
message(STATUS "CONFIG_UBOOT_TRNG=${CONFIG_UBOOT_TRNG}")
message(STATUS "CONFIG_UBOOT_WDT=${CONFIG_UBOOT_WDT}")
message(STATUS "CONFIG_UBOOT_MULTIUPG=${CONFIG_UBOOT_MULTIUPG}")
message(STATUS "SOLUTION_UBOOT_MMC=${SOLUTION_UBOOT_MMC}")
message(STATUS "SOLUTION_UBOOT_QSPI=${SOLUTION_UBOOT_QSPI}")
message(STATUS "SOLUTION_UBOOT_UPGRATE=${SOLUTION_UBOOT_UPGRATE}")
message(STATUS "SOLUTION_UBOOT_FLASH_WP=${SOLUTION_UBOOT_FLASH_WP}")
message(STATUS "SOLUTION_UBOOT_OCRAM=${SOLUTION_UBOOT_OCRAM}")
message(STATUS "CONFIG_BOOT_UNSECBOOT=${CONFIG_BOOT_UNSECBOOT}")
message(STATUS "UBOOT_VER_TYPE=${UBOOT_VER_TYPE}")
message(STATUS "PLAT_TEE=${PLAT_TEE}")

include_directories(${CMAKE_SOURCE_DIR}/${CONFIG_CHIP_NAME}/)
include_directories(${UBOOT_VERSION_DIR}/arch/arm/include/)
include_directories(${CMAKE_SOURCE_DIR}/../basic/include)
include_directories(${CMAKE_SOURCE_DIR}/secboot/arch/arm/chip/${CONFIG_CHIP_NAME})

# 递归添加头文件
function(include_sub_directories_recursively dir)
    if (IS_DIRECTORY ${dir})
        include_directories(${dir})
    endif()

    file(GLOB ALL_SUB RELATIVE ${dir} ${dir}/*)
    foreach(sub ${ALL_SUB})
        if (IS_DIRECTORY ${dir}/${sub})
        include_sub_directories_recursively(${dir}/${sub})
        endif()
    endforeach()
endfunction()

include_sub_directories_recursively(${UBOOT_VERSION_DIR}/include)
include_sub_directories_recursively(${CMAKE_SOURCE_DIR}/include)
include_sub_directories_recursively(${CMAKE_SOURCE_DIR}/secboot/include/)

# 添加芯片特定配置
include(${CMAKE_SOURCE_DIR}/arch/arm/${CONFIG_CHIP_NAME}/chip-source.cmake)

# 添加编译目录
add_subdirectory(${CMAKE_SOURCE_DIR}/arch)
add_subdirectory(${CMAKE_SOURCE_DIR}/cmd)
add_subdirectory(${CMAKE_SOURCE_DIR}/drivers)
if(CONFIG_BOOT_UNSECBOOT MATCHES "y")
    add_definitions(-DUBOOT_UNSECBOOT)
else()
message(STATUS "enable secure boot feature")
add_subdirectory(${CMAKE_SOURCE_DIR}/secboot)
endif()
add_subdirectory(${CMAKE_SOURCE_DIR}/tools)

if(EXISTS ${CMAKE_SOURCE_DIR}/src_hisi_dft)
    add_subdirectory(${CMAKE_SOURCE_DIR}/src_hisi_dft)
endif()

# 查找全部.o文件并进行拷贝
add_custom_command(OUTPUT lib_board_common POST_BUILD COMMAND sh ${CMAKE_SOURCE_DIR}/cmake/env/hi_uboot_copy.sh)
add_custom_target(lib_src_cpoy DEPENDS lib_board_common)

# 将全部.o文件链接成.a文件
add_custom_target(lib_src_hisi COMMAND ${CMAKE_AR} cr lib_src_hisi.a ${CMAKE_SOURCE_DIR}/build/*.o)

else()
# ================================ NEW CLI ======================================= #

set(CUSTOM_PROJECT_TARGET src_hisi_lib)
set(UBOOT_DEFINITIONS_INTERFACE ${CONFIG_CHIP_NAME}_uboot_definitions)
# OPENSRC-uboot BINARY dir
string(REPLACE "${ROOT_DIR}" "${CMAKE_BINARY_DIR}" CONFIG_UBOOT_BINARY_DIR "${CONFIG_UBOOT_DIR}")

enable_language(ASM)
# DEFINITIONS
add_library(${UBOOT_DEFINITIONS_INTERFACE} INTERFACE)
include(${CMAKE_CURRENT_SOURCE_DIR}/arch/${CONFIG_UBOOT_ARCH_TYPE}/${CONFIG_CHIP_NAME}/chip-source.cmake)
target_compile_definitions(${UBOOT_DEFINITIONS_INTERFACE} INTERFACE
    $<$<BOOL:${CONFIG_UBOOT_GET_RSTINFO}>:CONFIG_UBOOT_DRIVERS_GETRSTINFO>
    $<$<BOOL:${CONFIG_DDR_EXPORT_DEFINITIONS}>:${CONFIG_DDR_EXPORT_DEFINITIONS}>
    $<$<STREQUAL:${CONFIG_IP_VERSION_SEC},spacc>:CONFIG_SPACC_ENABLE>
    $<$<BOOL:${CONFIG_UBOOT_IRQ}>:CONFIG_UBOOT_DRIVERS_IRQ>
	$<$<STREQUAL:${CONFIG_CHIP_VERSION},fpga>:HI_CHIP_VERSION_FPGA>
)

# LGCC
if(EXISTS ${CMAKE_TARGET_LIB_DIR})
    find_library(LIBGCC NAMES gcc PATHS ${CMAKE_TARGET_LIB_DIR}
        NO_DEFAULT_PATH REQUIRED
    )
endif()

add_library(${CUSTOM_PROJECT_TARGET} STATIC "")
target_link_libraries(${CUSTOM_PROJECT_TARGET} PRIVATE
    ${LIBGCC} uboot_public_flags ${UBOOT_DEFINITIONS_INTERFACE}
)

# ======== qishan spacile config ===================== #
add_definitions(-DCMAKE_BOARD_RES_FILE="${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/include/hi_board_res_cfg.h")
include_directories(${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/include)
# ==================================================== #

include_directories(
    ${PROJECT_BINARY_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/arch/${CONFIG_UBOOT_ARCH_TYPE}/${CONFIG_CHIP_NAME}
    ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/arch/arm/include
    ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/include
    ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/include/asm-generic
    ${CONFIG_BASIC_DIR}/include
    ${CONFIG_BASIC_DIR}/u-boot
    ${CMAKE_CURRENT_BINARY_DIR}/include
)

# 不建议使用该函数， 对于后解压的目录会出现问题
include_sub_directories_recursively(${CMAKE_CURRENT_SOURCE_DIR}/include)
include_sub_directories_recursively(${CMAKE_CURRENT_SOURCE_DIR}/secboot/include)

# 传入uboot中的头文件搜索路径，用于链接静态库 后续建议使用interface代替======================= #
set(HI_SRC_INCLUDE
    -I${CONFIG_UBOOT_DRV_DIR}/uboot/include
    -I${CONFIG_BASIC_DIR}/include
    -I${CONFIG_BASIC_DIR}/u-boot
)
string(REPLACE ";" " " HI_SRC_INCLUDE "${HI_SRC_INCLUDE}")
# ================================================================== #

if (CONFIG_BOOT_VER_TYPE MATCHES debug OR CONFIG_BOOT_VER_TYPE MATCHES turbo)
    message(STATUS "use debug ${CONFIG_FILE}")
    set(PROCESS_GENERATE_CONFIG
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/configs/${CONFIG_FILE}
        ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/configs/${CONFIG_FILE}
    )
else()
    message(STATUS "add release_defconfig")
    set(PROCESS_GENERATE_CONFIG
        COMMAND ${CMAKE_COMMAND} -E rm -rf
            ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/configs/${CONFIG_FILE}
        COMMAND cat ${CMAKE_CURRENT_SOURCE_DIR}/configs/${CONFIG_FILE}
            ${CMAKE_CURRENT_SOURCE_DIR}/configs/release_defconfig >
            ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/configs/${CONFIG_FILE}
    )
endif()
# 生成uboot配置文件 <config.h>
add_custom_target(prebuild_uboot_config
    DEPENDS
        prebuild_uboot
        prebuild_${CONFIG_TOOLCHAIN_NAME}
    ${PROCESS_GENERATE_CONFIG}
    COMMAND $(MAKE) ${CONFIG_FILE}
        HI_SRC_INCLUDE=${HI_SRC_INCLUDE}
    COMMAND $(MAKE) prepare
        CONFIG_UBOOT_PROJECT_DIR=${PROJECT_BINARY_DIR}
        CROSS_COMPILE=${CONFIG_CROSS_COMPILE}
        HI_SRC_INCLUDE=${HI_SRC_INCLUDE}
    COMMENT "config ${CMAKE_CURRENT_SOURCE_DIR}/configs/${CONFIG_FILE}"
    WORKING_DIRECTORY ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
)
add_dependencies(prebuild_all prebuild_uboot_config)

if(CONFIG_BOOT_UNSECBOOT)
    add_definitions(-DUBOOT_UNSECBOOT)
else()
    message(STATUS "enable secure boot feature")
    add_subdirectory(secboot)
endif()

add_subdirectory(arch)
add_subdirectory(cmd)
add_subdirectory(drivers)
add_subdirectory(tools)

# 安装静态库文件到原框架位置
add_custom_command(TARGET ${CUSTOM_PROJECT_TARGET}
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${CUSTOM_PROJECT_TARGET}>
        ${CONFIG_UBOOT_BINARY_DIR}/src_hisi/build/lib_src_hisi.a
    COMMENT "install ${CONFIG_UBOOT_BINARY_DIR}/src_hisi/build/lib_src_hisi.a"
)

add_custom_target(build_uboot
    DEPENDS ${CUSTOM_PROJECT_TARGET}
        $<$<BOOL:${CONFIG_UBOOT_MBEDTLS}>:build_mbedtls>
        build_dts
    COMMAND $(MAKE) -C
        ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
        CROSS_COMPILE=${CONFIG_CROSS_COMPILE}
        HI_SRC_INCLUDE=${HI_SRC_INCLUDE}
        CONFIG_UBOOT_DRV_DIR=${CONFIG_UBOOT_DRV_DIR}
        CONFIG_UBOOT_PROJECT_DIR=${PROJECT_BINARY_DIR}
        ARCH=${CONFIG_UBOOT_ARCH_TYPE}
    COMMAND bash ${CONFIG_SHELL_DIR}/gen_patch.sh ${CONFIG_UBOOT_DIR} ${CONFIG_UBOOT_BINARY_DIR} u-boot-${CONFIG_OPENSRC_VERSION_UBOOT} "copy"
)

if(CONFIG_UBOOT_ENVTOOLS)
    add_custom_command(TARGET build_uboot
        COMMAND $(MAKE) envtools
            CROSS_COMPILE=${CONFIG_CROSS_COMPILE}
            HI_SRC_INCLUDE=${HI_SRC_INCLUDE}
            CONFIG_UBOOT_DRV_DIR=${CONFIG_UBOOT_DRV_DIR}
            ARCH=${CONFIG_UBOOT_ARCH_TYPE}
        COMMENT "make uboot envtools"
        WORKING_DIRECTORY ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
    )
    add_custom_command(TARGET build_uboot
        COMMAND ${CMAKE_COMMAND} -E copy
            tools/env/fw_printenv
            ${CONIFG_INSTALL_ROOTFS_BIN_DIR}/fw_printenv
        COMMAND ${CMAKE_COMMAND} -E copy
            tools/env/fw_printenv
            ${CONIFG_INSTALL_TMPFS_DIR}/bin/fw_printenv
        COMMAND ${CMAKE_COMMAND} -E copy
            tools/env/fw_env.config.${CONFIG_CHIP_NAME}
            ${CONIFG_INSTALL_ROOTFS_DIR}/etc/fw_env.config
        COMMAND ${CMAKE_COMMAND} -E copy
            tools/env/fw_env.config.${CONFIG_CHIP_NAME}
            ${CONIFG_INSTALL_TMPFS_DIR}/etc/fw_env.config
        COMMENT "install uboot envtools"
        WORKING_DIRECTORY ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
    )
endif()

# uboot源码编译出来的原始镜像
add_custom_command(TARGET build_uboot
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/u-boot.bin
        ${CONIFG_INSTALL_IMAGE_DIR}/u-boot.bin
    COMMENT "install ${CONIFG_INSTALL_IMAGE_DIR}/u-boot.bin"
)
# uboot源码编译出来的原始镜像+dtb
add_custom_command(TARGET build_uboot
    COMMAND ${CMAKE_COMMAND} -E cat
        ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}/u-boot.bin
        ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb >
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_uboot_origin.bin
)
# uboot源码编译出来的原始镜像+dtb,适应打包脚本
add_custom_command(TARGET build_uboot
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_uboot_origin.bin
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_uboot.bin
    COMMENT "install ${CONIFG_INSTALL_IMAGE_DIR}/hi_uboot.bin"
)

add_custom_target(clean_src_hisi_lib
    COMMAND find ./ -name *.o | xargs -I {} ${CMAKE_COMMAND} -E rm {}
    COMMENT "clean ${CMAKE_CURRENT_BINARY_DIR}/*.o"
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_target(clean_uboot
    DEPENDS clean_src_hisi_lib
    COMMAND $(MAKE) clean
    COMMENT "clean uboot"
    WORKING_DIRECTORY ${CONFIG_UBOOT_BINARY_DIR}/u-boot-${CONFIG_OPENSRC_VERSION_UBOOT}
)
add_dependencies(build_all build_uboot)
add_dependencies(clean_all clean_uboot)
endif()
