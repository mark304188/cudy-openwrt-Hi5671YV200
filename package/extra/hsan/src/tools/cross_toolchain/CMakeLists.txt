#===============================================================================
# @brief    cmake mod list
# Copyright (c) CompanyNameMagicTag 2022-2023. All rights reserved.
#===============================================================================
cmake_minimum_required(VERSION 3.17)

# 工程名称
project(CROSS_TOOLCHAIN)
add_custom_target(prebuild_crosstool)
add_dependencies(prebuild_all prebuild_crosstool)
string(REPLACE "${ROOT_DIR}" "${CONFIG_RELEASE_DIR}" RELEASE_INSTALL_DIR ${CMAKE_CURRENT_SOURCE_DIR})
set(TOOLCHAIN_32_DIR_NAME gcc-20250305-arm-v01c01-linux-musleabi)

function(build_arm_mix510_linux)
    set(TOOLCHAIN_FILENAME arm-mix510-linux.tgz)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/${TOOLCHAIN_32_DIR_NAME})
        set(TOOLCHAIN_FILENAME ${TOOLCHAIN_32_DIR_NAME})
        set(PROCESS_RENAME_TOOLCHAIN
            COMMAND mv ${TOOLCHAIN_32_DIR_NAME} arm-mix510-linux
            COMMAND mv arm-mix510-linux/arm-v01c01-linux-musleabi-gcc
                arm-mix510-linux/arm-mix510-linux
            COMMAND cd arm-mix510-linux/arm-mix510-linux && ./tools/rename_toolchain.sh
                ${CMAKE_CURRENT_BINARY_DIR}/arm-mix510-linux/arm-mix510-linux/bin
                arm-mix510-linux
        )
    endif()

    set(CONFIG_PRIVATE_C_LIB_DIR
        ${CONFIG_PUBLIC_COMPILE_FLAGS_CPU}
        ${CONFIG_PUBLIC_COMPILE_FLAGS_FLOAT_ABI}
        ${CONFIG_PUBLIC_COMPILE_FLAGS_FPU}
    )
    set(CONFIG_RUNTIME_LIB_DIR
        ${CONFIG_RUNTIME_LIB_CPU}
        ${CONFIG_RUNTIME_LIB_FLOAT_ABI}
        ${CONFIG_RUNTIME_LIB_FPU}
    )
    if(CONFIG_RUNTIME_LIB_DIR)
        set(CONFIG_PRIVATE_C_LIB_DIR ${CONFIG_RUNTIME_LIB_DIR})
    endif()
    string(REPLACE ";" "_" CONFIG_PRIVATE_C_LIB_DIR "${CONFIG_PRIVATE_C_LIB_DIR}")

    set(LIST_PRIVATE_TMPFS_C_LIB_FILE
        libc.so
        ld-musl-arm.so.1
    )
    set(LIST_PRIVATE_ROOTFS_C_LIB_FILE
        libc.so
        ld-musl-arm.so.1
        libstdc++.so
        libstdc++.so.6
        libstdc++.so.6.0.28
        libgcc_s.so
        libgcc_s.so.1
        libatomic.so
        libatomic.so.1
        libatomic.so.1.2.0
        libgomp.so
        libgomp.so.1
        libgomp.so.1.0.0
    )
    add_library(atomic INTERFACE IMPORTED GLOBAL)
    target_link_libraries(atomic INTERFACE
        ${CONIFG_INSTALL_ROOTFS_DIR}/lib/libatomic.so.1
    )
    add_custom_target(prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E rm -rf arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CONIFG_INSTALL_TMPFS_DIR}/lib
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CONIFG_INSTALL_ROOTFS_DIR}/lib
    )
    if(PROCESS_RENAME_TOOLCHAIN)
        add_custom_command(TARGET prebuild_arm-mix510-linux
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/${TOOLCHAIN_32_DIR_NAME}
                ${CMAKE_CURRENT_BINARY_DIR}/${TOOLCHAIN_32_DIR_NAME}
            COMMENT "copy ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/${TOOLCHAIN_32_DIR_NAME}"
        )
    else()
        add_custom_command(TARGET prebuild_arm-mix510-linux
            COMMAND ${CMAKE_COMMAND} -E tar -xf
                ${CMAKE_CURRENT_SOURCE_DIR}/${TOOLCHAIN_FILENAME}
            COMMENT "unzip ${CMAKE_CURRENT_SOURCE_DIR}/TOOLCHAIN_FILENAME"
        )
    endif()
    add_custom_command(TARGET prebuild_arm-mix510-linux
        ${PROCESS_RENAME_TOOLCHAIN}
        COMMENT "rename ${TOOLCHAIN_FILENAME}"
    )

    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_CURRENT_SOURCE_DIR}/patch-arm-mix510-linux/
            ./arm-mix510-linux/
        COMMENT "patching ${CMAKE_CURRENT_SOURCE_DIR}/patch-arm-mix510-linux/"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/arm-mix510-linux
    )
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${LIST_PRIVATE_ROOTFS_C_LIB_FILE}
        WORKING_DIRECTORY ${CONIFG_INSTALL_ROOTFS_DIR}/lib
    )
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${LIST_PRIVATE_TMPFS_C_LIB_FILE}
        WORKING_DIRECTORY ${CONIFG_INSTALL_TMPFS_DIR}/lib
    )
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E tar -xf runtime_lib.tar.gz
            -- runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}
        COMMENT "unzip runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}"
        WORKING_DIRECTORY arm-mix510-linux
    )
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND ${CMAKE_COMMAND} -E tar -xf lib.tgz
        COMMENT "unzip  runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}/lib.tgz"
        WORKING_DIRECTORY arm-mix510-linux/runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}
    )
    if(CONFIG_COMPONENT_SOLUTION_ROOTFS)
        add_custom_command(TARGET prebuild_arm-mix510-linux
            COMMAND cp -drf ${LIST_PRIVATE_ROOTFS_C_LIB_FILE}
                ${CONIFG_INSTALL_ROOTFS_DIR}/lib/
            COMMENT "install runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR} to ${CONIFG_INSTALL_ROOTFS_DIR}/lib/"
            WORKING_DIRECTORY arm-mix510-linux/runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}/lib
        )
    endif()
