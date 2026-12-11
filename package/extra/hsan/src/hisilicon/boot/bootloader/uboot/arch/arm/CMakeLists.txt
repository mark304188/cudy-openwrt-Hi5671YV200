if(CONFIG_UBOOT_GET_RSTINFO)
add_definitions(-DCONFIG_UBOOT_DRIVERS_GETRSTINFO)
endif()

add_subdirectory(${CONFIG_CHIP_NAME})
configure_file(${CONFIG_CHIP_NAME}/${CONFIG_CHIP_NAME}.h.in 
    ${PROJECT_BINARY_DIR}/${CONFIG_CHIP_NAME}.h @ONLY)
add_subdirectory(common)
