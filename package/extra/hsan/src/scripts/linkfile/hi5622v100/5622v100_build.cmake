
execute_process(
    COMMAND ${CONFIG_PYTHON_DIR}/check_md5.py -w ${ROOT_DIR}
        -f ${CONFIG_INTERNAL_BIN_DIR}/${CONFIG_IDENTITY}/config/wifi_md5sum.json
    OUTPUT_VARIABLE RESULT
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
)

if(RESULT)
    message(FATAL_ERROR ${RESULT})
endif()

set(CONFIG_WIFI_PRODUCT_NAME HSANV3R3C10)
if(CONFIG_CHIP_NAME MATCHES "luofu" AND CONFIG_PRODUCT_NAME MATCHES "lite")
    set(CONFIG_WIFI_PRODUCT_NAME HSANV3R3C10_LITE)
endif()

add_custom_target(ln_soc_host_toolchain
    COMMAND [ -d "${CMAKE_BINARY_DIR}/../tools/cross_toolchain" ] ||
        mkdir -p ${CMAKE_BINARY_DIR}/../tools/cross_toolchain
    COMMAND rm -rf ${CMAKE_BINARY_DIR}/../tools/cross_toolchain/arm-mix510-linux
    COMMAND ${CMAKE_COMMAND} -E create_symlink
        ${CMAKE_BINARY_DIR}/tools/cross_toolchain/arm-mix510-linux/arm-mix510-linux
        ${CMAKE_BINARY_DIR}/../tools/cross_toolchain/arm-mix510-linux
    COMMENT "ln -sf ${CMAKE_BINARY_DIR}/tools/cross_toolchain/arm-mix510-linux/arm-mix510-linux ${CMAKE_BINARY_DIR}/../tools/cross_toolchain/arm-mix510-linux"
)

if(CONFIG_PRODUCT_NAME MATCHES "wrt")
    add_custom_target(ln_soc_host_kernel
        COMMAND [ -d "${CMAKE_BINARY_DIR}/../opensrc/linux" ] ||
            mkdir -p ${CMAKE_BINARY_DIR}/../opensrc/linux
        COMMAND rm -rf ${CMAKE_BINARY_DIR}/../opensrc/linux
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            ${CMAKE_BINARY_DIR}/open_source/local/openwrt/openwrt/build_dir/target-arm-mix510-linux_musl/linux-hisilicon_${CONFIG_CHIP_NAME}
            ${CMAKE_BINARY_DIR}/../opensrc/linux
    )
else()
    add_custom_target(ln_soc_host_kernel
        COMMAND rm -rf ${CMAKE_BINARY_DIR}/../opensrc
        COMMAND ${CMAKE_COMMAND} -E create_symlink ${CMAKE_BINARY_DIR}/open_source/local
            ${CMAKE_BINARY_DIR}/../opensrc
    )
endif()

add_custom_target(build_hi5622v100_modules
    DEPENDS build_linux_module ln_soc_host_kernel ln_soc_host_toolchain
    COMMAND export SOC_PREFIX=${CONFIG_IDENTITY} &&
        export MAKE=$(MAKE) &&
        ./hi5622v100_build_ko.sh
        asic ${CONFIG_WIFI_PRODUCT_NAME} release
    COMMENT "build hi5622v100 modules"
    WORKING_DIRECTORY ${ROOT_DIR}/hi5622v100/scripts/5622v100_host_wifi/
)
add_custom_command(TARGET build_hi5622v100_modules
    COMMAND cp *.ko ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/
    COMMAND cp *.ko ${CONFIG_INTERNAL_BIN_DIR}/${CONFIG_IDENTITY}/hi5622v100/${CONFIG_ROOTFS_KO_DIR}/
    COMMENT "install build_hi5622v100_modules"
    WORKING_DIRECTORY ${ROOT_DIR}/hi5622v100/output/5622v100/host/${CONFIG_WIFI_PRODUCT_NAME}/ko/asic
)

add_custom_target(build_hi5622v100_app_acs
    DEPENDS ln_soc_host_toolchain
    COMMAND ./build_app.sh acs HSANV3R3C10
    COMMENT "build hi5622v100 app_acs"
    WORKING_DIRECTORY ${ROOT_DIR}/hi5622v100/scripts/
)
add_custom_command(TARGET build_hi5622v100_app_acs
    COMMAND cp app_acs ${CONFIG_INSTALL_ROOTFS_BIN_DIR}/
    COMMAND cp app_acs ${CONFIG_INTERNAL_BIN_DIR}/${CONFIG_IDENTITY}/hi5622v100/rootfs/bin/
    COMMENT "install build_hi5622v100 app_acs"
    WORKING_DIRECTORY ${ROOT_DIR}/hi5622v100/output/app/HSANV3R3C10
)

add_dependencies(build_all build_hi5622v100_modules build_hi5622v100_app_acs)
