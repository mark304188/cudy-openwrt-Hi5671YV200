#===============================================================================
# @brief    cmake global variable
# Copyright (c) CompanyNameMagicTag 2022-2022. All rights reserved.
#===============================================================================

set(CONFIG_IDENTITY ${CONFIG_CHIP_NAME}_${CONFIG_PRODUCT_NAME}_${CMAKE_BUILD_TYPE})
# source path #
set(CONFIG_CODE_SIZE_TXT "${ROOT_DIR}/tmp/${CONFIG_IDENTITY}/${CONFIG_CHIP_NAME}_${CONFIG_PRODUCT_NAME}_bin.txt")
set(CONFIG_BUILD_DIR "${ROOT_DIR}/tmp/${CONFIG_IDENTITY}")
set(CONFIG_CMAKE_DIR "${ROOT_DIR}/scripts/cmake")
set(CONFIG_SHELL_DIR "${ROOT_DIR}/scripts/shell")
set(CONFIG_PYTHON_DIR "${ROOT_DIR}/scripts/python")

set(CONFIG_CHIP_DIR "${ROOT_DIR}/chip/${CONFIG_CHIP_NAME}")
set(CONFIG_DTS_DIR "${ROOT_DIR}/chip/${CONFIG_CHIP_NAME}/dts")
set(CONFIG_PRE_IMAGE_DIR "${CONFIG_CHIP_DIR}/product_${CONFIG_PRODUCT_NAME}/images")
set(CONFIG_PRE_OPENSRC_IMAGE_DIR "${CONFIG_PRE_IMAGE_DIR}/open_source")

set(CONFIG_APP_DIR "${ROOT_DIR}/solution/os/linux/userapp")
set(CONFIG_ROOTFS_DIR "${ROOT_DIR}/solution/rootfs")
set(CONFIG_VENDORS_DIR "${ROOT_DIR}/vendors")
set(CONFIG_TOOLS_DIR "${ROOT_DIR}/tools")
set(CONFIG_LLT_DIR "${ROOT_DIR}/llt")
set(CONFIG_UT_DIR "${ROOT_DIR}/llt/ut")
set(CONFIG_FUZZ_DIR "${ROOT_DIR}/llt/fuzz")
set(CONFIG_HOSTTOOLS_DIR "${ROOT_DIR}/tools/hosttool")
set(CONFIG_CROSSTOOLS_DIR "${PROJECT_BINARY_DIR}/tools/cross_toolchain")
set(CONFIG_OPENSRC_DIR "${ROOT_DIR}/open_source")
set(CONFIG_OPENSRC_INCLUDE_DIR "${CONFIG_BUILD_DIR}/open_source/rootfs/include")
set(CONFIG_OPENSRC_PUB_ROOTFS_DIR "${CONFIG_BUILD_DIR}/open_source/rootfs")
set(CONFIG_BASIC_DIR "${ROOT_DIR}/hisilicon/basic")
set(CONFIG_SOLUTION_DIR "${ROOT_DIR}/solution")
set(CONFIG_GATEWAY_DIR "${ROOT_DIR}/gateway")
set(CONFIG_HISILICON_PUBLIC_DIR "${ROOT_DIR}/hisilicon/public")
set(CONFIG_LINUX_DRV_DIR "${ROOT_DIR}/hisilicon/linux/drivers")
set(CONFIG_LINUX_SRV_DIR "${ROOT_DIR}/hisilicon/linux/service")

set(CONFIG_UBOOT_DIR "${ROOT_DIR}/open_source/local/u-boot")
set(CONFIG_UBOOT_DRV_DIR "${ROOT_DIR}/hisilicon/boot/bootloader")

set(CONFIG_ATF_DIR "${ROOT_DIR}/open_source/local/atf")
set(CONFIG_ATF_DRV_DIR "${ROOT_DIR}/hisilicon/atf")

set(CONFIG_OPTEE_DIR "${ROOT_DIR}/open_source/local/tee")
set(CONFIG_OPTEE_DRV_DIR "${ROOT_DIR}/hisilicon/teeos/drivers")
set(CONFIG_OPTEE_SRV_DIR "${ROOT_DIR}/hisilicon/teeos/service")
set(CONFIG_ITRUSTEE_DRV_DIR "${ROOT_DIR}/hisilicon/itrustee/drivers")
set(CONFIG_ITRUSTEE_SRV_DIR "${ROOT_DIR}/hisilicon/itrustee/service")

set(CONFIG_LITEOS_DIR "${ROOT_DIR}/platform/local/liteos")
set(CONFIG_SOLUTION_OS_LITEOS_DIR "${ROOT_DIR}/solution/os/liteos")
set(CONFIG_LITEOS_DRV_DIR "${ROOT_DIR}/hisilicon/liteos/drivers")
set(CONFIG_LITEOS_SRV_DIR "${ROOT_DIR}/hisilicon/liteos/service")

set(CONFIG_INTERNAL_BIN_DIR "${ROOT_DIR}/interim_bin")
set(CONFIG_HARMONY_L0_DIR "${ROOT_DIR}/platform/local/harmony")
set(CONFIG_AUDIO_DIR "${ROOT_DIR}/platform/local/audio")
set(CONFIG_HISAP_DIR "${ROOT_DIR}/platform/local/hisap")

set(CONFIG_RAW_OS_DIR "${ROOT_DIR}/platform/local/raw_os")
set(CONFIG_RAW_OS_DRV_DIR "${ROOT_DIR}/hisilicon/raw/drivers")

