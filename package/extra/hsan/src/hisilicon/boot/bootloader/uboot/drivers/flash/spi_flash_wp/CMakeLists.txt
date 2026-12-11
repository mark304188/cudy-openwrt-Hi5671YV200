include_directories(${CMAKE_CURRENT_SOURCE_DIR}/include)
set(INIT_SRC hi_spi_flash_protect.c)

add_library(board_drv_spi_flash_wp OBJECT ${INIT_SRC})
target_compile_options(board_drv_spi_flash_wp PRIVATE ${CLIB})


if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_spi_flash_protect.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()