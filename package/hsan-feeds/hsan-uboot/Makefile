#
# Copyright (C) 2012 
#

include $(TOPDIR)/rules.mk
#include $(INCLUDE_DIR)/kernel.mk

PKG_NAME:=hsan-uboot
PKG_VERSION:=1.0
PKG_RELEASE:=1.0

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)
PKG_SRC=$(HSAN_TARGET_PATH)/open_source/local/u-boot

include $(INCLUDE_DIR)/package.mk
#include $(INCLUDE_DIR)/cmake.mk
UBOOT_NAME=u-boot-2022.07
UBOOT_TAR=$(UBOOT_NAME).tar.bz2
UBOOT_CONFIGS_DIR=$(HSAN_TARGET_PATH)/hisilicon/boot/bootloader/uboot/configs
CHIP=$(shell echo $(CONFIG_TARGET_SUBTARGET) | sed 's/"//g')
PATCH_TOOL=$(HSAN_TARGET_PATH)/scripts/shell/gen_patch.sh
HI_SRC_INCLUDE=-I$(HSAN_TARGET_PATH)/hisilicon/boot/bootloader/uboot/include\ -I$(HSAN_TARGET_PATH)/hisilicon/basic/include\ -I$(HSAN_TARGET_PATH)/hisilicon/basic/u-boot\ -I$(STAGING_DIR)/usr/include
PREPARE_CONFIG=CONFIG_UBOOT_PROJECT_DIR=$(PKG_BUILD_DIR)/$(UBOOT_NAME) CROSS_COMPILE=$(CONFIG_TOOLCHAIN_ROOT)/bin/arm-mix510-linux- HI_SRC_INCLUDE=$(HI_SRC_INCLUDE)

PLATFORM_SUBDIR:=$(TOPDIR)/target/linux/hisilicon/$(CHIP)
DEVICE_PROFILE:=$(call qstrip,$(CONFIG_TARGET_PROFILE))
DEVICE_UBOOT_DIR:=$(PLATFORM_SUBDIR)/$(subst DEVICE_,,$(DEVICE_PROFILE))
DEVICE_UBOOT_CONFIG:= $(DEVICE_UBOOT_DIR)/$(CHIP)_uboot_defconfig

define Package/hsan-uboot
  SECTION:=hisi uboot
  CATEGORY:=Hisi Proprietary Software
  TITLE:=hsan-uboot
  MAINTAINER:=Duke Wu
  DEPENDS:=+hsan-dts +libopenssl
  PKGARCH:=all
endef

define Package/hw-securec/description
	hsan uboot package.
endef

C_DEFINES = -DCONFIG_PLATFORM_OPENWRT -D_FORTIFY_SOURCE=2 -Dsecurec_EXPORTS
C_INCLUDES = -I$(PKG_BUILD_DIR)/include/
C_FLAGS = -fPIC -fPIC -Os -fstack-protector-strong -mcpu=cortex-a9
TARGET_CFLAGS += $(C_DEFINES) $(C_INCLUDES) $(C_FLAGS)

TARGET_LDFLAGS += -fPIC -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack -shared -Wl,-soname,libsecurec.so

MAKEFLAGS += \
	CFLAGS="$(TARGET_CFLAGS)" \
	LDFLAGS="$(TARGET_LDFLAGS)"

#prebuild_uboot_unzip + prebuild_uboot_patch + prebuild_uboot_config
#TODO:consilder make lib_src_hisi.a into a package, but actually no need.
define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) $(PKG_SRC)/$(UBOOT_TAR) $(PKG_BUILD_DIR)/

	tar -xf $(PKG_BUILD_DIR)/$(UBOOT_TAR) -C $(PKG_BUILD_DIR)/
	$(PATCH_TOOL) $(PKG_SRC) $(PKG_BUILD_DIR) $(UBOOT_NAME)
	
	$(CP) $(DEVICE_UBOOT_CONFIG) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/configs/$(CHIP)_defconfig
	$(CP) $(UBOOT_CONFIGS_DIR)/../arch/arm/$(CHIP)/$(CHIP).h.in $(PKG_BUILD_DIR)/$(UBOOT_NAME)/$(CHIP).h
	$(MAKE) -C $(PKG_BUILD_DIR)/$(UBOOT_NAME) $(CHIP)_defconfig HI_SRC_INCLUDE=$(HI_SRC_INCLUDE)
	
	$(MAKE) -C $(PKG_BUILD_DIR)/$(UBOOT_NAME) prepare $(PREPARE_CONFIG)

	$(CP) $(PKG_SRC)/lib_src_hisi.a $(PKG_BUILD_DIR)/$(UBOOT_NAME)/
	sed -i '/^u-boot-src-hisi/a u-boot-src-hisi +=./lib_src_hisi.a' $(PKG_BUILD_DIR)/$(UBOOT_NAME)/Makefile
	sed -i '/src_hisi\/build\/lib_src_hisi.a/d' $(PKG_BUILD_DIR)/$(UBOOT_NAME)/Makefile

	$(Build/Prepare/Default)
