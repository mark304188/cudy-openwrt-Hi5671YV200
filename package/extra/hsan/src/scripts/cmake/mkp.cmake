#===============================================================================
# @brief    cmake global variable
# Copyright (c) CompanyNameMagicTag 2022-2024. All rights reserved.
#===============================================================================
set(MAKE_PACKAGE ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/make_package.sh)
if ("${CONFIG_KERNEL_INITRAMFS_SOURCE_DIR}" STREQUAL "${CONIFG_INSTALL_ROOTFS_DIR}")
     set(ROOTFS_CFG ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/rootfs_as_initramfs.cfg)
else()
    set(ROOTFS_CFG ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/rootfs.cfg)
endif()

add_custom_target(build_rootfs_prepare)

# make file system
add_custom_target(build_mkp_image)

string(TIMESTAMP COMPILE_TIME "%Y-%m-%d %H:%M:%S")
if(EXISTS ${CONIFG_INSTALL_OVERLAY_DIR})
    set(HI_VERSION_DIR ${CONIFG_INSTALL_OVERLAY_DIR}/hi_version)
else()
    set(HI_VERSION_DIR ${CONFIG_INSTALL_ROOTFS_DIR}/etc/hi_version)
endif()

add_custom_target(build_touch_hi_version
    DEPENDS $<TARGET_NAME_IF_EXISTS:build_rootfs_prepare>
    COMMAND rm -f ${HI_VERSION_DIR}
    COMMAND touch ${HI_VERSION_DIR}
    COMMAND echo "chip name          :${CONFIG_CHIP_NAME}_${CONFIG_CHIP_VERSION}" >> ${HI_VERSION_DIR}
    COMMAND echo "product name       :${CONFIG_PRODUCT_NAME}" >> ${HI_VERSION_DIR}
    COMMAND echo "glb version type   :${CONFIG_GLB_VER_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "boot version type  :${CONFIG_BOOT_VER_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "sdk version type   :${CONFIG_SDK_VER_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "kernel version type:${CONFIG_KERNEL_VER_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "hgw version type   :${CONFIG_HGW_VER_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "product  version   :${CONFIG_PRODUCT_VERSION}" >> ${HI_VERSION_DIR}
    COMMAND echo "flash type         :${CONFIG_FLASH_TYPE}" >> ${HI_VERSION_DIR}
    COMMAND echo "release time       :${COMPILE_TIME}" >> ${HI_VERSION_DIR}
)

if(CONFIG_OPENSRC_OPENWRT)
    add_custom_command(TARGET build_rootfs_prepare
        COMMAND cp -af rootfs.wrt/* rootfs/
        COMMENT "copy rootfs.wrt to rootfs..."
        WORKING_DIRECTORY ${CONFIG_INSTALL_DIR}
    )
endif()

if(EXISTS ${CONIFG_INSTALL_OVERLAY_DIR})
    add_custom_command(TARGET build_touch_hi_version
        COMMAND rm -f ${CONFIG_INSTALL_ROOTFS_DIR}/etc/hi_version
        COMMAND ln -sf /overlay/hi_version ${CONFIG_INSTALL_ROOTFS_DIR}/etc/hi_version
    )
endif()

set(PROCESS_ROOTFS_HEAD
    ./image_sign_pack/make_rootfs_head
    ./
    ${CONIFG_INSTALL_MIDDLEWARE_DIR}
    ${CONIFG_INSTALL_IMAGE_DIR}
    ${CONFIG_SOLUTION_DIR}
    ${CONFIG_UBOOT_SIZE_MAX}
    ${CONFIG_CHIP_NAME}
    ${CMAKE_CURRENT_BINARY_DIR}/pack_image_out
    ${CONFIG_PRODUCT_NAME}
    ${CONFIG_BOOT_UNSECBOOT}
    ${CONFIG_IMAGE_HASH_CHECK}
)

add_custom_target(build_mkp_rootfs_jffs2
    COMMAND rm -f ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.rw.img
    COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mkfs.jffs2
        -d ${CONFIG_INSTALL_ROOTFS_DIR}
        -l -p
        -e ${CONFIG_FLASH_BLOCK_SIZE}
        -s ${CONFIG_FLASH_PAGE_SIZE}
        -n
        -o ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.rw.img
    COMMAND echo "Make rootfs.rw.img images Successed"
)
add_dependencies(build_mkp_rootfs_jffs2 build_touch_hi_version)

add_custom_target(build_mkp_rootfs_ext4
    COMMAND rm -f ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ext4
    COMMAND dd if=/dev/zero of=${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ext4 bs=1k count=70k
    COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mkfs.ext4
        -F -i 4096
        -d ${CONFIG_INSTALL_ROOTFS_DIR}
        ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ext4
    COMMAND echo "Make rootfs.ext4 images Successed"
)
add_dependencies(build_mkp_rootfs_ext4 build_touch_hi_version)

add_custom_target(build_mkp_rootfs_ramdisk
    COMMAND sh -c 'cd ${CONFIG_INSTALL_ROOTFS_DIR} &&
        find . | cpio -H newc -o '| gzip -9 > ${CONIFG_INSTALL_IMAGE_DIR}/new_initramfs.cpio.gz
    COMMAND mkimage -A arm -T ramdisk -C gzip
        -d ${CONIFG_INSTALL_IMAGE_DIR}/new_initramfs.cpio.gz ${CONIFG_INSTALL_IMAGE_DIR}/uramdisk.image.gz
    COMMAND echo "Make ramdisk Successed"
)
add_dependencies(build_mkp_rootfs_ramdisk build_touch_hi_version)

add_custom_target(build_mkp_rootfs_squashfs
    COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mksquashfs
    ${CONFIG_INSTALL_ROOTFS_DIR}
    ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.squashfs
    -b ${CONFIG_FLASH_BLOCK_SIZE}
    -noappend -root-owned -comp xz
    COMMAND echo "Make rootfs.squashfs Successed"
)
add_dependencies(build_mkp_rootfs_squashfs build_touch_hi_version)

if(EXISTS ${CONIFG_INSTALL_OVERLAY_DIR})
    set(LOCAL_INSTALL_USR_KO_DIR ${CONIFG_INSTALL_OVERLAY_USR_KO_DIR})
    add_custom_target(build_mkp_rootfs_squashfs_ubi
        COMMAND mkdir -p ${CONFIG_INSTALL_ROOTFS_DIR}/overlay
        COMMAND cp ${CONFIG_HOSTTOOLS_DIR}/mkp/ubinize_rootfs_ro.cfg ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/
        COMMAND sed -i \'s\#PATH\#${CONIFG_INSTALL_MIDDLEWARE_DIR}\#g\'
            ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_ro.cfg
        COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mksquashfs
            ${CONFIG_INSTALL_ROOTFS_DIR}
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.basic.ro
            -b ${CONFIG_FLASH_BLOCK_SIZE}
            -noappend -root-owned -comp xz
            -force-uid ${CONFIG_ROOTFS_UID} -force-gid ${CONFIG_ROOTFS_GID}
        COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mksquashfs
            ${CONIFG_INSTALL_OVERLAY_DIR}
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.overlay.ro
            -b ${CONFIG_FLASH_BLOCK_SIZE}
            -noappend -root-owned -comp xz
            -force-uid ${CONFIG_ROOTFS_UID} -force-gid ${CONFIG_ROOTFS_GID}
        COMMAND fakeroot ubinize
            -o ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ro.img
            -m 2KiB -v
            -p ${CONFIG_FLASH_BLOCK_SIZE}
            ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_ro.cfg
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ro.img
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.ro.tmp.0
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.basic.ro
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.ro.tmp.1
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.overlay.ro
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.ro.tmp.2
        COMMAND echo "CONFIG_BUILD_IMAGE_HEAD=${CONFIG_BUILD_IMAGE_HEAD}"
        COMMAND "$<$<BOOL:${CONFIG_BUILD_IMAGE_HEAD}>:${PROCESS_ROOTFS_HEAD}>"
        COMMAND echo "Make rootfs.ro.img Successed"
        WORKING_DIRECTORY ${CONFIG_TOOLS_DIR}
        COMMAND_EXPAND_LISTS
    )
else()
    set(LOCAL_INSTALL_USR_KO_DIR ${CONIFG_INSTALL_ROOTFS_USR_KO_DIR})
    add_custom_target(build_mkp_rootfs_squashfs_ubi
        COMMAND cp ${CONFIG_HOSTTOOLS_DIR}/mkp/ubinize_rootfs_squashfs.cfg ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/
        COMMAND sed -i \'s\#PATH\#${CONIFG_INSTALL_IMAGE_DIR}\#g\'
            ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_squashfs.cfg
        COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mksquashfs
            ${CONFIG_INSTALL_ROOTFS_DIR}
            ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.squashfs.tmp
            -b ${CONFIG_FLASH_BLOCK_SIZE}
            -noappend -root-owned -comp xz
            -force-uid ${CONFIG_ROOTFS_UID} -force-gid ${CONFIG_ROOTFS_GID}
        COMMAND fakeroot ubinize
            -o ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ro.img
            -m 2KiB -v
            -p ${CONFIG_FLASH_BLOCK_SIZE}
            ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_squashfs.cfg
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.ro.img
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.ro.tmp.0
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.squashfs.tmp
            ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.ro.tmp.1
        COMMAND rm -f ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.squashfs.tmp
        COMMAND echo "CONFIG_BUILD_IMAGE_HEAD=${CONFIG_BUILD_IMAGE_HEAD}"
        COMMAND "$<$<BOOL:${CONFIG_BUILD_IMAGE_HEAD}>:${PROCESS_ROOTFS_HEAD}>"
        COMMAND echo "Make rootfs.ro.img Successed"
        WORKING_DIRECTORY ${CONFIG_TOOLS_DIR}
        COMMAND_EXPAND_LISTS
    )
endif()

add_dependencies(build_mkp_rootfs_squashfs_ubi build_touch_hi_version)

if(ubifs IN_LIST CONFIG_ROOTFS_TYPE AND EXISTS ${CONFIG_BUILD_DIR}/chip/${CONFIG_CHIP_NAME}/dts/${CONFIG_CHIP_NAME}.dts.tmp)
    execute_process(
        COMMAND cat ${CONFIG_CHIP_NAME}.dts.tmp
        COMMAND grep -A 1 rootfs
        COMMAND awk NR==2{print}
        COMMAND awk -F "\(" "{print $(NF)}"
        COMMAND awk -F "\)" "{print $1}"
        OUTPUT_VARIABLE ROOTFS_PARTS_SIZE
        WORKING_DIRECTORY ${CONFIG_BUILD_DIR}/chip/${CONFIG_CHIP_NAME}/dts
    )
    message("ROOTFS_PARTS_SIZE: ${ROOTFS_PARTS_SIZE}")
    math(EXPR MAX_LOGICAL_BLOCK_NUM "(${ROOTFS_PARTS_SIZE}) / ${CONFIG_FLASH_BLOCK_SIZE}")
    math(EXPR ROOTFS_SIZE "${ROOTFS_PARTS_SIZE}")
    message("MAX_LOGICAL_BLOCK_NUM: ${MAX_LOGICAL_BLOCK_NUM}")
endif()

add_custom_target(build_mkp_rootfs_ubifs
    COMMAND cp ${CONFIG_HOSTTOOLS_DIR}/mkp/ubinize_rootfs_rw.cfg ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/
    COMMAND sed -i \'s\#PATH\#${CONIFG_INSTALL_MIDDLEWARE_DIR}\#g\'
        ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_rw.cfg
    COMMAND sed -i \'s\#BASIC_SIZE\#${CONFIG_BASIC_VOL_SIZE}\#g\'
        ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_rw.cfg
    COMMAND sed -i \'s\#OVERLAY_SIZE\#${CONFIG_OVERLAY_VOL_SIZE}\#g\'
        ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_rw.cfg
    COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mkfs.ubifs
        -d ${CONFIG_INSTALL_ROOTFS_DIR}
        -m ${CONFIG_FLASH_PAGE_SIZE} -e ${CONFIG_FLASH_LOGIC_BLOCK_SIZE} -c ${MAX_LOGICAL_BLOCK_NUM}
        -x zlib -j ${CONFIG_BASIC_JOURNAL_SIZE} -o ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.basic.rw
    COMMAND fakeroot ${MAKE_PACKAGE} ${CONFIG_INSTALL_DIR} ${ROOTFS_CFG} mkfs.ubifs
        -d ${CONIFG_INSTALL_OVERLAY_DIR}
        -m ${CONFIG_FLASH_PAGE_SIZE} -e ${CONFIG_FLASH_LOGIC_BLOCK_SIZE} -c ${MAX_LOGICAL_BLOCK_NUM}
        -x zlib -j ${CONFIG_OVERLAY_JOURNAL_SIZE} -o ${CONIFG_INSTALL_MIDDLEWARE_DIR}/rootfs.overlay.rw
)
if(CONFIG_BASIC_VOL_SIZE)
    add_custom_command(TARGET build_mkp_rootfs_ubifs
        COMMAND fakeroot ubinize
            -o ${CONIFG_INSTALL_IMAGE_DIR}/rootfs.rw.img
            -m 2KiB -v
            -p ${CONFIG_FLASH_BLOCK_SIZE}
            ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_rootfs_rw.cfg
        COMMAND echo "Make rootfs.rw.img Successed"
)
else()
    add_custom_command(TARGET build_mkp_rootfs_ubifs
        COMMAND python3 -B ${CONFIG_PYTHON_DIR}/mkubifs.py
            ${CONFIG_CHIP_NAME}/product_${CONFIG_PRODUCT_NAME}/size_baseline.json
            ${CONFIG_FLASH_BLOCK_SIZE}
            ${CONFIG_FLASH_PAGE_SIZE}
            ${ROOTFS_SIZE}
            ${CONFIG_BASIC_JOURNAL_SIZE}
            ${CONFIG_OVERLAY_JOURNAL_SIZE}
            ${CONFIG_IDENTITY}
        COMMAND echo "Make rootfs.rw.img Successed"
)
endif()
add_dependencies(build_mkp_rootfs_ubifs build_touch_hi_version)

add_custom_target(build_mkp_rootfs_fwk.jffs2
    COMMAND fakeroot mkfs.jffs2
    -d ${CONIFG_INSTALL_FWK_DIR}
    -l -p
    -e ${CONFIG_FLASH_BLOCK_SIZE}
    -s ${CONFIG_FLASH_PAGE_SIZE}
    -n
    -o ${CONIFG_INSTALL_IMAGE_DIR}/fwk.jffs2
    COMMAND echo "Make fwk.jffs2 images Successed"
    COMMENT "Make fwk.jffs2 images"
)

add_custom_target(build_mkp_rootfs_fwk.squashfs_ubi
    COMMAND cp ${CONFIG_HOSTTOOLS_DIR}/mkp/ubinize_fwk_squashfs.cfg ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/
    COMMAND sed -i \'s\#PATH\#${CONIFG_INSTALL_IMAGE_DIR}\#g\'
        ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_fwk_squashfs.cfg
    COMMAND fakeroot mksquashfs
        ${CONIFG_INSTALL_FWK_DIR}
        ${CONIFG_INSTALL_IMAGE_DIR}/fwk.squashfs.tmp
        -b ${CONFIG_FLASH_BLOCK_SIZE}
        -noappend -root-owned -comp xz
    COMMAND fakeroot ubinize
        -o ${CONIFG_INSTALL_IMAGE_DIR}/fwk.squashfs
        -m 2KiB -v
        -p ${CONFIG_FLASH_BLOCK_SIZE}
        ${CONFIG_BUILD_DIR}/tools/hosttool/mkp/ubinize_fwk_squashfs.cfg
    COMMAND rm -f ${CONIFG_INSTALL_IMAGE_DIR}/fwk.squashfs.tmp
    COMMAND echo "Make fwk.squashfs_ubi Successed"
    COMMENT "Make fwk.squashfs_ubi images"
)

set(LIST_BUILD_MKP ${CONFIG_ROOTFS_TYPE})
list(TRANSFORM LIST_BUILD_MKP PREPEND build_mkp_rootfs_)
if(LIST_BUILD_MKP)
    add_dependencies(build_mkp_image ${LIST_BUILD_MKP})
endif()

if (${CONFIG_COMPONENT_TEE} AND (NOT ${CONFIG_COMPONENT_ATF}))
    add_custom_target(mkp_add_tee2linux
        DEPENDS build_linux_image
            $<TARGET_NAME_IF_EXISTS:mkp_add_dts2linux>
            $<$<TARGET_EXISTS:build_dts_overlay>:mkp_add_dts_overlay2linux>
        COMMAND cat ${CONIFG_INSTALL_IMAGE_DIR}/tee.bin ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images >
            ${CONIFG_INSTALL_IMAGE_DIR}/hi_fip_origin.bin
        COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_IMAGE_DIR}/hi_fip_origin.bin
            ${CONIFG_INSTALL_IMAGE_DIR}/hi_fip.bin
    )
endif()

add_custom_target(mkp_add_dts2linux
    DEPENDS build_linux_image
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images
    COMMAND ${CMAKE_COMMAND} -E rm -rf ${CONIFG_INSTALL_IMAGE_DIR}/hi_fip.bin
    COMMAND cat ${CONIFG_INSTALL_IMAGE_DIR}/uImage
        ${CONIFG_INSTALL_IMAGE_DIR}/${CONFIG_CHIP_NAME}.dtb >
        ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images
)

add_custom_target(mkp_add_dts_overlay2linux
    DEPENDS build_linux_image mkp_add_dts2linux
    COMMAND cat ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images ${CONIFG_INSTALL_IMAGE_DIR}/dtbo.img >
        ${CONIFG_INSTALL_IMAGE_DIR}/kernel_overlay.images
    COMMAND ${CMAKE_COMMAND} -E copy
        ${CONIFG_INSTALL_IMAGE_DIR}/kernel_overlay.images
        ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images
    COMMAND ${CMAKE_COMMAND} -E copy ${CONIFG_INSTALL_IMAGE_DIR}/kernel.images
        ${CONIFG_INSTALL_IMAGE_DIR}/hi_fip_origin.bin
)

add_custom_target(mkp_dts2linux_uimage
    DEPENDS
        $<TARGET_NAME_IF_EXISTS:build_linux_image>
    # add dts
        $<TARGET_NAME_IF_EXISTS:mkp_add_dts2linux>
    # dts_overlay
        $<$<TARGET_EXISTS:build_dts_overlay>:mkp_add_dts_overlay2linux>
    # add tee
        $<TARGET_NAME_IF_EXISTS:mkp_add_tee2linux>
    COMMENT "add dts(dts_overlay) into uimage"
)

execute_process(COMMAND ${CMAKE_COMMAND} -E
    make_directory ${CMAKE_CURRENT_BINARY_DIR}/pack_image_out
)

set(PROCESS_MKP_HEAD
    ./image_sign_pack/make_image_sign
    ./
    ${CONIFG_INSTALL_IMAGE_DIR}
    ${CONFIG_SOLUTION_DIR}
    ${CONFIG_UBOOT_SIZE_MAX}
    ${CONFIG_CHIP_NAME}
    ${CMAKE_CURRENT_BINARY_DIR}/pack_image_out
    ${CONFIG_PRODUCT_NAME}
    ${CONFIG_BOOT_UNSECBOOT}
    ${CONFIG_IMAGE_HASH_CHECK}
)

set(LIST_CI_RELEASE_CHIP tiangong1 tiangong2 tianhe)
if(CONFIG_RELEASE_VERSION STREQUAL ci AND
    CONFIG_CHIP_NAME IN_LIST LIST_CI_RELEASE_CHIP)

    set(CONFIG_LINUX_BINARY_DIR
        ${CONFIG_BUILD_DIR}/open_source/${CONFIG_OPENSRC_SRC_LINUX}/linux/linux-${CONFIG_OPENSRC_VERSION_LINUX}
    )

    configure_file(${CONFIG_TOOLS_DIR}/tuxera_update.sh
        ${CMAKE_CURRENT_BINARY_DIR}/pack_linux_image/tuxera_update.sh
        COPYONLY
    )
    set(RELEASE_KERNEL_LINUX_DIR ${CONFIG_INSTALL_DIR}/release/images)
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E make_directory ${RELEASE_KERNEL_LINUX_DIR}/linux
    )
    add_custom_target(release_kernel_linux_modules_step
        DEPENDS build_linux_image
        COMMAND ./tuxera_update.sh
            --output-dir ${CONFIG_LINUX_BINARY_DIR}
            --source-dir ${CONFIG_LINUX_BINARY_DIR}
        COMMENT "tuxera_update linux-${CONFIG_OPENSRC_VERSION_LINUX}"
        WORKING_DIRECTORY pack_linux_image
    )

    add_custom_command(TARGET release_kernel_linux_modules_step
        COMMAND ${CMAKE_COMMAND} -E tar -xf
            ${CMAKE_CURRENT_BINARY_DIR}/pack_linux_image/atp_kernel.tar.bz2
        COMMAND ${CMAKE_COMMAND} -E rm -rf
            ${CMAKE_CURRENT_BINARY_DIR}/pack_linux_image/atp_kernel.tar.bz2
        COMMAND rm -rf linux-${CONFIG_OPENSRC_VERSION_LINUX}
        COMMAND mv kernel linux-${CONFIG_OPENSRC_VERSION_LINUX}
        WORKING_DIRECTORY ${RELEASE_KERNEL_LINUX_DIR}/linux
    )

    add_custom_command(TARGET release_kernel_linux_modules_step
        COMMAND find . -name "*.cmd"  | xargs -I{} ${CMAKE_COMMAND} -E rm -f {}
        COMMAND find . -name "*.dwo"  | xargs -I{} ${CMAKE_COMMAND} -E rm -f {}
        COMMAND find . -name "vmlinux" | xargs -I{} ${CMAKE_COMMAND} -E rm -f {}
        COMMENT "delete ${RELEASE_KERNEL_LINUX_DIR}/linux *.cmd&*.dwo"
        WORKING_DIRECTORY ${RELEASE_KERNEL_LINUX_DIR}/linux
    )
endif()

add_custom_target(build_mkp
    DEPENDS
        $<$<TARGET_EXISTS:build_dts>:mkp_dts2linux_uimage>
        # 打包linux rootfs
        build_mkp_image
        # 构建linux uImage
        $<TARGET_NAME_IF_EXISTS:build_linux_image>
        $<TARGET_NAME_IF_EXISTS:release_kernel_linux_modules_step>
        # 用ATF对linux image打包
        $<$<BOOL:${CONFIG_COMPONENT_ATF}>:install_atf>
    # 进行镜像头打包
    COMMAND echo "CONFIG_BUILD_IMAGE_HEAD=${CONFIG_BUILD_IMAGE_HEAD}"
    COMMAND "$<$<BOOL:${CONFIG_BUILD_IMAGE_HEAD}>:${PROCESS_MKP_HEAD}>"
    WORKING_DIRECTORY ${CONFIG_TOOLS_DIR}
    COMMAND_EXPAND_LISTS
    VERBATIM
)

add_custom_command(TARGET build_mkp
    COMMAND [ -f "hi_fip.bin" ] &&
        (${CMAKE_COMMAND} -E copy hi_fip.bin kernel.images && echo \"hi_fip.bin -> kernel.images\")
        || true
    COMMAND [ ! -f "hi_fip.bin" ] &&
        (${CMAKE_COMMAND} -E copy kernel.images hi_fip.bin && echo \"kernel.images -> hi_fip.bin\")
        || true
    COMMENT "recover linux image"
    WORKING_DIRECTORY ${CONIFG_INSTALL_IMAGE_DIR}
)

if (CONFIG_UPGRADE_PACKAGE)
    if (CONFIG_OPENSRC_OPENWRT)
        add_custom_command(TARGET build_mkp
            # 生成升级文件
            COMMAND ${CONFIG_TOOLS_DIR}/hosttool/hi_multi_upg_package/make_wrt_upgrade_package
                ${CONFIG_CHIP_NAME} ${CONFIG_PRODUCT_NAME} ${CMAKE_BUILD_TYPE} ${ROOT_DIR} ${CONFIG_OPENSRC_VERSION_OPENWRT}
        )
    else()
        add_custom_command(TARGET build_mkp
            # 生成升级文件
            COMMAND ${CONFIG_TOOLS_DIR}/hosttool/hi_multi_upg_package/make_upgrade_package
                ${CONFIG_CHIP_NAME} ${CONFIG_PRODUCT_NAME} ${CMAKE_BUILD_TYPE} ${ROOT_DIR}
        )
    endif()
endif()
