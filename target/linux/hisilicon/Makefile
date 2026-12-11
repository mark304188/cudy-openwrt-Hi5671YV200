# SPDX-License-Identifier: GPL-2.0-only

include $(TOPDIR)/rules.mk

ARCH:=arm
BOARD:=hisilicon
BOARDNAME:=Hisilicon Router/Gateway
FEATURES:=squashfs nand pci pcie gpio pwm
CPU_TYPE:=cortex-a9
SUBTARGETS:=luofu emei

KERNEL_PATCHVER=5.10

include $(INCLUDE_DIR)/target.mk

SDK_DIR:=$(TOPDIR)/target/linux/hisilicon/sdk_src

KERNEL_MAKE_FLAGS+=LOADADDR="$(CONFIG_LINUX_TEXT_OFFSET)"

define Kernel/Configure/Default
	$(warning "++++++++++++++++++Kernel/Configure/Default++++++++++++++++++++")
	rm -f $(LINUX_DIR)/localversion	
	$(LINUX_CONF_CMD) > $(LINUX_DIR)/.config.target
	awk '/^(#[[:space:]]+)?CONFIG_KERNEL/{sub("CONFIG_KERNEL_","CONFIG_");print}' $(TOPDIR)/.config >> $(LINUX_DIR)/.config.target
	echo "# CONFIG_KALLSYMS_EXTRA_PASS is not set" >> $(LINUX_DIR)/.config.target
	$(SCRIPT_DIR)/package-metadata.pl kconfig $(TMP_DIR)/.packageinfo $(TOPDIR)/.config $(KERNEL_PATCHVER) > $(LINUX_DIR)/.config.override
	$(SCRIPT_DIR)/kconfig.pl 'm+' '+' $(LINUX_DIR)/.config.target /dev/null $(LINUX_DIR)/.config.override > $(LINUX_DIR)/.config.set
	$(_SINGLE) [ "$(CONFIG_BUILD_TYPE)" = "debug" ] && { \
		$(LINUX_DIR)/scripts/config --file $(LINUX_DIR)/.config.set -e CGROUP_DEBUG; \
		$(LINUX_DIR)/scripts/config --file $(LINUX_DIR)/.config.set -e DEBUG_ATOMIC_SLEEP; \
		$(LINUX_DIR)/scripts/config --file $(LINUX_DIR)/.config.set -e KERNEL_NOCFI_NONE; \
	} || true
	rm -rf $(KERNEL_BUILD_DIR)/modules
	cmp -s $(LINUX_DIR)/.config.set $(LINUX_DIR)/.config.prev || { \
		cp $(LINUX_DIR)/.config.set $(LINUX_DIR)/.config; \
		cp $(LINUX_DIR)/.config.set $(LINUX_DIR)/.config.prev; \
	}
	$(_SINGLE) [ -d $(LINUX_DIR)/user_headers ] || $(KERNEL_MAKE) INSTALL_HDR_PATH=$(LINUX_DIR)/user_headers headers_install
	grep '=[ym]' $(LINUX_DIR)/.config.set | LC_ALL=C sort | $(MKHASH) md5 > $(LINUX_DIR)/.vermagic
endef

define Kernel/Pre/Configure
	[ -n $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR) ] && { \
		mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR); \
	}
endef

define Kernel/Configure
	$(call Kernel/Pre/Configure)
	$(call Kernel/Configure/Default)
endef

define Kernel/install/tmpfs
	$(warning "++++++++++++++++++Kernel/install/tmpfs++++++++++++++++++++")
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib/modules/$(LINUX_UNAME_VERSION)" ] || \
		mkdir -p "$(TARGET_ROOTFS_DIR)/tmpfs/lib/modules/$(LINUX_UNAME_VERSION)"
	find $(LINUX_DIR) -name "ubi*.ko" | xargs -I{} cp {} $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib/modules/$(LINUX_UNAME_VERSION)
	find $(LINUX_DIR) -name "wdt*.ko" | xargs -I{} cp {} $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib/modules/$(LINUX_UNAME_VERSION)
	$(TARGET_CROSS)strip --strip-unneeded $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib/modules/$(LINUX_UNAME_VERSION)/*.ko
	cp -drf $(CONFIG_TOOLCHAIN_RT_LIB_PATH)/{libc.so,ld-musl-arm.so.1} $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib
endef

define Kernel/CompileImage
	rm -rf $(LINUX_DIR)/usr/initramfs_data.cpio
	mkdir -p $(TARGET_DIR)/lib/modules/$(LINUX_UNAME_VERSION)
	find $(LINUX_DIR) -name "*.ko" |xargs -I{} cp {} $(TARGET_DIR)/lib/modules/$(LINUX_UNAME_VERSION)
	find $(TARGET_DIR)/lib/modules/$(LINUX_UNAME_VERSION) -name "*.ko" | xargs $(TARGET_CROSS)strip --strip-unneeded
ifneq ($(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR),)
	$(Kernel/install/tmpfs)
endif
	$(call Kernel/CompileImage/Default)
endef

define Target/Description
	Build firmware images for hisilicon chips
endef

DEFAULT_PACKAGES := $(filter-out libustream-wolfssl,$(DEFAULT_PACKAGES))
DEFAULT_PACKAGES += kmod-leds-gpio kmod-gpio-button-hotplug base-files-tmpfs

KERNELNAME:=uImage

$(eval $(call BuildTarget))

.PHONY: _clean
_clean: FORCE
	$(warning "++++++++++++++++++hisilicon/clean++++++++++++++++++++")
	rm -rf $(SDK_DIR)/open_source/local/linux/linux-$(LINUX_UNAME_VERSION) \
	$(SDK_DIR)/output $(SDK_DIR)/tmp

.PHONY: prepare
prepare:
