cmake_minimum_required(VERSION 3.13)

set(HI_PRODUCT_CHIP_NAME ${CONFIG_CHIP_NAME})
set(HI_CURRENT_DIR ${CONFIG_CHIP_NAME})

add_custom_target(prebuild_boot
    COMMAND make pkg_prebuild -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}/bootloader
    COMMAND make pkg_config -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}/bootloader;
)

add_custom_target(build_boot
    COMMAND make pkg_build -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}bootloader;
    COMMAND make pkg_install -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}/bootloader;
)

add_custom_target(clean_boot
    COMMAND make pkg_clean -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}/bootloader;
)

add_custom_target(delete_boot
    COMMAND make pkg_delete -f Makefile.hsan.${HI_PRODUCT_CHIP_NAME} -C ${HI_CURRENT_DIR}/bootloader;
)

add_subdirectory(bootloader)