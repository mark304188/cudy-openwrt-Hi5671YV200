set(INIT_SRC hi_gic_v2.c)

add_library(board_drv_irq OBJECT ${INIT_SRC})
target_compile_options(board_drv_irq PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_gic_v2.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()