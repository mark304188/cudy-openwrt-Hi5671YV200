set(INIT_SRC hi_boot_tags.c)

add_library(board_drv_boot OBJECT ${INIT_SRC})
target_compile_options(board_drv_boot PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_boot_tags.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()
