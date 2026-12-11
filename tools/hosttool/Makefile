#
# Copyright (C) 2006-2016 OpenWrt.org
#
# This is free software, licensed under the GNU General Public License v2.
# See /LICENSE for more information.
#
include $(TOPDIR)/rules.mk

PKG_NAME:=hosttool
PKG_VERSION:=1.0

HSAN_PATH:=$(HSAN_TARGET_PATH)
HSAN_HOSTTOOL_PATH:=$(HSAN_PATH)/tools/$(PKG_NAME)

HOST_BUILD_DIR:=$(BUILD_DIR_HOST)/$(PKG_NAME)-$(PKG_VERSION)

HOST_BUILD_PARALLEL:=1

include $(INCLUDE_DIR)/host-build.mk

HOSTTOOL_RELEASE_BIN :=
HOSTTOOL_RELEASE_BIN += clitrans
HOSTTOOL_RELEASE_BIN += fileaddcrc
HOSTTOOL_RELEASE_BIN += rsa_gen
HOSTTOOL_RELEASE_BIN += rsa_sign
HOSTTOOL_RELEASE_BIN += rand_gen
HOSTTOOL_RELEASE_BIN += os_enc
HOSTTOOL_RELEASE_BIN += os_enc_tee
HOSTTOOL_RELEASE_BIN += boot_pack
HOSTTOOL_RELEASE_BIN += sec_boot_img_pack


define Host/Configure
endef

define Host/Prepare
	mkdir -p $(HOST_BUILD_DIR)
	$(CP) $(HSAN_HOSTTOOL_PATH)/* $(HOST_BUILD_DIR)/
endef

define Host/Compile
endef

define Host/Install
	$(INSTALL_DIR) $(STAGING_DIR_HOST)/bin
	$(foreach bin, $(HOSTTOOL_RELEASE_BIN), \
		$(INSTALL_BIN) $(HOST_BUILD_DIR)/$(bin) $(STAGING_DIR_HOST)/bin; \
	)
endef

define Host/Uninstall
	$(foreach bin, $(HOSTTOOL_RELEASE_BIN), \
		rm -f $(STAGING_DIR_HOST)/bin/$(bin) \
	)
endef

$(eval $(call HostBuild))
