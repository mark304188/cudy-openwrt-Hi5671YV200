set(LIST_CLIENT_TARGET
    hi_kcfe_pub.ko
    hi_kcfe_lrn.ko
    hi_kcfe_mc_list.ko
    hi_kmsgcenter.ko
    hi_kpon_core.ko
    hi_kpie.ko
    build_micro
)

if(CONFIG_OPENSRC_OPENWRT STREQUAL ON)
set(LIST_CLIENT_SHARED
    hi_h248cbb.so
    hi_h248stack.so
    hi_dyingmsg.so
    hi_owal_ssf.so
    hi_uci.so
    hi_util.so
    hi_embase.so
    hi_em_openwrt_adpt.so
    hi_emcss.so
)
else()
set(LIST_CLIENT_SHARED
    hi_dyingmsg.so
    hi_h248cbb.so
    hi_h248stack.so
    hi_ioreactor.so
    hi_ipc_cmd.so
    hi_ipc.so
    hi_notifier.so
    hi_sdp.so
    hi_timergrp.so
    hi_timer.so
    hi_ucm.so
    hi_util.so
    hi_embase.so
    hi_emcss.so
)
endif()

foreach(S_TARGET ${LIST_CLIENT_TARGET})
    add_custom_target(${S_TARGET})
endforeach()

foreach(S_SHARED ${LIST_CLIENT_SHARED})
    add_library(${S_SHARED} INTERFACE IMPORTED GLOBAL)
    target_link_libraries(${S_SHARED} INTERFACE
        ${CONIFG_INSTALL_ROOTFS_SO_DIR}/lib${S_SHARED}
    )
endforeach()

add_custom_target(prebuild_turnkey_pack
    DEPENDS $<TARGET_NAME_IF_EXISTS:prebuild_rootfs>
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/symvers ${CONFIG_BUILD_DIR}/symvers
    COMMENT "install ${CONFIG_BUILD_DIR}/symvers [turnkey]"
)
add_custom_command(TARGET prebuild_turnkey_pack
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/output/${CONFIG_IDENTITY}
        ${CONFIG_INSTALL_DIR}
    COMMENT "install ${CONFIG_INSTALL_DIR} [turnkey]"
)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/tmp/${CONFIG_IDENTITY})
    add_custom_command(TARGET prebuild_turnkey_pack
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/tmp/${CONFIG_IDENTITY}
            ${CONFIG_BUILD_DIR}
        COMMENT "configure ${CONFIG_BUILD_DIR} [turnkey]"
    )
endif()

set(TURNKEY_PACK_INSTALL_DIR
    hi5622v100/ hi5620v100/ tiangong1/ tiangong2/
)

execute_process(
    COMMAND ls -F ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/
    COMMAND grep ".*/$"
    OUTPUT_VARIABLE LSDIR
)
string(REPLACE "\n" ";" LSDIR ${LSDIR})
foreach(src ${TURNKEY_PACK_INSTALL_DIR})
    if(src IN_LIST LSDIR AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/rootfs)
        add_custom_command(TARGET prebuild_turnkey_pack
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/rootfs
                ${CONFIG_INSTALL_DIR}/rootfs
            COMMENT "install ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/rootfs"
        )
    endif()
    if(src IN_LIST LSDIR AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/overlay)
        add_custom_command(TARGET prebuild_turnkey_pack
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/overlay
                ${CONFIG_INSTALL_DIR}/overlay
            COMMENT "install ${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_IDENTITY}/${src}/overlay"
        )
    endif()
endforeach()

add_dependencies(prebuild_all prebuild_turnkey_pack)
