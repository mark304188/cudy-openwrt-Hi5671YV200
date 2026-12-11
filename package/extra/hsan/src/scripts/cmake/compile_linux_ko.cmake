cmake_minimum_required(VERSION 3.17.3)

function(build_kernel_module)

    # 源码复制
    set(RELATIVE_PATH_SOURCE)
    foreach(src ${LIST_MOD_SOURCES})
        cmake_path(RELATIVE_PATH src OUTPUT_VARIABLE rlt)
        if(rlt)
            set(src ${rlt})
            unset(rlt)
        endif()
        list(APPEND RELATIVE_PATH_SOURCE ${src})
    endforeach()
    set(LIST_MOD_SOURCES ${RELATIVE_PATH_SOURCE})
    unset(RELATIVE_PATH_SOURCE)

    # 构建Target命名
    set(BUILD_TARGET ${TARGET_BUILD_PREFIX}${MODULE_NAME}${TARGET_BUILD_POSTFIX})
    set(CLEAN_TARGET ${TARGET_CLEAN_PREFIX}${MODULE_NAME}${TARGET_CLEAN_POSTFIX})

    if(CUSTOM_LINUX_INSTALL_MODULE_DIR)
        set(CONIFG_INSTALL_ROOTFS_USR_KO_DIR ${CUSTOM_LINUX_INSTALL_MODULE_DIR})
    endif()

    set(IDENTEY_PREFIX ${CONFIG_CHIP_NAME}_${CONFIG_PRODUCT_NAME}_${CONFIG_SDK_VER_TYPE})

    # 构建Target
    if(EXISTS
        ${CMAKE_CURRENT_SOURCE_DIR}/${IDENTEY_PREFIX}_${MODULE_NAME}.ko
        AND RELEASE_TYPE STREQUAL "BIN"
    )
        add_custom_target(${BUILD_TARGET}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_CURRENT_SOURCE_DIR}/${IDENTEY_PREFIX}_Module.symvers
                ${SYMVERS_DIR}/${MODULE_NAME}_Module.symvers
            COMMAND ${CMAKE_COMMAND} -E copy ${IDENTEY_PREFIX}_${MODULE_NAME}.ko
                ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko
            COMMAND echo ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko >> ${CONFIG_CODE_SIZE_TXT}
            COMMENT "install ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko"
        )
    else()

        set(INC_DEP)
        foreach(DIR ${LIST_MOD_PUBLIC_INC})
            file(GLOB INC_DEP_T "${DIR}/*.h")
            list(APPEND INC_DEP ${INC_DEP_T})
        endforeach()

        foreach(DIR ${LIST_MOD_PRIVATE_INC})
            file(GLOB INC_DEP_T "${DIR}/*.h")
            list(APPEND INC_DEP ${INC_DEP_T})
        endforeach()

            # 自定义构建命令
        add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.ko
            DEPENDS ${LIST_MOD_SOURCES} ${INC_DEP}
                ${CONFIG_LINUX_KERNEL_DIR}/.config
                $<$<NOT:${CONFIG_SDK_WITHOUT_KERNEL}>:build_linux_module>
                ${CMAKE_CURRENT_BINARY_DIR}/Kbuild
            COMMAND $(MAKE) -C ${CONFIG_LINUX_KERNEL_DIR}
                M=${CMAKE_CURRENT_BINARY_DIR}
                src=${CMAKE_CURRENT_SOURCE_DIR}
                ARCH=${CONFIG_LINUX_KERNEL_TYPE}
                'CROSS_COMPILE=${CMAKE_C_COMPILER_LAUNCHER} ${CONFIG_CROSS_COMPILE}' modules
            COMMAND ${CMAKE_COMMAND} -E copy Module.symvers
                ${SYMVERS_DIR}/${MODULE_NAME}_Module.symvers
        )

        add_custom_command(OUTPUT ${CONIFG_INSTALL_OBJDUMP_DIR}/${MODULE_NAME}.objdump
            DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.ko
            COMMAND ${CMAKE_OBJDUMP} -S ${MODULE_NAME}.ko > ${MODULE_NAME}.objdump
            COMMAND ${CMAKE_COMMAND} -E copy ${MODULE_NAME}.objdump
                ${CONIFG_INSTALL_OBJDUMP_DIR}/${MODULE_NAME}.objdump
        )

        add_custom_command(OUTPUT ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko
            DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.ko
            COMMAND ${CMAKE_COMMAND} -E copy ${MODULE_NAME}.ko
                ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko
            COMMAND ${CMAKE_STRIP} ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko --strip-unneeded
            COMMAND echo ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko >> ${CONFIG_CODE_SIZE_TXT}
            COMMENT "install ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko [striped]"
        )

        set(LIST_RELEASE_SOURCE_DIR ${LIST_MOD_PRIVATE_INC} ${LIST_MOD_PUBLIC_INC})
        # 替换kbuild占位符，定制单个ko编译
        kbuild_replace()

        add_custom_target(${MODULE_NAME}.ko
            DEPENDS
                ${ORIFIN_TARGET}
                ${DEPEND_LINUX_MODULE_NAME}
                ${CMAKE_CURRENT_BINARY_DIR}/${MODULE_NAME}.ko
                ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR}/${MODULE_NAME}.ko
                ${CONIFG_INSTALL_OBJDUMP_DIR}/${MODULE_NAME}.objdump
        )

        add_custom_target(${BUILD_TARGET}
            DEPENDS ${MODULE_NAME}.ko
        )
        add_custom_target(clean_${MODULE_NAME}.ko
            COMMAND ${CMAKE_COMMAND} -E rm -f ${SYMVERS_DIR}/${MODULE_NAME}_Module.symvers
            COMMAND $(MAKE) -C ${CONFIG_LINUX_KERNEL_DIR}
                M=${CMAKE_CURRENT_BINARY_DIR} clean
            COMMENT "clean ${SYMVERS_DIR}/${MODULE_NAME}_Module.symvers"
        )

        add_custom_target(build_sdk_${MODULE_NAME}
            COMMAND exit 1
            COMMENT "[Error] This target has been discarded. Use `${MODULE_NAME}.ko` or `${BUILD_TARGET}`."
        )
    endif()

    string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_TARGET_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(RELEASE_TYPE STREQUAL "BIN")
        add_custom_target(release_${MODULE_NAME}
            DEPENDS ${BUILD_TARGET}
            COMMAND ${CMAKE_COMMAND} -E copy
                ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt
                ${RELEASE_TARGET_DIR}/CMakeLists.txt
            COMMAND ${CMAKE_COMMAND} -E copy
                ${MODULE_NAME}.ko
                ${RELEASE_TARGET_DIR}/${IDENTEY_PREFIX}_${MODULE_NAME}.ko
            COMMAND ${CMAKE_COMMAND} -E copy
                Module.symvers
                ${RELEASE_TARGET_DIR}/${IDENTEY_PREFIX}_Module.symvers
        )
    else()
        add_custom_target(release_${MODULE_NAME}
            COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt
                ${RELEASE_TARGET_DIR}/CMakeLists.txt
        )
        foreach(src ${LIST_MOD_SOURCES})
            add_custom_command(TARGET release_${MODULE_NAME}
                COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/${src}
                    ${RELEASE_TARGET_DIR}/${src}
            )
        endforeach()

        list(FILTER INC_DEP INCLUDE REGEX "${CMAKE_CURRENT_SOURCE_DIR}")

        foreach(file_r ${INC_DEP})
            string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_HEADFILE "${file_r}")
            add_custom_command(TARGET release_${MODULE_NAME}
                COMMAND ${CMAKE_COMMAND} -E copy ${file_r}
                    ${RELEASE_HEADFILE}
            )
        endforeach()
    endif()

    add_dependencies(release_all release_${MODULE_NAME})

    add_dependencies(${TARGET_BUILD_PREFIX}${WHOLE_TAGET_NAME}${TARGET_BUILD_POSTFIX} ${MODULE_NAME}.ko)
    add_dependencies(${TARGET_CLEAN_PREFIX}${WHOLE_TAGET_NAME}${TARGET_CLEAN_POSTFIX} clean_${MODULE_NAME}.ko)


