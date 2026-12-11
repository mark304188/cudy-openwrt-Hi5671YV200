set(INIT_SRC hi_cmd_bootfip.c hi_cmd_flash.c hi_cmd_spi_nor.c hi_load_fip.c hi_fdt_overlay.c)

if(CONFIG_BOOT_UNSECBOOT)
add_definitions(-DUBOOT_UNSECBOOT)
endif()

add_library(board_cmd OBJECT ${INIT_SRC})
target_compile_options(board_cmd PRIVATE ${CLIB})

if(NEW_CIE_CLI)
	set(LIST_SOURCES
		hi_cmd_bootfip.c
		hi_load_fip.c
		hi_fdt_overlay.c
		$<$<BOOL:${CONFIG_UBOOT_LEDPWM}>:${CMAKE_CURRENT_SOURCE_DIR}/hi_cmd_ledpwm.c>
		$<$<BOOL:${CONFIG_UBOOT_DDR_TRAINING}>:${CMAKE_CURRENT_SOURCE_DIR}/hi_cmd_ddr_training.c>
	)
	if(CONFIG_BOOT_VER_TYPE MATCHES "debug" OR CONFIG_BOOT_VER_TYPE MATCHES "turbo")
		list(APPEND LIST_SOURCES hi_cmd_flash.c hi_cmd_spi_nor.c)
	endif()

	target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
		${LIST_SOURCES}
	)
endif()
