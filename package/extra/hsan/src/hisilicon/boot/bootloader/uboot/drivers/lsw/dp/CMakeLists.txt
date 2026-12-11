include_directories(${CMAKE_CURRENT_SOURCE_DIR}/reg)
set(INIT_SRC hi_dp_init.c hi_dp_drv.c hi_queue.c)

add_library(board_drv_lsw_dp OBJECT ${INIT_SRC})
target_compile_options(board_drv_lsw_dp PRIVATE ${CLIB})

if(NEW_CIE_CLI)
	target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE reg)
	set(LIST_SOURCES
		hi_dp_init.c
		hi_dp_drv.c
		hi_queue.c
	)

	target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
		${LIST_SOURCES}
	)

	if(CONFIG_CHIP_NAME MATCHES "tiangong")
		target_compile_definitions(${CUSTOM_PROJECT_TARGET} PRIVATE
			HI_EQM_TAB_V300
		)
	endif()
endif()