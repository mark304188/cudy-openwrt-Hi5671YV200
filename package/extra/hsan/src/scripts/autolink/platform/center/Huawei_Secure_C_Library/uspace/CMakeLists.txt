# If you want to modify this file
# Please edit @THIS_FILE@

include(${CONFIG_CMAKE_DIR}/toolchains/${CONFIG_TOOLCHAIN_LINUX_APP}.cmake)

set(USERAPP_NAME securec)
set(USERAPP_TARGET_TYPE so)

get_target_property(SOURCE_FILES _a_securec INTERFACE_SOURCES)
get_target_property(U_SOURCE_FILES _u_securec INTERFACE_SOURCES)
set(USERAPP_PRIVATE_SRC
    ${SOURCE_FILES}
    ${U_SOURCE_FILES}
)

set(USERAPP_PRIVATE_LIB
    _a_securec
)

set(USERAPP_CUSTOM_INSTALL_DIR ${CONIFG_INSTALL_ROOTFS_DIR}/lib)
build_app_feature()

set(USERAPP_TARGET_TYPE a)
set(USERAPP_CUSTOM_INSTALL_DIR ${CMAKE_CURRENT_BINARY_DIR})
if(CONFIG_LINUX_APP_SECURE_C_STATIC)
    build_app_feature()
endif()
