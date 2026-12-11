# If you want to modify this file
# Please edit @THIS_FILE@

include(${CONFIG_CMAKE_DIR}/linux_mod_complie_cfg/sdk_secure_cfg.cmake)
set(MODULE_NAME ksecurec)

get_target_property(LIST_MOD_PRIVATE_INC _a_securec INTERFACE_INCLUDE_DIRECTORIES)
get_target_property(LIST_MOD_SOURCES _a_securec INTERFACE_SOURCES)

list(APPEND LIST_MOD_SOURCES securec.c)

build_kernel_module()
