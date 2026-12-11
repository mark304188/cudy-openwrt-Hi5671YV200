
set(INIT_SRC hi_mii_misc.c)

add_library(board_drv_net_mii_misc OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_mii_misc PRIVATE ${CLIB})

if(NEW_CIE_CLI)
if(CONFIG_UBOOT_NET_SUPPORT_EXTETH)
set(LIST_SOURCES
	hi_mii_misc.c
)
endif()

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()
