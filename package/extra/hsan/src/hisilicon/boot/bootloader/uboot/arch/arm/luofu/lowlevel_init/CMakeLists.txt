if(NOT NEW_CIE_CLI)
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
set(INIT_ASM lowlevel_init.S)
enable_language(ASM)

add_library(board_start_ddr_init OBJECT ${INIT_ASM})
target_compile_options(board_start_ddr_init PRIVATE ${ASMLIB})

else()

set(LIST_SOURCES lowlevel_init.S)
target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
    ${LIST_SOURCES}
)

endif()
