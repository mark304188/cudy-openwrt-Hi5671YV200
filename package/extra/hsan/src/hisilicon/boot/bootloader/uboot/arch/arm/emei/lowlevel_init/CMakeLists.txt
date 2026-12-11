if(NOT NEW_CIE_CLI)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
set(INIT_ASM lowlevel_init.S ddr_init.S)
enable_language(ASM)
if(DDR_DEFINETION)
    add_definitions(${DDR_DEFINETION})
endif()
add_library(board_start_ddr_init OBJECT ${INIT_ASM})
target_compile_options(board_start_ddr_init PRIVATE ${ASMLIB})
add_dependencies(${CUSTOM_PROJECT_TARGET} board_start_ddr_init)
else()
# ==================================================================== #

add_library(ddr_init.bin STATIC ddr_init.S)
target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
    lowlevel_init.S
    $<TARGET_OBJECTS:ddr_init.bin>
)

string(TOUPPER ${CONFIG_GLB_VER_TYPE} GLB_VER_TYPE_U)
set(DEFAULT_DDRFREQ ${CONFIG_DEFAULT_DDR_FREQ_${GLB_VER_TYPE_U}})
set(DEFAULT_CPUFREQ ${CONFIG_DEFAULT_CPU_FREQ_${GLB_VER_TYPE_U}})

if(CONFIG_DDR_TYPE MATCHES DDR4)
    set(CONFIG_DDR4 ON)
endif()

if((NOT (CONFIG_BOOT_VER_TYPE MATCHES "release")) AND (CONFIG_DDR_FREQ_DEBUG STREQUAL ON))
    set(CONFIG_DDR_DEBUG ON)
endif()

if((NOT (CONFIG_BOOT_VER_TYPE MATCHES "release")) AND (CONFIG_CPU_FREQ_DEBUG STREQUAL ON))
    set(CONFIG_CPU_DEBUG ON)
endif()

configure_file(hi_ddr_config.h.in hi_ddr_config.h)

target_link_libraries(ddr_init.bin PRIVATE
    uboot_public_flags
    ${UBOOT_DEFINITIONS_INTERFACE}
)

target_include_directories(ddr_init.bin PRIVATE
	${CMAKE_CURRENT_BINARY_DIR}
)

target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE
	${CMAKE_CURRENT_BINARY_DIR}
)

add_custom_command(TARGET ddr_init.bin
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} --gap-fill=0xff -O binary
        $<TARGET_OBJECTS:ddr_init.bin>
        hi_ddr_init.bin
    COMMENT "genarate hi_ddr_init.bin"
)
add_custom_command(TARGET ddr_init.bin
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy hi_ddr_init.bin
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_ddr_init.bin
    COMMAND ${CMAKE_COMMAND} -E copy hi_ddr_init.bin
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_ddr_init_origin.bin
    COMMENT "install ${CONIFG_INSTALL_IMAGE_DIR}/hi_ddr_init.bin"
)
add_dependencies(${CUSTOM_PROJECT_TARGET} ddr_init.bin)
endif()
