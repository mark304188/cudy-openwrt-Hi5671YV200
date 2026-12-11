# SPDX-License-Identifier: GPL-2.0-only
#
# Copyright (C) 2012-2015 OpenWrt.org

include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/image.mk

OUTPUT_DIR := output
MAKE_PACKAGE := ./tools/hosttool/mkp/make_package.sh
ROOTFS_CFG := ./tools/hosttool/mkp/rootfs.cfg
ROOTFS_UID := 0
ROOTFS_GID := 0
GEN_BURN_BIN := 1
INTERIM_BIN_DIR = $(HSAN_TARGET_PATH)/interim_bin/$(CHIP_NAME)_wrt_$(DEVICE_MODEL)_$(patsubst "%",%,$(CONFIG_BUILD_TYPE))/output/$(CHIP_NAME)_wrt_$(DEVICE_MODEL)_$(patsubst "%",%,$(CONFIG_BUILD_TYPE))/images
OPENSRC_VERSION_OPENWRT := 22.03.06
LIB_FILES := libc.so ld-musl-arm.so.1 libstdc++.so libstdc++.so.6 \
             libstdc++.so.6.0.28 libgcc_s.so libgcc_s.so.1 \
             libatomic.so libatomic.so.1 libatomic.so.1.2.0 \
             libgomp.so libgomp.so.1 libgomp.so.1.0.0
BUILD_DATE:=$(shell cat $(TARGET_DIR)/etc/rom_version)
# for uboot packing
UBOOT_BINARY:=hi_uboot.bin
OEM_UBOOT_BINARY:=oem-hi_uboot.bin
OEM_UBOOT_TMP_BINARY:=oem-tmp-hi_uboot.bin
OEM_UBOOT_VERSION:=00000005
OEM_UBOOT_STRING:="OEM_BOOT"
OEM_UBOOT_VERSION_FILE:="oem-uboot-version"
# UBOOT_MAX_SIZE要求1K对齐，建议赋值为FIP_SIZE（128K对齐）减去1K。需同步修改：
# 1. FIP_SIZE，影响升级文件大小；
# 2. 设备端升级相关脚本，包括：hsan.sh、platform.sh等。
UBOOT_MAX_SIZE:=523264

# default all platform image(fit) build
define Device/Default
	PROFILES = Default
	KERNEL_NAME := uImage
	KERNEL = kernel-bin | lzma
	FILESYSTEMS := squashfs
	IMAGES :=
	IMAGE/sysupgrade.bin := append-kernel | pad-to 128k | append-rootfs | \
	pad-rootfs | append-metadata
endef

