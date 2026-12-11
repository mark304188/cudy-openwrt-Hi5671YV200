cmake_minimum_required(VERSION 3.13)
project(BOOTLOADER)

set(NEW_CIE_CLI True)

if(CONFIG_COMPONENT_DDR_TRAINING STREQUAL ON)
    add_subdirectory(ddr-training)
endif()

if(CONFIG_COMPONENT_HIBOOT STREQUAL ON)
    add_subdirectory(hi-boot)
endif()

if(CONFIG_COMPONENT_ESBC STREQUAL ON)
    add_subdirectory(hi-esbc)
endif()

if(CONFIG_COMPONENT_UBOOT STREQUAL ON)
    add_subdirectory(uboot)
endif()

if(CONFIG_COMPONENT_MINI_ESBC STREQUAL ON)
    add_subdirectory(hi-mini-esbc)
endif()

if(CONFIG_COMPONENT_LINX STREQUAL ON)
    add_subdirectory(linx-boot)
endif()

if(CONFIG_COMPONENT_MINI_BOOT STREQUAL ON)
    add_subdirectory(hi-mini-boot)
endif()
