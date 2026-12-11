if(UBOOT_VER_TYPE MATCHES "debug")
    add_definitions(-DSUPPORT_BROADCOM_PHY)
endif()
include_directories(include)
add_subdirectory(combophy/v300)
add_subdirectory(net_drv)
add_subdirectory(eth_mac)
add_subdirectory(eth_phy)
add_subdirectory(mdio)
add_subdirectory(mii_misc)
if(CONFIG_UBOOT_NET_PCS)
    add_subdirectory(pcs)
endif()
if(CONFIG_UBOOT_NET_SERDES)
    add_subdirectory(serdes)
endif()

if(CONFIG_UBOOT_NET_PCU)
    add_subdirectory(pcu)
endif()

if(CONFIG_UBOOT_NET_PIE)
    add_subdirectory(pie)
endif()
if(NEW_CIE_CLI)
    target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE include)
    if(CONFIG_BOOT_VER_TYPE MATCHES "debug")
        target_compile_definitions(${CUSTOM_PROJECT_TARGET} PRIVATE
            SUPPORT_BROADCOM_PHY
        )
    endif()
    if(CONFIG_UBOOT_NET_REALTEK_PHY)
        target_compile_definitions(${CUSTOM_PROJECT_TARGET} PRIVATE
            SUPPORT_REALTEK_PHY
        )
    endif()
    if(CONFIG_UBOOT_NET_FHL_PHY)
        target_compile_definitions(${CUSTOM_PROJECT_TARGET} PRIVATE
            SUPPORT_FHL_PHY
        )
    endif()
endif()
