
define Device/hgu
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := hgu
	BOARD_NAME := hgu
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := uImage
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	IMAGE/uImage := linux_uImage
endef

define Device/g5
	DEVICE_VENDOR := hsan
	DEVICE_MODEL := g5
	BOARD_NAME := g5
	DEVICE_PACKAGES := kmod-kmod-leds-gpio kmod-gpio-button-hotplug
	IMAGES := uImage
	BLOCKSIZE := 128k
	PAGESIZE := 2048
	IMAGE/uImage := linux_uImage
endef

TARGET_DEVICES += hgu g5
