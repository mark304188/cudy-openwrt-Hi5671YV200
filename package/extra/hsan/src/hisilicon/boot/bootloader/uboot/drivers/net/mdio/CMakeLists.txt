
set(INIT_SRC hi_mdio.c)

add_library(board_drv_net_mdio OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_mdio PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_mdio.c
	hi_mdio_phypatch.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()