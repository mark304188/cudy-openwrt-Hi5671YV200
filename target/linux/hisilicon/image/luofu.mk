
define Device/ax3000
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000
	BOARD_NAME := ax3000
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := uImage
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	IMAGE/uImage := linux_uImage
endef

TARGET_DEVICES += ax3000

#define Device/ax3000_lite
define Device/R116
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R116

define Device/R118
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R118

define Device/R130
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R130

define Device/R131
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R131

define Device/R147
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R147

define Device/R148
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R148

define Device/R156
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := ax3000_lite
	BOARD_NAME := ax3000_lite
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := sysupgrade.bin
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	OOBSIZE := 64
	ECCBITS := 4
	UBOOT_SIZE_MAX := 1048576
	FIP_SIZE := 524288
	FLASH_TYPE := nand
	HI_VERSION := $(TARGET_ROOTFS_DIR)/rootfs/etc/hi_version
	IMAGE/sysupgrade.bin := rootfs_prepare | touch_hi_version | mkp_rootfs_squashfs_ubi | linux_uImage | mkp_add_dts2linux | mkp_add_dts_overlay2linux | make_image_sign | append_uboot_oem_boot | build_mkp | make_fit_kernel_rootfs
endef

TARGET_DEVICES += R156

CHIP_NAME := luofu
CHIP_VERSION := V200
BUILD_VERSION := $(if $(CONFIG_BUILD_TYPE),$(CONFIG_BUILD_TYPE),"unknown")
BOOT_VER_TYPE := debug
PRODUCT_VERSION := "ChenTang_1.2.16.linux0"
COMPILE_TIME = $(shell date "+%Y-%m-%d %H:%M:%S")
BOOT_UNSECBOOT := ON
IMAGE_HASH_CHECK :=
