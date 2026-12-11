if(CONFIG_UBOOT_BOOT_TAGS)
    add_subdirectory(boot)
endif()

if(CONFIG_UBOOT_CLK)
    add_subdirectory(clk)
endif()

if(CONFIG_UBOOT_USB)
    add_subdirectory(phy/usb2ctrl_${CONFIG_CHIP_NAME})
endif()

if(CONFIG_UBOOT_CRG)
    add_subdirectory(crg)
endif()

if(CONFIG_UBOOT_FASTBOOT)
    add_subdirectory(fastboot)
endif()

if(CONFIG_UBOOT_FLASH)
    add_subdirectory(flash)
endif()

if(CONFIG_UBOOT_GET_RSTINFO)
    add_subdirectory(get_rstinfo)
endif()

if(CONFIG_UBOOT_IRQ)
    add_subdirectory(irq)
endif()

if(CONFIG_UBOOT_NET)
    add_subdirectory(net)
endif()

if(CONFIG_UBOOT_QSPI)
    add_subdirectory(qspi)
endif()

if(CONFIG_UBOOT_RESET)
    add_subdirectory(reset)
endif()

if(CONFIG_UBOOT_TIMER)
    add_subdirectory(timer)
endif()

if(CONFIG_UBOOT_TRNG)
    add_subdirectory(trng)
endif()

if(CONFIG_UBOOT_WDT)
    add_subdirectory(wdt)
endif()

add_subdirectory(lsw)

if(CONFIG_UBOOT_LSADC)
    add_subdirectory(lsadc)
endif()

if(CONFIG_UBOOT_MULTIUPG)
    add_subdirectory(multiupg)
endif()

if(CONFIG_UBOOT_LEDPWM)
    add_subdirectory(ledpwm)
endif()
