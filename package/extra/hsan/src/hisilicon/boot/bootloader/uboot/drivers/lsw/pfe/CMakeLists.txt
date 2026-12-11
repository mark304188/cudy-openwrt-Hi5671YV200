include_directories(reg)
set(INIT_SRC hi_pfe_init.c hi_pfe_drv.c)

add_library(board_drv_lsw_pfe OBJECT ${INIT_SRC})
target_compile_options(board_drv_lsw_pfe PRIVATE ${CLIB})


if(NEW_CIE_CLI)
target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE reg)
set(LIST_SOURCES
	hi_pfe_init.c
	hi_pfe_drv.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()