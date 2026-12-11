set(INIT_SRC hi_wdt.c)

add_library(board_drv_wdt OBJECT ${INIT_SRC})
target_compile_options(board_drv_wdt PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_wdt.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()