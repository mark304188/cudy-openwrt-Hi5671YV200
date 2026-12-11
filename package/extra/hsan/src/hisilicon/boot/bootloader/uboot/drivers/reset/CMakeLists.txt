set(INIT_SRC hi_reset_common.c)

add_library(board_drv_reset OBJECT ${INIT_SRC})
target_compile_options(board_drv_reset PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_reset_common.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()