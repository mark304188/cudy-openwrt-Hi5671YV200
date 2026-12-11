/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes ponlink10t28v1 driver
 */
#include <common.h>
#include <hi_comdef.h>
#include <reset.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include <linux/delay.h>
#include "hi_register.h"
#include "hi_net_drv.h"
#include "ponlink10t28v1_init.h"
#include "ponlink10t28v1_reg.h"
#include "ponlink10t28v1_drv.h"

const static uint8_t g_firmware_ponlink10zv100[] = {
#include "ponlink10zv100.bin"
};

static void hi_ponlink_reset(struct hi_ponlink10t28v1_dev *sdev)
{
	reset_deassert(&sdev->gate_ahb_rst);
	reset_deassert(&sdev->ahb_rst);
	reset_deassert(&sdev->endb_ds_rst);
	reset_deassert(&sdev->endb_cmu_rst);
	reset_deassert(&sdev->endb_cs_rst);
	udelay(0xa);
	reset_assert(&sdev->macropwrdb_rst);
	reset_assert(&sdev->grstb_rst);
	udelay(0xa);
	reset_deassert(&sdev->grstb_rst);
	udelay(0xa);
	reset_deassert(&sdev->macropwrdb_rst);
	udelay(0xa);
	reset_deassert(&sdev->misc_mode_sel);
	udelay(0xa);

	return;
}

/*
 * @brief get firmware info
 */
static int32_t hi_ponlink10t28v1_patch_init(struct udevice *udev, struct hi_ponlink10t28v1_dev *sdev)
{
	int32_t ret;

	ret = hi_ponlink10t28v1_patch_ver_get(sdev, g_firmware_ponlink10zv100, sizeof(g_firmware_ponlink10zv100));
	if (ret < 0) {
		dev_err(udev, "Patch version not found\n");
		return ret;
	}
	load_firmware_to_sram(&sdev->dev, g_firmware_ponlink10zv100, sizeof(g_firmware_ponlink10zv100));

	return ret;
}

static int hi_ponlink_load_patch(struct udevice *udev, struct hi_ponlink10t28v1_dev *sdev)
{
	struct hi_serdes_dev *dev = &sdev->dev;

	hi_ponlink_reset(sdev);
	macro_power_up(dev);
	return hi_ponlink10t28v1_patch_init(udev, sdev);
}

static int32_t hi_ponlink_init(struct hi_serdes_dev *dev, uint32_t ds, enum hi_serdes_mode mode,
			       const struct hi_serdes_ds *attr)
{
	int32_t ret;
	struct hi_ponlink10t28v1_dev *sdev = (struct hi_ponlink10t28v1_dev *)dev;

	ret = hi_ponlink_load_patch(dev->udev, sdev);
	if (ret != 0)
		return ret;
	return hi_ponlink10t28v1_init(sdev, ds, mode, attr);
}

static void hi_nnimode_setup(struct udevice *udev, struct hi_serdes_dev *dev)
{
	struct hi_serdes_mode_cfg *cfg = &dev->mode;
	int ret;

	cfg->base = dev_remap_addr_name(udev, "nnimode");
	if (cfg->base == NULL) {
		return;
	}

	ret = dev_read_u32(udev, "nnimode-mask", &cfg->mask);
	if (ret < 0) {
		dev_err(udev, "nnimode mask err:%d\n", ret);
		return;
	}

	cfg->num = dev_read_string_count(udev, "nnimode-names");
	if (cfg->num <= 0) {
		dev_err(udev, "nnimode num err %d\n", cfg->num);
		return;
	}

	if (cfg->num > HI_NNI_MODE_NUM) {
		dev_err(udev, "nnimode num over max %d\n", cfg->num);
		return;
	}

	ret = dev_read_u32_array(udev, "nnimode", cfg->mode, cfg->num);
	if (ret != 0) {
		dev_err(udev, "nnimode err:%d num:%d\n", ret, cfg->num);
		return;
	}
	ret = dev_read_string_list(udev, "nnimode-names", &cfg->mode_name);
	if (ret != cfg->num) {
		dev_err(udev, "nnimode_name cnt:%d\n", ret);
		return;
	}

	return;
}

