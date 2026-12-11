
set(INIT_SRC hi_eth_mac.c)

add_library(board_drv_net_eth_mac OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_eth_mac PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_eth_mac.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()
