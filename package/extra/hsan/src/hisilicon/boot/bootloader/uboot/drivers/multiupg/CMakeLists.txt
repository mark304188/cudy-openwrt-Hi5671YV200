include_directories(${CMAKE_SOURCE_DIR}/arch/arm/${CPU_INSX}/lowlevel_init)
include_directories(${CMAKE_SOURCE_DIR}/include)
set(INIT_SRC hi_multi_upg.c)

add_library(board_drv_multi_upg OBJECT ${INIT_SRC})
target_compile_options(board_drv_multi_upg PRIVATE ${CLIB})

if(NEW_CIE_CLI)
set(LIST_SOURCES
	hi_multi_upg.c
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
	${LIST_SOURCES}
)
endif()