endfunction()

macro(kbuild_replace)
    if(PLUGIN)
        string(REPLACE ";" "\n" PLUGIN "${PLUGIN}")
    endif()

    set(DEPEND_LINUX_MODULE_NAME ${LIST_MOD_PRIVATE_DEPEND})
    set(ORIFIN_TARGET ${LIST_MOD_PRIVATE_DEPEND})
    list(FILTER ORIFIN_TARGET INCLUDE REGEX "\\*.*")
    list(FILTER DEPEND_LINUX_MODULE_NAME EXCLUDE REGEX "\\*.*")
    list(TRANSFORM ORIFIN_TARGET REPLACE "\\*" "")

    set(LIST_MOD_PRIVATE_SYM ${DEPEND_LINUX_MODULE_NAME})
    list(TRANSFORM LIST_MOD_PRIVATE_SYM PREPEND ${CMAKE_BINARY_DIR}/symvers/)
    list(TRANSFORM LIST_MOD_PRIVATE_SYM APPEND _Module.symvers)
    string(REPLACE ";" " " LIST_MOD_PRIVATE_SYM "${LIST_MOD_PRIVATE_SYM}")

    list(TRANSFORM DEPEND_LINUX_MODULE_NAME APPEND ".ko")


    list(TRANSFORM LIST_MOD_PUBLIC_INC PREPEND "-I")
    list(TRANSFORM LIST_MOD_PUBLIC_DEF PREPEND "-D")

    list(TRANSFORM LIST_MOD_PRIVATE_INC PREPEND "-I")
    list(TRANSFORM LIST_MOD_PRIVATE_DEF PREPEND "-D")

    string(REPLACE ";" " " LIST_MOD_PUBLIC_OPTIONS "${LIST_MOD_PUBLIC_OPTIONS}")
    string(REPLACE ";" " " LIST_MOD_PRIVATE_OPTIONS "${LIST_MOD_PRIVATE_OPTIONS}")

    string(REPLACE ";" " " LIST_MOD_PUBLIC_INC "${LIST_MOD_PUBLIC_INC}")
    string(REPLACE ";" " " LIST_MOD_PUBLIC_DEF "${LIST_MOD_PUBLIC_DEF}")
    string(REPLACE ";" " " LIST_MOD_PRIVATE_INC "${LIST_MOD_PRIVATE_INC}")
    string(REPLACE ";" " " LIST_MOD_PRIVATE_DEF "${LIST_MOD_PRIVATE_DEF}")

    set(LIST_MOD_SOCUCES_OBJ ${LIST_MOD_SOURCES})
    list(TRANSFORM LIST_MOD_SOCUCES_OBJ REPLACE "\\.c$" ".o")
    list(TRANSFORM LIST_MOD_SOCUCES_OBJ REPLACE "\\.S$" ".o")
    list(TRANSFORM LIST_MOD_SOCUCES_OBJ REPLACE "\\.s$" ".o")
    string(REPLACE ";" " " LIST_MOD_SOCUCES_OBJ "${LIST_MOD_SOCUCES_OBJ}")

    string(REPLACE ";" " " LIST_MOD_SOCUCES_OBJ "${LIST_MOD_SOCUCES_OBJ}")
    string(REPLACE ";" " " LIST_MOD_PUBLIC_SYM "${LIST_MOD_PUBLIC_SYM}")

    configure_file(${KBUILD_FILE} Kbuild @ONLY)
endmacro()
