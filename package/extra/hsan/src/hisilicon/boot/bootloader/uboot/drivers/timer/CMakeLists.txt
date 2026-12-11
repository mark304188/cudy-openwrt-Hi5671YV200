set(INIT_SRC hi_timer.c)

add_library(board_drv_timer OBJECT ${INIT_SRC})
target_compile_options(board_drv_timer PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_timer.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()