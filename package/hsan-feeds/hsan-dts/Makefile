#
# Copyright (C) 2012 
#

include $(TOPDIR)/rules.mk

PKG_NAME:=hsan-dts
PKG_VERSION:=1.0
PKG_RELEASE:=1.0

PKG_BUILD_DIR := $(BUILD_DIR)/$(PKG_NAME)

CHIP:=$(shell echo $(CONFIG_TARGET_SUBTARGET) | sed 's/"//g')
FULL_PRODUCTS:=$(notdir $(shell ls -d $(HSAN_TARGET_PATH)/chip/$(CHIP)/product_wrt_*))
PRODUCTS:=$(patsubst product_wrt_%,%,$(FULL_PRODUCTS))
#PRODUCT:=$(patsubst "DEVICE_%",%,$(CONFIG_TARGET_PROFILE))
PRODUCT:=$(shell echo $(CONFIG_HSAN_SUB_DEVICE) | sed 's/"//g')

PLATFORM_SUBDIR:=$(TOPDIR)/target/linux/hisilicon/$(CHIP)
DEVICE_PROFILE:=$(call qstrip,$(CONFIG_TARGET_PROFILE))
DEVICE_DTS_DIR:=$(PLATFORM_SUBDIR)/$(subst DEVICE_,,$(DEVICE_PROFILE))

PKG_SRC=$(HSAN_TARGET_PATH)/chip/$(CHIP)/dts

#see sdk: chip/$chip/product_xxxx/cmake/product_info.cmake

ifeq ($(CHIP),luofu)
ifeq ($(PRODUCT),ax3000_lite)
DTS_OVERLAY=ax3000_lite_wrt ax3000_lite3_wrt
LIST_PRIVATE_DTS_DEFINEZTIONS= -DCONFIG_LUOFU -DHI_DDR_SIZE=0x8000000 -DHI_DDR_RESV_SIZE=0x500000 -DHI_FLASH_SHARE_MEM_START=0x80600000
endif
ifeq ($(PRODUCT),ax3000)
DTS_OVERLAY=ax3000_wrt
LIST_PRIVATE_DTS_DEFINEZTIONS= -DCONFIG_LUOFU -DHI_DDR_SIZE=0x10000000 -DHI_DDR_RESV_SIZE=0x800000 -DHI_FLASH_SHARE_MEM_START=0x80800000
endif
DTC_FLAGS=-a 4 -O dtb -I dts -p 1024 -i. -i$(LINUX_DIR)/include/ -@
TEE_DEFINE=
CONFIG_FLASH_TYPE=nand
CPP_FLAGS=-DCONFIG_FLASH_TYPE=$(CONFIG_FLASH_TYPE) -I$(PKG_BUILD_DIR)/ -I$(LINUX_DIR)/include/ -I$(HSAN_TARGET_PATH)/chip/$(CHIP)/product_wrt_$(PRODUCT)/include/
endif

ifeq ($(CHIP),emei)
#TODO
DTS_OVERLAY=
endif

include $(INCLUDE_DIR)/package.mk
include $(INCLUDE_DIR)/kernel.mk
#include $(INCLUDE_DIR)/cmake.mk

define Package/hsan-dts
  SECTION:=kernel dts
  CATEGORY:=Hisi Proprietary Software
  TITLE:=hsan-dts
  MAINTAINER:=Duke Wu
endef

define Package/hsan-dts/description
	hsan-dts.
endef

define Build/Prepare
	mkdir -p $(PKG_BUILD_DIR)
	$(CP) $(PKG_SRC)/*  $(PKG_BUILD_DIR)/
	@echo "---------------use Device Rxx dts to override----------------------" 
	$(CP) $(DEVICE_DTS_DIR)/*  $(PKG_BUILD_DIR)/
endef

#about dtsi cp. see /chip/luofu/dts/CMakeLists.txt
define Build/Compile
	@echo "---------------build dts overlay----------------------"
	$(foreach item,$(DTS_OVERLAY), cpp -Wp,-MD,$(PKG_BUILD_DIR)/$(item).pre.tmp -nostdinc -I$(PKG_BUILD_DIR)/ -I$(LINUX_DIR)/include/ -undef -D__DTS__ $(LIST_PRIVATE_DTS_DEFINEZTIONS) $(TEE_DEFINE) -x assembler-with-cpp -o $(PKG_BUILD_DIR)/$(item).dts.tmp $(PKG_BUILD_DIR)/$(item)_overlay.dts;)
	$(foreach item,$(DTS_OVERLAY), dtc $(DTC_FLAGS) -o $(PKG_BUILD_DIR)/$(item).dtbo $(PKG_BUILD_DIR)/$(item).dts.tmp;)
	python3 -B $(HSAN_TARGET_PATH)/tools/dtbotool.py $(PKG_BUILD_DIR)/ $(DTS_OVERLAY)
	@echo "---------------build dts----------------------"
	cp $(PKG_BUILD_DIR)/$(CHIP)_wrt_$(PRODUCT).dtsi $(PKG_BUILD_DIR)/$(CHIP).dtsi
	cp $(PKG_BUILD_DIR)/$(CHIP)_partition_wrt_$(PRODUCT).dtsi $(PKG_BUILD_DIR)/$(CHIP)_partition.dtsi
	cpp -Wp,-MD,$(PKG_BUILD_DIR)/$(CHIP).pre.tmp -nostdinc $(CPP_FLAGS) -undef -D__DTS__ -DCONFIG_FLASH_TYPE=$(CONFIG_FLASH_TYPE) $(TEE_DEFINE) $(LIST_PRIVATE_DTS_DEFINEZTIONS) -x assembler-with-cpp -o $(PKG_BUILD_DIR)/$(CHIP).dts.tmp $(PKG_BUILD_DIR)/$(CHIP).dts
	dtc $(DTC_FLAGS) -o $(PKG_BUILD_DIR)/$(CHIP).dtb $(PKG_BUILD_DIR)/$(CHIP).dts.tmp --quiet

ifeq ($(CHIP),qishan)
	@echo  "---------------no check dts----------------------"
else ifeq ($(CHIP),baiyun)
	@echo "---------------no check dts----------------------"
else
	@echo "---------------check dts----------------------"
	python3 -B $(HSAN_TARGET_PATH)/scripts/python/check_dts.py $(PKG_BUILD_DIR)/$(CHIP).dtb
endif

endef

define Package/hsan-dts/install
	$(CP) $(PKG_BUILD_DIR)/$(CHIP).dtb $(BIN_DIR)/
	$(CP) $(PKG_BUILD_DIR)/*.dtbo $(BIN_DIR)/
	$(CP) $(PKG_BUILD_DIR)/dtbo.img $(BIN_DIR)/
endef

$(eval $(call BuildPackage,hsan-dts))
