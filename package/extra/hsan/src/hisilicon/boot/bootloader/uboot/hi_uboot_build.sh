#!/bin/bash
# hi_esbc.sh
# Copyright Huawei Technologies Co., Ltd. 2021-2021. All rights reserved.

set -e

#
# Make
#

if [ $# = 1 ] && [ "$1" = "clean" ]
then
	rm -rf $HI_VERSION_DIR/../src_hisi/build
else
	mkdir -p $HI_VERSION_DIR/../src_hisi/build
	cd $HI_VERSION_DIR/../src_hisi/build

	params="${params} -DCROSS_COMPILE_DIR_PREFIX=${HI_CROSS_COMPILE_DIR_PREFIX}"

	params="${params} -DPLAT_KERNEL_ARCH=${PLAT_KERNEL_ARCH}"
	params="${params} -DCROSS_COMPILE_DIR=${HI_CROSS_COMPILE_DIR}"
	params="${params} -DCONFIG_CHIP_NAME=${HI_PRODUCT_CHIP_NAME}"
	params="${params} -DUBOOT_VERSION_DIR=${HI_VERSION_DIR}"
	params="${params} -DCONFIG_UBOOT_BOOT_TAGS=${HI_BUILD_UBOOT_DRIVERS_BOOT_TAGS}"
	params="${params} -DCONFIG_UBOOT_CLK=${HI_BUILD_UBOOT_DRIVERS_CLK}"
	params="${params} -DCONFIG_UBOOT_USB=${HI_BUILD_UBOOT_DRIVERS_USB}"
	params="${params} -DCONFIG_UBOOT_CRG=${HI_BUILD_UBOOT_DRIVERS_CRG}"
	params="${params} -DCONFIG_UBOOT_FASTBOOT=${HI_BUILD_UBOOT_DRIVERS_FASTBOOT}"
	params="${params} -DCONFIG_UBOOT_FLASH=${HI_BUILD_UBOOT_DRIVERS_FLASH}"
	params="${params} -DCONFIG_UBOOT_GET_RSTINFO=${HI_BUILD_UBOOT_DRIVERS_GETRSTINFO}"
	params="${params} -DCONFIG_UBOOT_IRQ=${HI_BUILD_UBOOT_DRIVERS_IRQ}"
	params="${params} -DCONFIG_UBOOT_LSW_PSA=${HI_BUILD_UBOOT_DRIVERS_LSW_PSA}"
	params="${params} -DCONFIG_UBOOT_LSW_PFE=${HI_BUILD_UBOOT_DRIVERS_LSW_PFE}"
	params="${params} -DCONFIG_UBOOT_LSW_DP=${HI_BUILD_UBOOT_DRIVERS_LSW_DP}"
	params="${params} -DCONFIG_UBOOT_NET=${HI_BUILD_UBOOT_DRIVERS_NET}"
	params="${params} -DCONFIG_UBOOT_NET_PCU=${HI_BUILD_UBOOT_DRIVERS_NET_PCU}"
	params="${params} -DCONFIG_UBOOT_NET_PIE=${HI_BUILD_UBOOT_DRIVERS_NET_PIE}"
	params="${params} -DCONFIG_UBOOT_QSPI=${HI_BUILD_UBOOT_DRIVERS_QSPI}"
	params="${params} -DCONFIG_UBOOT_RESET=${HI_BUILD_UBOOT_DRIVERS_RESET}"
	params="${params} -DCONFIG_UBOOT_TIMER=${HI_BUILD_UBOOT_DRIVERS_TIMER}"
	params="${params} -DCONFIG_UBOOT_TRNG=${HI_BUILD_UBOOT_DRIVERS_TRNG}"
	params="${params} -DCONFIG_UBOOT_WDT=${HI_BUILD_UBOOT_DRIVERS_WDT}"
	params="${params} -DCONFIG_UBOOT_MULTIUPG=${HI_BUILD_UBOOT_DRIVERS_MULTIUPG}"
	params="${params} -DSOLUTION_UBOOT_MMC=${HI_BUILD_SOLUTION_UBOOT_MMC}"
	params="${params} -DSOLUTION_UBOOT_QSPI=${HI_BUILD_SOLUTION_UBOOT_QSPI}"
	params="${params} -DSOLUTION_UBOOT_UPGRATE=${HI_BUILD_SOLUTION_UBOOT_UPGRATE}"
	params="${params} -DSOLUTION_UBOOT_FLASH_WP=${HI_BUILD_SOLUTION_UBOOT_FLASH_WP}"
	params="${params} -DSOLUTION_UBOOT_OCRAM=${HI_BUILD_SOLUTION_UBOOT_OCRAM}"
	params="${params} -DCONFIG_BOOT_UNSECBOOT=${HI_UBOOT_UNSECBOOT}"
	params="${params} -DUBOOT_VER_TYPE=${HI_PRODUCT_VER_TYPE}"
	params="${params} -DPLAT_TEE=${HI_BUILD_PLAT_TEE}"

	cmake ../ ${params}
	make
	make lib_src_cpoy
	make lib_src_hisi

fi
