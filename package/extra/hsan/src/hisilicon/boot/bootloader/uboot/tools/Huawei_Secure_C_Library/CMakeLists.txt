if(NOT NEW_CIE_CLI)
include_directories(${CMAKE_SOURCE_DIR}/tools/Huawei_Secure_C_Library)
set(INIT_SRC memcpy_s.c memmove_s.c memset_s.c securecutil.c strcat_s.c strcpy_s.c strncpy_s.c sprintf_s.c vsprintf_s.c snprintf_s.c vsnprintf_s.c secureprintoutput_a.c)

add_definitions(-DSECUREC_IN_KERNEL=0 -DSECUREC_EXPORT_KERNEL_SYMBOL=0 -DSECUREC_ENABLE_WCHAR_FUNC=0
    -DSECUREC_ENABLE_SCANF_FILE=0 -DSECUREC_HAVE_WCTOMB=0 -DSECUREC_HAVE_WCHART=0
    -DSECUREC_ENABLE_SPRINTF_FLOAT=0)

add_library(board_tools_secure OBJECT ${INIT_SRC})
target_compile_options(board_tools_secure PRIVATE ${CLIB})

else()
set(LIST_SOURCES
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/memmove_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/securecutil.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/memcpy_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/memset_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/strcat_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/strcpy_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/strncpy_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/sprintf_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/vsprintf_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/snprintf_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/vsnprintf_s.c
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/src/secureprintoutput_a.c
)
target_compile_definitions(${CUSTOM_PROJECT_TARGET} PRIVATE
    -DSECUREC_IN_KERNEL=0
    -DSECUREC_EXPORT_KERNEL_SYMBOL=0
    -DSECUREC_ENABLE_WCHAR_FUNC=0
    -DSECUREC_ENABLE_SCANF_FILE=0
    -DSECUREC_HAVE_WCTOMB=0
    -DSECUREC_HAVE_WCHART=0
    -DSECUREC_ENABLE_SPRINTF_FLOAT=0
)

target_include_directories(${CUSTOM_PROJECT_TARGET} PRIVATE
    ${CONFIG_HW_SECUREC_LIBRARY_DIR}/include
)

target_sources(${CUSTOM_PROJECT_TARGET} PRIVATE
    ${LIST_SOURCES}
)
endif()
