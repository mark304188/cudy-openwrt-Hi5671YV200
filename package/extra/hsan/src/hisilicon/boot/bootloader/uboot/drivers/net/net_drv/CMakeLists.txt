
set(INIT_SRC hi_net_drv.c)

add_library(board_drv_net_net_drv OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_net_drv PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_net_drv.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()