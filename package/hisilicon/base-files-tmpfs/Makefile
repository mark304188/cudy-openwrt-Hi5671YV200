include $(TOPDIR)/rules.mk
include $(INCLUDE_DIR)/kernel.mk
include $(INCLUDE_DIR)/version.mk
include $(INCLUDE_DIR)/feeds.mk

PKG_NAME:=base-files-tmpfs
PKG_FLAGS:=nonshared
PKG_RELEASE:=$(COMMITCOUNT)

PKG_FILE_DEPENDS:=$(PLATFORM_DIR)/ $(GENERIC_PLATFORM_DIR)/base-files-tmpfs/
PKG_BUILD_DEPENDS:=usign/host ucert/host
PKG_LICENSE:=GPL-2.0

PKG_CONFIG_DEPENDS +=

include $(INCLUDE_DIR)/package.mk

ifneq ($(DUMP),1)
  STAMP_CONFIGURED:=$(strip $(STAMP_CONFIGURED))_$(shell echo $(CONFIG_TARGET_INIT_PATH) | $(MKHASH) md5)
  TARGET:=-$(BOARD)
endif

define Build/Prepare

endef

define Build/Compile/Default

endef
Build/Compile = $(Build/Compile/Default)

define Package/base-files-tmpfs
  SECTION:=base
  CATEGORY:=Base tmpfs system
  DEPENDS:=libc ubi-utils
  TITLE:=Base tmpfs filesystem for OpenWrt
  URL:=
  VERSION:=$(PKG_RELEASE)-$(REVISION)
endef

define Package/base-files-tmpfs/description
 This package contains a tmpfs filesystem and system scripts for OpenWrt.
endef

define Package/tmpfs/install
	$(CP) ./files/* $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/

	if [ -d $(GENERIC_PLATFORM_DIR)/base-files-tmpfs/. ]; then \
		$(CP) $(GENERIC_PLATFORM_DIR)/base-files-tmpfs/* $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/; \
	fi

	if [ -d $(PLATFORM_DIR)/base-files-tmpfs/. ]; then \
		$(CP) $(PLATFORM_DIR)/base-files-tmpfs/* $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/; \
	fi
	$(if $(filter-out $(PLATFORM_DIR),$(PLATFORM_SUBDIR)), \
		if [ -d $(PLATFORM_SUBDIR)/base-files-tmpfs/. ]; then \
			$(CP) $(PLATFORM_SUBDIR)/base-files-tmpfs/* $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/; \
		fi; \
	)

	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/var" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/var
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/usr" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/usr
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/tmp" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/tmp
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/sys" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/sys
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/mnt" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/mnt
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/lib
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/etc" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/etc
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/dev" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/dev
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/bin" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/bin
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/home" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/home
	[ -d "$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/proc" ] || mkdir -p $(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR)/proc

  $(call Package/base-files-tmpfs/install-target,$(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR))
endef


ifneq ($(CONFIG_KERNEL_INITRAMFS_SOURCE_DIR),)
define Package/base-files-tmpfs/install
	$(Package/tmpfs/install)
endef
else
define Package/base-files-tmpfs/install
endef
endif


$(eval $(call BuildPackage,base-files-tmpfs))
