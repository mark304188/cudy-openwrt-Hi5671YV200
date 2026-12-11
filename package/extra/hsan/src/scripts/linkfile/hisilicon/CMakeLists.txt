cmake_minimum_required(VERSION 3.13)

project(HISILICON)

if(CONFIG_COMPONENT_ATF STREQUAL ON)
    add_subdirectory(atf)
endif()

if(CONFIG_COMPONENT_PUBLIC STREQUAL ON)
    add_subdirectory(public)
endif()

if(CONFIG_COMPONENT_LINUX STREQUAL ON)
    add_subdirectory(linux)
endif()

if(CONFIG_LINUX_DRV_BASIC STREQUAL ON)
    add_subdirectory(basic)
endif()

if(CONFIG_COMPONENT_MICRO STREQUAL ON)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/micro)
        add_subdirectory(micro)
    endif()
endif()

if(CONFIG_COMPONENT_TEE STREQUAL ON)
    add_subdirectory(teeos)
endif()

add_subdirectory(boot)

if(CONFIG_COMPONENT_PLC STREQUAL ON)
    add_subdirectory(plc)
endif()

if(CONFIG_COMPONENT_LITEOS STREQUAL ON)
    add_subdirectory(liteos)
endif()

if(CONFIG_COMPONENT_RAW STREQUAL ON)
    add_subdirectory(raw)
endif()