set(CONFIG_HW_SECUREC_LIBRARY_DIR "${ROOT_DIR}/platform/local/Huawei_Secure_C_Library")
set(CONFIG_HW_HICFBB_DIR "${ROOT_DIR}/platform/center/hicfbb")

set(CONFIG_INSTALL_DIR "${ROOT_DIR}/output/${CONFIG_IDENTITY}")
set(CONFIG_ROOTFS_KO_DIR "rootfs/lib/hisilicon/ko")
set(CONFIG_ROOTFS_LIB_DIR "rootfs/lib")
set(CONFIG_ROOTFS_BIN_DIR "rootfs/usr/bin")
set(CONFIG_ROOTFS_IMAGE_DIR "rootfs/images")
set(CONFIG_ROOTFS_FRM_DIR "rootfs/lib/hisilicon/image")
set(CONFIG_RELEASE_DIR "${CONFIG_INSTALL_DIR}/release")

# install path #
set(CONFIG_INSTALL_IMAGE_DIR "${CONFIG_INSTALL_DIR}/images")
set(CONFIG_INSTALL_ROOTFS_DIR "${CONFIG_INSTALL_DIR}/rootfs")
set(CONFIG_INSTALL_OVERLAY_DIR "${CONFIG_INSTALL_DIR}/overlay")
set(CONFIG_INSTALL_TMPFS_DIR "${CONFIG_INSTALL_DIR}/tmpfs")
set(CONFIG_INSTALL_FWK_DIR "${CONFIG_INSTALL_DIR}/fwk")
set(CONFIG_INSTALL_OBJDUMP_DIR "${CONFIG_INSTALL_DIR}/objdump")
set(CONFIG_INSTALL_MIDDLEWARE_DIR "${CONFIG_INSTALL_DIR}/middleware")
set(CONFIG_INSTALL_STATISTICS_DIR "${CONFIG_INSTALL_DIR}/statistics")

set(CONFIG_INSTALL_TMPFS_USR_KO_DIR "${CONFIG_INSTALL_TMPFS_DIR}/lib/hisilicon/ko")
set(CONFIG_INSTALL_ROOTFS_USR_KO_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/lib/hisilicon/ko")
set(CONFIG_INSTALL_OVERLAY_USR_KO_DIR "${CONFIG_INSTALL_OVERLAY_DIR}/lib/hisilicon/ko")
set(CONFIG_INSTALL_ROOTFS_KERNEL_KO_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/lib/modules")
set(CONFIG_INSTALL_ROOTFS_SO_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/usr/lib")
set(CONFIG_INSTALL_ROOTFS_BIN_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/bin")
set(CONFIG_INSTALL_ROOTFS_SBIN_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/sbin")
set(CONFIG_INSTALL_ROOTFS_USR_BIN_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/usr/bin")
set(CONFIG_INSTALL_ROOTFS_USR_SBIN_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/usr/sbin")
set(CONFIG_INSTALL_ROOTFS_FRM_DIR "${CONFIG_INSTALL_ROOTFS_DIR}/lib/firmware")

# Delete after correction
# install path #
set(CONIFG_INSTALL_IMAGE_DIR "${CONFIG_INSTALL_DIR}/images")
set(CONIFG_INSTALL_ROOTFS_DIR "${CONFIG_INSTALL_DIR}/rootfs")
set(CONIFG_INSTALL_OVERLAY_DIR "${CONFIG_INSTALL_DIR}/overlay")
set(CONIFG_INSTALL_TMPFS_DIR "${CONFIG_INSTALL_DIR}/tmpfs")
set(CONIFG_INSTALL_FWK_DIR "${CONFIG_INSTALL_DIR}/fwk")
set(CONIFG_INSTALL_OBJDUMP_DIR "${CONFIG_INSTALL_DIR}/objdump")
set(CONIFG_INSTALL_MIDDLEWARE_DIR "${CONFIG_INSTALL_DIR}/middleware")

set(CONIFG_INSTALL_TMPFS_USR_KO_DIR "${CONIFG_INSTALL_TMPFS_DIR}/lib/hisilicon/ko")
set(CONIFG_INSTALL_ROOTFS_USR_KO_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/lib/hisilicon/ko")
set(CONIFG_INSTALL_OVERLAY_USR_KO_DIR "${CONIFG_INSTALL_OVERLAY_DIR}/lib/hisilicon/ko")
set(CONIFG_INSTALL_ROOTFS_KERNEL_KO_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/lib/modules")
set(CONIFG_INSTALL_ROOTFS_SO_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/usr/lib")
set(CONIFG_INSTALL_ROOTFS_BIN_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/bin")
set(CONIFG_INSTALL_ROOTFS_SBIN_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/sbin")
set(CONIFG_INSTALL_ROOTFS_USR_BIN_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/usr/bin")
set(CONIFG_INSTALL_ROOTFS_USR_SBIN_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/usr/sbin")
set(CONIFG_INSTALL_ROOTFS_FRM_DIR "${CONIFG_INSTALL_ROOTFS_DIR}/lib/firmware")

# llt
set(CONIFG_LLT_UT_DIR "${ROOT_DIR}/llt/ut")
set(CONIFG_LLT_UT_BUILD_DIR "${CONFIG_BUILD_DIR}/llt/ut")
set(CONIFG_LLT_DTFUZZ_DIR "${ROOT_DIR}/llt/dtfuzz")
