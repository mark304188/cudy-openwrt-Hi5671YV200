set(INIT_SRC hi_dma.c)

add_library(board_drv_common OBJECT ${INIT_SRC})
target_compile_options(board_drv_common PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_dma.c
	hi_l2cache.c
	hi_common.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()