static int32_t hi_ponlink_reset_prep(struct udevice *dev, struct hi_ponlink10t28v1_dev *sdev)
{
	if (reset_get_by_name(dev, "ahb", &sdev->ahb_rst) != 0 ||
		reset_get_by_name(dev, "macropwrdb", &sdev->macropwrdb_rst) != 0 ||
		reset_get_by_name(dev, "grstb", &sdev->grstb_rst) != 0) {
		dev_err(dev, "get ahb/macropwrdb/grstb rst err\n");
		return -EINVAL;
	}

	if (reset_get_by_name(dev, "endb_cmu", &sdev->endb_cmu_rst) != 0 ||
		reset_get_by_name(dev, "endb_ds", &sdev->endb_ds_rst) != 0 ||
		reset_get_by_name(dev, "endb_cs", &sdev->endb_cs_rst) != 0 ||
		reset_get_by_name(dev, "gate_ahb", &sdev->gate_ahb_rst) != 0 ||
		reset_get_by_name(dev, "misc_mode_sel", &sdev->misc_mode_sel) != 0) {
		dev_err(dev, "get endb_cmu/endb_ds/endb_cs/gate_ahb/misc_mode_sel rst err\n");
		return -EINVAL;
	}

	return 0;
}

static int32_t hi_ponlink_setup(struct udevice *udev, struct hi_ponlink10t28v1_dev *sdev)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	int32_t ret;

	dev->base = dev_remap_addr_name(udev, "pon_serdes");
	if (dev->base == NULL) {
		dev_err(udev, "get resource err\n");
		return -EINVAL;
	}

	if (dev_read_u32(udev, "hwver", &dev->hwver) != 0)
		dev->hwver = 0x30;

	ret = hi_ponlink_reset_prep(udev, sdev);
	if (ret != 0) {
		dev_err(udev, "get reset err\n");
		return -EINVAL;
	}
	if (dev_read_u64(udev, "clk_in0", &sdev->clk_in0) != 0)
		sdev->clk_in0 = 0x2625A00; /* 40000000 */

	dev->ds_num  = 1;
	if (dev_read_u32_array(udev, "ds", dev->ds, 1) != 0) {
		dev_err(udev, "get ds err\n");
		return -EINVAL;
	}
	ret = dev_read_u32_array(udev, "port", dev->port, 1);
	if (ret != 0) {
		dev_err(udev, "port array err:%d\n", ret);
		return -EINVAL;
	}

	dev->drv.serdes_init = hi_ponlink_init;

	return 0;
}

static int hi_ponlink10t28v1_probe(struct udevice *dev)
{
	int ret;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);
	struct hi_ponlink10t28v1_dev *sdev = NULL;

	if (mii_dev == NULL)
		return -EINVAL;

	sdev = (struct hi_ponlink10t28v1_dev *)(mii_dev + 1);
	sdev->dev.udev = dev;
	sdev->info.ds_info = (struct hi_ponlink10t28v1_ds_info *)(sdev + 1);
	hi_nnimode_setup(dev, &sdev->dev);

	ret = hi_ponlink_setup(dev, sdev);
	if (ret != 0) {
		dev_err(dev, "ponlink setup err\n");
		return ret;
	}

	hi_serdes_register(&sdev->dev, mii_dev);

	return 0;
}

static int hi_ponlink10t28v1_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_MII);
	return 0;
}

static const struct udevice_id hi_ponlink10t28v1_ids[] = {
	{ .compatible = "hsan,ponlink10t28v1" },
	{ }
};

U_BOOT_DRIVER(ponlink10t28v1) = {
	.name = "ponlink10t28v1",
	.id = UCLASS_NOP,
	.of_match = hi_ponlink10t28v1_ids,
	.probe = hi_ponlink10t28v1_probe,
	.bind = hi_ponlink10t28v1_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_ponlink10t28v1_dev) +
		sizeof(struct hi_ponlink10t28v1_ds_info),
#else
	.priv_auto_alloc_size = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_ponlink10t28v1_dev) +
		sizeof(struct hi_ponlink10t28v1_ds_info),
#endif
};
