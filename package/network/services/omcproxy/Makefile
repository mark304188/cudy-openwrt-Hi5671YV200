#
# Copyright (C) 2015 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#

include $(TOPDIR)/rules.mk

PKG_NAME:=omcproxy
PKG_RELEASE:=9

PKG_SOURCE_PROTO:=git
PKG_SOURCE_URL=$(PROJECT_GIT)/project/omcproxy.git
PKG_MIRROR_HASH:=6443276368dc7d45ee58bd7067da6c3a85396d9996039232cae3bdd426382f0c
PKG_SOURCE_DATE:=2021-11-04
PKG_SOURCE_VERSION:=bfba2aa75802ff1a70ef2fd3eba53409a8c6e93a
PKG_MAINTAINER:=Steven Barth <cyrus@openwrt.org>
PKG_LICENSE:=Apache-2.0

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/cmake.mk

define Package/omcproxy
  SECTION:=net
  CATEGORY:=Network
  DEPENDS:=+libubox +libubus
  TITLE:=IGMPv3 and MLDv2 Multicast Proxy
endef

define Package/omcproxy/conffiles
/etc/config/omcproxy
endef

CMAKE_OPTIONS += -DWITH_LIBUBOX=1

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

define Package/omcproxy/install
	$(INSTALL_DIR) $(1)/etc/config
	$(INSTALL_CONF) ./files/omcproxy.config $(1)/etc/config/omcproxy
	$(INSTALL_DIR) $(1)/etc/init.d
	$(INSTALL_BIN) ./files/omcproxy.init $(1)/etc/init.d/omcproxy
	$(INSTALL_DIR) $(1)/usr/sbin
	$(INSTALL_BIN) $(PKG_BUILD_DIR)/omcproxy $(1)/usr/sbin/
	$(if $(filter y,$(CONFIG_TARGET_hisilicon)), \
		$(CP) ./files-hisilicon/* $(1)/; \
	)
endef

$(eval $(call BuildPackage,omcproxy))