endef

define Build/Compile
	$(MAKE) -C "$(PKG_BUILD_DIR)/$(UBOOT_NAME)" CROSS_COMPILE=$(CONFIG_TOOLCHAIN_ROOT)/bin/arm-mix510-linux- HI_SRC_INCLUDE=$(HI_SRC_INCLUDE) CONFIG_UBOOT_DRV_DIR=$(HSAN_TARGET_PATH)/hisilicon/boot/bootloader CONFIG_UBOOT_PROJECT_DIR=$(PKG_BUILD_DIR)/$(UBOOT_NAME) ARCH=arm
	$(PATCH_TOOL) $(PKG_SRC) $(PKG_BUILD_DIR) $(UBOOT_NAME) "copy"
	$(MAKE) envtools -C "$(PKG_BUILD_DIR)/$(UBOOT_NAME)" CROSS_COMPILE=$(CONFIG_TOOLCHAIN_ROOT)/bin/arm-mix510-linux- HI_SRC_INCLUDE=$(HI_SRC_INCLUDE) CONFIG_UBOOT_DRV_DIR=$(HSAN_TARGET_PATH)/hisilicon/boot/bootloader CONFIG_UBOOT_PROJECT_DIR=$(PKG_BUILD_DIR)/$(UBOOT_NAME) ARCH=arm
	$(MAKE) cross_tools -C "$(PKG_BUILD_DIR)/$(UBOOT_NAME)" CROSS_COMPILE=$(CONFIG_TOOLCHAIN_ROOT)/bin/arm-mix510-linux- HI_SRC_INCLUDE=$(HI_SRC_INCLUDE) CONFIG_UBOOT_DRV_DIR=$(HSAN_TARGET_PATH)/hisilicon/boot/bootloader CONFIG_UBOOT_PROJECT_DIR=$(PKG_BUILD_DIR)/$(UBOOT_NAME) ARCH=arm
endef

define Package/hsan-uboot/install
	$(INSTALL_DIR) $(1)/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/tools/env/fw_printenv $(1)/bin/

	$(INSTALL_DIR) $(1)/etc
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/tools/env/fw_env.config.$(CHIP) $(1)/etc/fw_env.config

	$(INSTALL_DIR) $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/bin
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/tools/env/fw_printenv $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/bin/
	$(INSTALL_DIR) $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/etc
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/tools/env/fw_env.config.$(CHIP) $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/etc/fw_env.config

	$(INSTALL_DIR) $(1)/usr/bin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/tools/dumpimage $(1)/usr/bin
endef

#$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot $(KERNEL_BUILD_DIR)/u-boot
#$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot.elf $(KERNEL_BUILD_DIR)/u-boot.elf
#$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot.bin $(KERNEL_BUILD_DIR)/u-boot.bin
define Build/InstallDev
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot $(BIN_DIR)/u-boot
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot.elf $(BIN_DIR)/u-boot.elf
	$(CP) $(PKG_BUILD_DIR)/$(UBOOT_NAME)/u-boot.bin $(BIN_DIR)/u-boot.bin
	cat $(BIN_DIR)/u-boot.bin $(BIN_DIR)/$(CHIP).dtb > $(BIN_DIR)/hi_uboot_origin.bin
endef

$(eval $(call BuildPackage,hsan-uboot))