if (CONFIG_ASAN)
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND cp -drf libasan.so libasan.so.6 libasan.so.6.0.0
            ${CONIFG_INSTALL_ROOTFS_DIR}/lib/
        WORKING_DIRECTORY arm-mix510-linux/arm-mix510-linux/arm-linux-musleabi/lib
    )
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND cp -drf libasan.so libasan.so.6 libasan.so.6.0.0
            ${CONIFG_INSTALL_TMPFS_DIR}/lib/
        WORKING_DIRECTORY arm-mix510-linux/arm-mix510-linux/arm-linux-musleabi/lib
    )
endif()
    add_custom_command(TARGET prebuild_arm-mix510-linux
        COMMAND cp -drf ${LIST_PRIVATE_TMPFS_C_LIB_FILE}
            ${CONIFG_INSTALL_TMPFS_DIR}/lib/
        COMMENT "install runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR} to ${CONIFG_INSTALL_TMPFS_DIR}/lib/"
        WORKING_DIRECTORY arm-mix510-linux/runtime_lib/${CONFIG_PRIVATE_C_LIB_DIR}/lib
    )
    add_dependencies(prebuild_crosstool prebuild_arm-mix510-linux)
endfunction()

function(build_linx_llvm_binary_release)
    add_custom_target(prebuild_linx_llvm_binary_release
        COMMAND ${CMAKE_COMMAND} -E tar -xf
            ${CMAKE_CURRENT_SOURCE_DIR}/linx-llvm-binary-release.tar.gz
        COMMENT "unzip ${CMAKE_CURRENT_SOURCE_DIR}/linx-llvm-binary-release.tar.gz"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )

    add_dependencies(prebuild_crosstool prebuild_linx_llvm_binary_release)

    add_custom_target(release_linx_llvm_binary_release
        COMMAND ${CMAKE_COMMAND} -E copy
            ${CMAKE_CURRENT_SOURCE_DIR}/linx-llvm-binary-release.tar.gz
            ${RELEASE_INSTALL_DIR}/linx-llvm-binary-release.tar.gz
        COMMENT "install ${RELEASE_INSTALL_DIR}/linx-llvm-binary-release.tar.gz"
    )
    add_dependencies(release_all release_linx_llvm_binary_release)

endfunction()

function(build_linx_llvm_binary_release_musl)
    add_custom_target(prebuild_linx-llvm-binary-release-musl)
    add_dependencies(prebuild_crosstool prebuild_linx-llvm-binary-release-musl)

endfunction()

function(build_xtensa)
    add_custom_target(prebuild_xtensa
        COMMAND ${CMAKE_COMMAND} -E tar -xf
            ${CMAKE_CURRENT_SOURCE_DIR}/xtensa.tar.bz2
        COMMENT "unzip ${CMAKE_CURRENT_SOURCE_DIR}/xtensa.tar.bz2\
            \n       into ${CMAKE_CURRENT_BINARY_DIR}"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )

    add_dependencies(prebuild_crosstool prebuild_xtensa)

    add_custom_target(release_xtensa
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/xtensa.tar.bz2
            ${RELEASE_INSTALL_DIR}/xtensa.tar.bz2
        COMMENT "install ${RELEASE_INSTALL_DIR}/xtensa.tar.bz2"
    )
    add_dependencies(release_all release_xtensa)
endfunction()

