if(NOT NEW_CIE_CLI)
include_directories(${CMAKE_SOURCE_DIR}/${CONFIG_CHIP_NAME})
set(INIT_SRC board.c)

add_library(board_start_common OBJECT ${INIT_SRC})
target_compile_options(board_start_common PRIVATE ${CLIB})
add_dependencies(${CUSTOM_PROJECT_TARGET} board_start_common)

else()

set(LIST_SOURCES
    board.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
    ${LIST_SOURCES}
)
endif()
