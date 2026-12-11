cmake_minimum_required(VERSION 3.13)

project(DTS)

if(NOT CONFIG_LINUX_KERNEL_DIR)
    message(FATAL_ERROR "GPIO: Kernel path required for compiling dts!")
endif()

set(DTC_FLAGS -a 4 -O dtb -I dts -p 1024 -i. -i${CONFIG_LINUX_KERNEL_DIR}/include/)
if(CONFIG_OVERLAY_BOARD_TYPE)
    list(APPEND DTC_FLAGS -@)
endif()

set(CPP_FLAGS -DCONFIG_FLASH_TYPE=${CONFIG_FLASH_TYPE} -I. -I${CONFIG_LINUX_KERNEL_DIR}/include/
    -I${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/include/
)

if(CONFIG_COMPONENT_TEE STREQUAL ON)
    set(TEE_DEFINE -DCONFIG_COMPONENT_TEE)
endif()

if(CONFIG_OVERLAY_BOARD_TYPE)
    set(OVERLAY_COMMAND1)
    set(OVERLAY_COMMAND2)
    foreach(item ${CONFIG_OVERLAY_BOARD_TYPE})
    list(APPEND OVERLAY_COMMAND1
        COMMAND cpp -Wp,-MD,${CMAKE_CURRENT_BINARY_DIR}/${item}.pre.tmp -nostdinc
            -I${CMAKE_CURRENT_SOURCE_DIR} -I${CONFIG_LINUX_KERNEL_DIR}/include/
            -undef -D__DTS__ ${LIST_PRIVATE_DTS_DEFINEZTIONS} ${TEE_DEFINE} -x
            assembler-with-cpp -o ${CMAKE_CURRENT_BINARY_DIR}/${item}.dts.tmp
            ${CMAKE_CURRENT_SOURCE_DIR}/${item}_overlay.dts
    )
    list(APPEND OVERLAY_COMMAND2
        COMMAND dtc ${DTC_FLAGS} -o
            ${CMAKE_CURRENT_BINARY_DIR}/${item}.dtbo ${CMAKE_CURRENT_BINARY_DIR}/${item}.dts.tmp
    )
    endforeach()

    add_custom_target(build_dts_overlay
        COMMAND echo "---------------build dts_overlay---------------step1--"
        ${OVERLAY_COMMAND1}
        COMMAND echo "---------------build dts_overlay---------------step2--"
        ${OVERLAY_COMMAND2}
        COMMAND python3 -B ${CONFIG_TOOLS_DIR}/dtbotool.py
            ${CMAKE_CURRENT_BINARY_DIR} ${CONFIG_OVERLAY_BOARD_TYPE}
        COMMAND ${CMAKE_COMMAND} -E copy dtbo.img
            ${CONIFG_INSTALL_IMAGE_DIR}/dtbo.img
        COMMENT "install ${CONIFG_INSTALL_IMAGE_DIR}/dtbo.img"
        COMMAND_EXPAND_LISTS
        VERBATIM
    )
    add_dependencies(build_all build_dts_overlay)
endif()


add_custom_target(build_dts
    DEPENDS $<TARGET_NAME_IF_EXISTS:build_dts_overlay>
    COMMAND echo "---------------build dts----------------------"
    COMMAND cpp -Wp,-MD,${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.pre.tmp -nostdinc ${CPP_FLAGS} -undef -D__DTS__
        -DCONFIG_FLASH_TYPE=${CONFIG_FLASH_TYPE} ${TEE_DEFINE}
        ${LIST_PRIVATE_DTS_DEFINEZTIONS}
        -x assembler-with-cpp -o ${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.dts.tmp
        ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_CHIP_NAME}.dts
    COMMAND dtc ${DTC_FLAGS} -o ${CONFIG_CHIP_NAME}.dtb
        ${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.dts.tmp --quiet
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.dtb
        ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb
    COMMENT "install ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb"
)

if (NOT CONFIG_CHIP_NAME MATCHES "qishan|baiyun")
    add_custom_command(TARGET build_dts
        COMMAND python3 -B ${CONFIG_PYTHON_DIR}/check_dts.py
            ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb
        COMMENT "check ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb"
    )
endif()

add_dependencies(build_all build_dts)

add_custom_target(clean_dts
    COMMAND echo "---------------clean dts------------------------"
    COMMAND rm -rf ${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.dtb
    COMMAND rm -rf ${CMAKE_CURRENT_BINARY_DIR}/${CONFIG_CHIP_NAME}.*.tmp
)

add_custom_target(delete_dts
    COMMAND echo "---------------delete dts------------------------"
    COMMAND rm -f ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb
)
