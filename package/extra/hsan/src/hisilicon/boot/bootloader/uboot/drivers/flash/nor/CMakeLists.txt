include_directories(${CMAKE_CURRENT_SOURCE_DIR})
set(INIT_SRC hi_spi_nor_drv.c hi_spi_nor_mtd.c hi_spi_nor.c hi_spi_nor_tbl.c)

add_library(board_drv_flash_nor OBJECT ${INIT_SRC})
target_compile_options(board_drv_flash_nor PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_spi_nor_drv.c
	hi_spi_nor_mtd.c
	hi_spi_nor.c
	hi_spi_nor_tbl.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()