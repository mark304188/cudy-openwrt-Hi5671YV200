set(INIT_SRC hi_nand_drv.c hi_nand.c hi_spi_nand_drv.c)

add_library(board_drv_flash_nand OBJECT ${INIT_SRC})
target_compile_options(board_drv_flash_nand PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_nand_drv.c
	hi_nand.c
	hi_spi_nand_drv.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()