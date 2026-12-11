# # REQURIE ==================================================== #
set(WHOLE_TAGET_NAME linux_basic) # project build target name
set(BUILD_MODULES_LIST Linux_basic_target_List.txt)
# # REQURIE ================================================END= #

set(LIST_MOD_PUBLIC_DEF
    CONFIG_HI_MODULE
)

include(${CONFIG_CMAKE_DIR}/linux_mod_complie_cfg/sdk_public_cfg.cmake)
