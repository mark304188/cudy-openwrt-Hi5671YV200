set(INIT_SRC hi_pie.c hi_pie_hw_v100.c hi_pie_hw_v200.c)

add_library(board_drv_net_pie OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_pie PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_pie.c
	hi_pie_hw_v100.c
	hi_pie_hw_v200.c
)
target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()