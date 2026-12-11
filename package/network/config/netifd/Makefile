include $(TOPDIR)/rules.mk

PKG_NAME:=netifd
PKG_RELEASE:=1

PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL=$(PROJECT_GIT)/project/netifd.git
PKG_SOURCE_DATE:=2022-08-25
PKG_SOURCE_VERSION:=76d2d41b7355e02f95fbfa79affbd232fb090595
PKG_MIRROR_HASH:=cd754decce7d9f9c69e0ad8c6801f306fa37dd6c8a7039aea610c1c71d06b8f9
PKG_MAINTAINER:=Felix Fietkau <nbd@nbd.name>

PKG_LICENSE:=GPL-2.0
PKG_LICENSE_FILES:=

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

define Package/netifd
  SECTION:=base
  CATEGORY:=Base system
  DEPENDS:=+libuci +libnl-tiny +libubus +ubus +ubusd +jshn +libubox
  TITLE:=OpenWrt Network Interface Configuration Daemon
endef

define Package/netifd/conffiles
/etc/udhcpc.user
/etc/udhcpc.user.d/
endef

TARGET_CFLAGS += \
	-I$(STAGING_DIR)/usr/include/libnl-tiny \
	-I$(STAGING_DIR)/usr/include \
	-flto

TARGET_LDFLAGS += -flto -fuse-linker-plugin

CMAKE_OPTIONS += \
	-DLIBNL_LIBS=-lnl-tiny \
	-DDEBUG=1

ifeq ($(CONFIG_TARGET_hisilicon),y)
PATCH_DIR_TMP:=./patches-tmp
define Build/Patch
	$(INSTALL_DIR) $(CURDIR)/$(PATCH_DIR_TMP)
	$(if $(wildcard $(CURDIR)/$(PATCH_DIR)/.),\
		$(CP) $(CURDIR)/$(PATCH_DIR)/*.patch $(CURDIR)/$(PATCH_DIR_TMP),)
	$(CP) $(CURDIR)/patches-hisilicon/*.patch $(CURDIR)/$(PATCH_DIR_TMP)/
	$(if $(QUILT),rm -rf $(PKG_BUILD_DIR)/patches; mkdir -p $(PKG_BUILD_DIR)/patches)
	$(call PatchDir,$(PKG_BUILD_DIR),$(PATCH_DIR_TMP),)
	$(if $(QUILT),touch $(PKG_BUILD_DIR)/.quilt_used)
	rm -rf $(CURDIR)/$(PATCH_DIR_TMP)
endef
endif

define Package/netifd/install
	$(INSTALL_DIR) $(1)/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/netifd $(1)/sbin/
	$(CP) ./files/* $(1)/
	$(if $(filter y,$(CONFIG_TARGET_hisilicon)), \
		$(CP) ./files-hisilicon/* $(1)/; \
	)
	$(INSTALL_DIR) $(1)/etc/udhcpc.user.d/
	$(CP) $(PKG_BUILD_DIR)/scripts/* $(1)/lib/netifd/
endef

$(eval $(call BuildPackage,netifd))