define Build/output_prepare
	@echo "========= Prepare output dir ========="
	rm -rf $(OUTPUT_DIR)
	mkdir $(OUTPUT_DIR)
	mkdir -p $(OUTPUT_DIR)/pack_image_out
	cp -rf $(INTERIM_BIN_DIR)/*.bin $(OUTPUT_DIR)/
	cp -rf $(BIN_DIR)/hi_uboot_origin.bin $(OUTPUT_DIR)/
	cp -rf $(BIN_DIR)/$(CHIP_NAME).dtb $(OUTPUT_DIR)/
endef

define Build/rootfs_prepare
	$(Build/output_prepare)
	@echo "========= Prepare $(TARGET_ROOTFS_DIR)/rootfs ========="
	rm -rf $(TARGET_ROOTFS_DIR)/rootfs
	$(foreach lib,$(LIB_FILES),\
        cp -drf $(CONFIG_TOOLCHAIN_RT_LIB_PATH)/$(lib) $(TARGET_DIR)/lib/;)
	cp -drf $(TARGET_DIR) $(TARGET_ROOTFS_DIR)/rootfs
endef

define Build/touch_hi_version
	@echo "========= Touch hi_version ========="
	rm -rf $(HI_VERSION)
	touch $(HI_VERSION)
	@echo "chip name          :$(CHIP_NAME)_$(CHIP_VERSION)" >> $(HI_VERSION)
	@echo "product name       :wrt_$(DEVICE_MODEL)" >> $(HI_VERSION)
	@echo "glb version type   :$(BUILD_VERSION)" >> $(HI_VERSION)
	@echo "boot version type  :$(BOOT_VER_TYPE)" >> $(HI_VERSION)
	@echo "sdk version type   :$(BUILD_VERSION)" >> $(HI_VERSION)
	@echo "kernel version type:$(BUILD_VERSION)" >> $(HI_VERSION)
	@echo "hgw version type   :$(BUILD_VERSION)" >> $(HI_VERSION)
	@echo "product  version   :$(PRODUCT_VERSION)" >> $(HI_VERSION)
	@echo "flash type         :$(FLASH_TYPE)" >> $(HI_VERSION)
	@echo "release time       :$(COMPILE_TIME)" >> $(HI_VERSION)
	cat $(HI_VERSION)
endef

define Build/mkp_rootfs_squashfs_ubi
	@echo "========= Make rootfs.ro.img ========="
	@echo "==> Prepare config file"
	cp ./tools/hosttool/mkp/ubinize_rootfs_squashfs.cfg $(OUTPUT_DIR)/
	sed -i "s#PATH#$(OUTPUT_DIR)#g" $(OUTPUT_DIR)/ubinize_rootfs_squashfs.cfg
	@echo "==> Generate rootfs.squashfs.tmp"
	$(FAKEROOT) $(MAKE_PACKAGE) \
		$(TARGET_ROOTFS_DIR) \
		$(ROOTFS_CFG) \
		mksquashfs \
		$(TARGET_ROOTFS_DIR)/rootfs \
		$(OUTPUT_DIR)/rootfs.squashfs.tmp \
		-b $(shell echo $$(($(BLOCKSIZE:%k=%*1024)))) \
		-noappend \
		-root-owned \
		-comp xz \
		-force-uid $(ROOTFS_UID) \
		-force-gid $(ROOTFS_GID)
	@echo "==> Generate rootfs.ro.img"
	$(FAKEROOT) ubinize \
		-o $(OUTPUT_DIR)/rootfs.ro.img \
		-m $(shell expr $(PAGESIZE) / 1024)KiB \
		-v \
		-p $(shell echo $$(($(BLOCKSIZE:%k=%*1024)))) \
		$(OUTPUT_DIR)/ubinize_rootfs_squashfs.cfg
	@echo "==> Generate middlewares"
	mkdir -p $(OUTPUT_DIR)/middleware
	cp -drf $(OUTPUT_DIR)/rootfs.ro.img $(OUTPUT_DIR)/middleware/rootfs.ro.tmp.0
	cp -drf $(OUTPUT_DIR)/rootfs.squashfs.tmp $(OUTPUT_DIR)/middleware/rootfs.ro.tmp.1
	rm -f $(OUTPUT_DIR)/rootfs.squashfs.tmp
	#@echo "==> Get target rootfs.ro.img"
	#cp -rf $(OUTPUT_DIR)/rootfs.ro.img $@
endef

define Build/linux_uImage
	@echo "========= Make uImage ========="
	#cp -rf $(LINUX_DIR)/arch/arm/boot/uImage $(BIN_DIR)/
	cp -rf $(LINUX_DIR)/arch/arm/boot/uImage $(OUTPUT_DIR)/uImage
	$(install/sdkrootfs)
endef

define Build/mkp_add_dts2linux
	@echo "========= Make kernel.images ========="
	rm -rf $(OUTPUT_DIR)/kernel.images
	rm -rf $(OUTPUT_DIR)/hi_fip.bin
	cat $(OUTPUT_DIR)/uImage $(OUTPUT_DIR)/$(CHIP_NAME).dtb > $(OUTPUT_DIR)/kernel.images
	#cp -rf $(OUTPUT_DIR)/kernel.images $@
endef

define Build/mkp_add_dts_overlay2linux
	@echo "========= Make kernel.images(overlay) ========="
	cat $(OUTPUT_DIR)/kernel.images $(BIN_DIR)/dtbo.img > $(OUTPUT_DIR)/kernel_overlay.images
	cp -rf $(OUTPUT_DIR)/kernel_overlay.images $(OUTPUT_DIR)/kernel.images
	cp -rf $(OUTPUT_DIR)/kernel.images $(OUTPUT_DIR)/hi_fip_origin.bin
endef

define Build/make_image_sign
	@echo "========= make_image_sign ========="
	./tools/image_sign_pack/make_image_sign \
		./tools \
		../../$(OUTPUT_DIR) \
		solution \
		$(UBOOT_SIZE_MAX) \
		$(CHIP_NAME) \
		../../$(OUTPUT_DIR)/pack_image_out \
		wrt_$(DEVICE_MODEL) \
		$(BOOT_UNSECBOOT) \
		$(IMAGE_HASH_CHECK)
	@if [ -f $(OUTPUT_DIR)/hi_fip.bin ]; then \
		cp -rf $(OUTPUT_DIR)/hi_fip.bin $(OUTPUT_DIR)/kernel.images; \
	else \
		cp -rf $(OUTPUT_DIR)/kernel.images $(OUTPUT_DIR)/hi_fip.bin; \
	fi
endef

define AppendFiles
	if [ `stat -c%s "$(1)"` -gt $(2) ]; then \
		echo "Warning: $(1) is too big"; \
	else \
		( dd if=$(1) bs=$(2) conv=sync) > $(3); \
	fi
endef

define CatFiles
	if [ `stat -c%s "$(1)"` -gt $(2) ]; then \
		echo "Warning: $(1) is too big"; \
	else if [ `stat -c%s $(3)` -gt $(4) ]; then \
		echo "Warning: $(3) is too big"; \
	else \
		( dd if=$(1) bs=$(2) conv=sync; dd if=$(3) ) > $(5); \
	fi; fi
endef

define OemBootVersion
	echo "$(OEM_UBOOT_STRING) $(OEM_UBOOT_VERSION)" >$1
endef

define OemBootBin
	$(eval UBOOT_MAX_SIZE:=$(1))
	$(call AppendFiles,$(OUTPUT_DIR)/$(UBOOT_BINARY),$(UBOOT_MAX_SIZE),$(OUTPUT_DIR)/$(OEM_UBOOT_TMP_BINARY))
	$(call OemBootVersion,$(OUTPUT_DIR)/$(OEM_UBOOT_VERSION_FILE))
	$(call CatFiles,$(OUTPUT_DIR)/$(OEM_UBOOT_TMP_BINARY),$(UBOOT_MAX_SIZE),$(OUTPUT_DIR)/$(OEM_UBOOT_VERSION_FILE),64,$(OUTPUT_DIR)/$(OEM_UBOOT_BINARY))
endef

define Build/append_uboot_oem_boot
	@echo "========= append_uboot_oem_boot ========="
	$(call OemBootBin,$(UBOOT_MAX_SIZE))
	mv $(OUTPUT_DIR)/$(UBOOT_BINARY) $(OUTPUT_DIR)/$(UBOOT_BINARY).bak
	mv $(OUTPUT_DIR)/$(OEM_UBOOT_BINARY) $(OUTPUT_DIR)/$(UBOOT_BINARY)
endef

define Build/build_mkp
	@echo "========= Build mkp ========="
	mkdir -p $(BIN_DIR)/../$(DEVICE_NAME)
	./tools/hosttool/hi_multi_upg_package/make_wrt_upgrade_package \
		$(CHIP_NAME) \
		wrt_$(DEVICE_MODEL) \
		$(patsubst "%",%,$(CONFIG_BUILD_TYPE)) \
		. \
		$(OPENSRC_VERSION_OPENWRT)
	cp -rf $(OUTPUT_DIR)/upgrade_pkg/*sysupgrade.bin $(BIN_DIR)/$(notdir $@)
	@if [ "$(GEN_BURN_BIN)" = "1" ]; then \
		echo "Generating burn images (GEN_BURN_BIN=1)"; \
		./tools/hosttool/hi_makeimage/mkp \
			. \
			$(CHIP_NAME) \
			$(DEVICE_MODEL) \
			$(patsubst "%",%,$(CONFIG_BUILD_TYPE)) \
			$(shell expr $(subst k,,$(BLOCKSIZE)) \* 1024 / $(PAGESIZE)) \
			$(PAGESIZE) \
			$(OOBSIZE) \
			$(ECCBITS); \
		cp -rf $(OUTPUT_DIR)/factory_bin/partition.csv $(BIN_DIR)/../$(DEVICE_NAME)/$(DEVICE_NAME)-$(BUILD_DATE)-partition.csv; \
		cp -rf $(OUTPUT_DIR)/factory.ecc.oob.bin $(BIN_DIR)/../$(DEVICE_NAME)/$(DEVICE_NAME)-$(BUILD_DATE)-factory.bin; \
		if [ "$(CHIP_NAME)" != "luofu" ]; then \
			cp -rf $(OUTPUT_DIR)/factory.ecc.oob.reverse.bin $(BIN_DIR)/../$(DEVICE_NAME)/$(DEVICE_NAME)-$(BUILD_DATE)-factory.bin; \
		fi; \
		mv ECC_checksum.txt partition.info $(OUTPUT_DIR)/; \
	fi
endef

define append-metadata
	$(if $(SUPPORTED_DEVICES),-echo $(call metadata_json,$(SUPPORTED_DEVICES)) | fwtool -I - $(1))
endef

define Build/make_fit_kernel_rootfs
	@echo "========= make_fit_kernel_rootfs ========="
	$(CP) $(PLATFORM_SUBDIR)/$(DEVICE_NAME)/sysupgrade-ubi.its $(BIN_DIR)/
	PATH=$(LINUX_DIR)/scripts/dtc:$(PATH) mkimage -f $(BIN_DIR)/sysupgrade-ubi.its $(BIN_DIR)/$(DEVICE_NAME)-squashfs-sysupgrade.bin
	$(call append-metadata,$(BIN_DIR)/$(DEVICE_NAME)-squashfs-sysupgrade.bin)
endef


include $(SUBTARGET).mk

$(eval $(call BuildImage))
