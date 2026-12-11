set(INIT_SRC hi_crg.c)

add_library(board_drv_crg OBJECT ${INIT_SRC})
target_compile_options(board_drv_crg PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_crg.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()