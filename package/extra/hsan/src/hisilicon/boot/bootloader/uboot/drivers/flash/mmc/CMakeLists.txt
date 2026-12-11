set(INIT_SRC hi_mmc_partition.c)

add_library(board_drv_mmc_partition OBJECT ${INIT_SRC})
target_compile_options(board_drv_mmc_partition PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_mmc_partition.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()