function(build_aarch64_mix410_linux)
    set(TOOLCHAIN_FILENAME aarch64-mix410-linux.tar.bz2)
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/gcc-20240116-aarch64-v01c01-linux-musl)
        set(TOOLCHAIN_FILENAME gcc-20240116-aarch64-v01c01-linux-musl)
        set(PROCESS_RENAME_TOOLCHAIN
            COMMAND mv gcc-20240116-aarch64-v01c01-linux-musl/ aarch64-mix410-linux/
            COMMAND mv aarch64-mix410-linux/aarch64-v01c01-linux-musl-gcc/
                aarch64-mix410-linux/aarch64-mix410-linux
            COMMAND cd aarch64-mix410-linux/aarch64-mix410-linux/ && ./tools/rename_toolchain.sh
                ${CMAKE_CURRENT_BINARY_DIR}/aarch64-mix410-linux/aarch64-mix410-linux/bin
                aarch64-linux-gnu
            COMMAND cd aarch64-mix410-linux/aarch64-mix410-linux &&
                ${CMAKE_COMMAND} -E create_symlink bin/ host_bin
        )
    endif()

    if(PROCESS_RENAME_TOOLCHAIN)
        add_custom_target(prebuild_aarch64-mix410-linux
            COMMAND ${CMAKE_COMMAND} -E rm -fr aarch64-mix410-linux
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/gcc-20240116-aarch64-v01c01-linux-musl
                ${CMAKE_CURRENT_BINARY_DIR}/gcc-20240116-aarch64-v01c01-linux-musl
            COMMENT "copy ${CMAKE_CURRENT_SOURCE_DIR}/HiChassis/gcc-20240116-aarch64-v01c01-linux-musl"
        )
    else()
        add_custom_target(prebuild_aarch64-mix410-linux
            COMMAND ${CMAKE_COMMAND} -E rm -fr aarch64-mix410-linux
            COMMAND ${CMAKE_COMMAND} -E tar -xf
                ${CMAKE_CURRENT_SOURCE_DIR}/${TOOLCHAIN_FILENAME}
            COMMENT "unzip ${CMAKE_CURRENT_SOURCE_DIR}/${TOOLCHAIN_FILENAME}"
        )
    endif()
    add_custom_command(TARGET prebuild_aarch64-mix410-linux
        ${PROCESS_RENAME_TOOLCHAIN}
        COMMENT "rename aarch64-mix410-linux"
    )

    add_dependencies(prebuild_crosstool prebuild_aarch64-mix410-linux)

    add_custom_target(release_aarch64-mix410-linux
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/aarch64-mix410-linux.tar.bz2
            ${RELEASE_INSTALL_DIR}/aarch64-mix410-linux.tar.bz2
        COMMENT "install ${RELEASE_INSTALL_DIR}/aarch64-mix410-linux.tar.bz2"
    )
    add_dependencies(release_all release_aarch64-mix410-linux)
endfunction()

function(build_hcc_riscv32_musl)
    add_custom_target(prebuild_hcc_riscv32_musl
        COMMAND ${CMAKE_COMMAND} -E tar -xf ${CMAKE_CURRENT_SOURCE_DIR}/hcc_riscv32_musl.tar.gz
        COMMENT "unzip ${CMAKE_CURRENT_SOURCE_DIR}/hcc_riscv32_musl.tar.gz\
            \n       into ${CMAKE_CURRENT_BINARY_DIR}"
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    )

    add_dependencies(prebuild_crosstool prebuild_hcc_riscv32_musl)

    add_custom_target(release_hcc_riscv32_musl
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_SOURCE_DIR}/hcc_riscv32_musl.tar.gz
            ${RELEASE_INSTALL_DIR}/hcc_riscv32_musl.tar.gz
        COMMENT "install ${RELEASE_INSTALL_DIR}/hcc_riscv32_musl.tar.gz"
    )
    add_dependencies(release_all release_hcc_riscv32_musl)
endfunction()

function(build_apache_maven)
    set(CONFIG_IP_VERSION_APACHE_MAVEN 3.8.3)
    add_custom_target(prebuild_apache-maven
        COMMAND ${CMAKE_COMMAND} -E rm -rf
            apache-maven-${CONFIG_IP_VERSION_APACHE_MAVEN}
        COMMAND ${CMAKE_COMMAND} -E tar -xf
            ${CMAKE_CURRENT_SOURCE_DIR}/apache-maven-${CONFIG_IP_VERSION_APACHE_MAVEN}-bin.tar.gz
        COMMENT "unzip apache-maven-${CONFIG_IP_VERSION_APACHE_MAVEN}-bin.tar.gz"
    )
    add_dependencies(prebuild_all prebuild_apache-maven)
endfunction()

if(CONFIG_TOOLCHIAN_SEL_ARM_MIX510_LINUX STREQUAL ON)
    build_arm_mix510_linux()
endif()

if(CONFIG_TOOLCHIAN_SEL_ARM_CC_RISCV32_MUSl STREQUAL ON)
    build_hcc_riscv32_musl()
endif()

if(CONFIG_TOOLCHIAN_SEL_ARM_XTENSA STREQUAL ON)
    build_xtensa()
endif()

if(CONFIG_TOOLCHIAN_SEL_ARM_LINX_LLVM_BINARY_RELEASE STREQUAL ON)
    build_linx_llvm_binary_release()
endif()

if(CONFIG_TOOLCHIAN_SEL_ARM_AARCH64_MIX410_LINUX STREQUAL ON)
    build_aarch64_mix410_linux()
endif()

if(CONFIG_TOOLCHIAN_SEL_APACHE_MAVEN STREQUAL ON)
    build_apache_maven()
endif()

if(CONFIG_TOOLCHIAN_BISHENG201_RSCIV32)
    build_linx_llvm_binary_release_musl()
endif()

release_self()
