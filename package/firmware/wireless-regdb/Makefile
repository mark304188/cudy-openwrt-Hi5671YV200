include $(TOPDIR)/rules.mk

PKG_NAME:=wireless-regdb
PKG_VERSION:=2023.09.01
PKG_RELEASE:=1

PKG_SOURCE:=$(PKG_NAME)-$(PKG_VERSION).tar.xz
PKG_SOURCE_URL:=@KERNEL/software/network/wireless-regdb/
PKG_HASH:=26d4c2a727cc59239b84735aad856b7c7d0b04e30aa5c235c4f7f47f5f053491

PKG_MAINTAINER:=Felix Fietkau <nbd@nbd.name>

include $(INCLUDE_DIR)/package.mk

define Package/wireless-regdb
  PKGARCH:=all
  SECTION:=firmware
  CATEGORY:=Firmware
  URL:=https://git.kernel.org/pub/scm/linux/kernel/git/sforshee/wireless-regdb.git/
  TITLE:=Wireless Regulatory Database
endef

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

define Build/Compile
	$(STAGING_DIR_HOST)/bin/$(PYTHON) $(PKG_BUILD_DIR)/db2fw.py $(PKG_BUILD_DIR)/regulatory.db $(PKG_BUILD_DIR)/db.txt
endef

define Package/wireless-regdb/install
	$(INSTALL_DIR) $(1)/lib/firmware
	$(CP) $(PKG_BUILD_DIR)/regulatory.db $(1)/lib/firmware/
endef

$(eval $(call BuildPackage,wireless-regdb))
