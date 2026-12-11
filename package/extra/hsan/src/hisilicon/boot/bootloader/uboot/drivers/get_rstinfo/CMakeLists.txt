set(INIT_SRC hi_get_rstinfo.c)

add_library(board_drv_get_rstinfo OBJECT ${INIT_SRC})
target_compile_options(board_drv_get_rstinfo PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_get_rstinfo.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()