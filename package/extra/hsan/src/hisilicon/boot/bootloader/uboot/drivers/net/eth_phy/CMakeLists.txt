
set(INIT_SRC hi_genius_phy.c)

if(UBOOT_VER_TYPE MATCHES "debug")
    set(INIT_SRC ${INIT_SRC} hi_broadcom_phy.c)
endif()
if(CONFIG_UBOOT_NET_REALTEK_PHY)
    set(INIT_SRC ${INIT_SRC} hi_realtek_phy.c)
endif()
if(CONFIG_UBOOT_NET_FHL_PHY)
    set(INIT_SRC ${INIT_SRC} hi_fhl_phy.c)
endif()

add_library(board_drv_net_eth_phy OBJECT ${INIT_SRC})
target_compile_options(board_drv_net_eth_phy PRIVATE ${CLIB})

if(NEW_CIE_CLI)
    set(LIST_SOURCES
        hi_genius_phy.c
    )
    if(CONFIG_BOOT_VER_TYPE MATCHES "debug")
        list(APPEND LIST_SOURCES hi_broadcom_phy.c)
    endif()
    if(CONFIG_UBOOT_NET_REALTEK_PHY)
        list(APPEND LIST_SOURCES hi_realtek_phy.c)
    endif()
    if(CONFIG_UBOOT_NET_FHL_PHY)
        list(APPEND LIST_SOURCES hi_fhl_phy.c)
    endif()

    target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
        ${LIST_SOURCES}
    )
endif()
