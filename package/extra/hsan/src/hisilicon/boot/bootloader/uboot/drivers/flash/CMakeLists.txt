add_subdirectory(common)
add_subdirectory(nand)
add_subdirectory(nor)
add_subdirectory(mmc)

if(SOLUTION_UBOOT_FLASH_WP OR CONFIG_UBOOT_DFT_FLASH_WP)
    add_subdirectory(spi_flash_wp)
endif()