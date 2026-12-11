# # REQURIE ==================================================== #
set(WHOLE_TAGET_NAME linux_drv) # project build target name
set(BUILD_MODULES_LIST Linux_drv_target_List.txt)
# # REQURIE ================================================END= #

set(LIST_MOD_PUBLIC_DEF
    ${CONFIG_PUBLIC_LINUX_DRV_CHIP_DEF}
)

set(LIST_MOD_PUBLIC_OPTIONS
    -Wall -Werror -Wno-date-time
)

include(${CONFIG_CMAKE_DIR}/linux_mod_complie_cfg/sdk_public_cfg.cmake)

add_dependencies(build_hisilicon_linux ${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX})

# No client
# add_dependencies(client_build_solution ${CLIENT_PREFIX}${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX})

# No clean
# add_dependencies(clean_solution ${TARGET_CLEAN_PREFIX}${WHOLE_TAGET_NAME}${TARGET_CLEAN_POSTFIX})
