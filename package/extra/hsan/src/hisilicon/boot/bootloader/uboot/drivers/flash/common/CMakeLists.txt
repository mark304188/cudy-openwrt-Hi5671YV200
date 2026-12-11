set(INIT_SRC hi_flash_util.c hi_flash.c hi_fmc.c)

add_library(board_drv_flash_common OBJECT ${INIT_SRC})
target_compile_options(board_drv_flash_common PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_flash_util.c
	hi_flash.c
	hi_fmc.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()