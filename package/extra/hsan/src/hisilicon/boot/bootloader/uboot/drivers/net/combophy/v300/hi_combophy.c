/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: tiangong combophy driver
 * Author: hsan
 * Create: 2024-7-17
 * History: 2024-7-17 coding
 */
#include <clk.h>
#include <reset.h>
#include <securec.h>
#include <phy.h>
#include <hi_comdef.h>
#include <common.h>
#include <dm/device.h>
#include <dm/device-internal.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include <linux/delay.h>
#include <linux/ioport.h>
#include "hi_register.h"
#include "hi_bit.h"
#include "hi_printf.h"
#include "hi_net_drv.h"
#include "hi_dma.h"

#define HI_UPS_CTL0_REG 0x500
#define HI_UPS_CTL1_REG 0x504
#define HI_UPS_CTL2_REG 0x508
#define HI_UPSPHY_2TO1_CTRL1 0x580
#define HI_UPSPHY_2TO1_CTRL4 0x770
#define HI_UPSPHY_2TO1_CTRL6 0x778
#define HI_FST_S_UPS_CTL0_REG 0x500
#define HI_FST_S_UPS_CTL1_REG 0x504
#define HI_FS_UPSPHY_2TO1_CTRL1 0x580
#define HI_FST_S_GATE_EN_UPSPHY_0_REG 0x210
#define HI_FST_H6CC_CSR19_REG 0x4c
#define HI_FST_H6CC_CSR32_REG 0x80
#define HI_FST_H6CC_CSR33_REG 0x84
#define HI_FST_H6CC_CSR14_REG 0x38
#define HI_FST_H6CC_CSR17_REG 0x44
#define HI_FST_H6CC_CSR22_REG 0x58
#define HI_FST_H6CC_CSR23_REG 0x5c
#define HI_FST_S_UPS_CTL2_REG 0x508
#define HI_PHY_RESET_DELAY 10

#define HI_CHIP_VER_310 hi_version(0x31, 0) // tiangong1
#define HI_CHIP_VER_320 hi_version(0x32, 0) // tiangong2
#define HI_CHIP_VER_321 hi_version(0x32, 1) // tiangong2e

struct hi_combophy_priv {
	void __iomem *base;
	void __iomem *fst_base;
	struct reset_ctl reset;
	struct reset_ctl reset_apb;
	struct reset_ctl reset_test;
	enum hi_reg_bus_type bus_type;
	uint32_t serdes_num;
	uint32_t hwver;
	void (*hi_reg_read)(uintptr_t base, uint32_t offset, uint32_t *var);
	void (*hi_reg_write)(uintptr_t base, uint32_t offset, uint32_t var);
};

enum {
	HI_SERDES_N,
	HI_SERDES_S,
};

static void plsw_reg_set(struct hi_combophy_priv *priv, uintptr_t addr, uint32_t mask, uint32_t value)
{
	uint32_t val = 0;
	(priv->hi_reg_read)(addr, 0x0, &val);
	val &= ~mask;
	val |= value;
	(priv->hi_reg_write)(addr, 0x0, val);
}

static void ups_upsphy_init(struct hi_combophy_priv *priv, int32_t speed)
{
	uintptr_t base = (uintptr_t)(priv->base);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR32_REG, HI_BITMASK_LOW32, 0x19);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR23_REG, HI_BITMASK_LOW32, 0x80);
	if (speed == SPEED_2500)
		plsw_reg_set(priv, base + HI_FST_H6CC_CSR17_REG, HI_BITMASK_LOW02, 0x2);
	else
		plsw_reg_set(priv, base + HI_FST_H6CC_CSR17_REG, HI_BITMASK_LOW02, 0x0);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR22_REG, HI_BITMASK_LOW04, 0x1);
	return;
}

static void h6cc_init(struct hi_combophy_priv *priv)
{
	uintptr_t base = (uintptr_t)(priv->base);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR19_REG, HI_BITMASK_LOW32, 0x15);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR32_REG, HI_BITMASK_LOW32, 0x19);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR33_REG, HI_BITMASK_LOW32, 0xc3500);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR23_REG, HI_BITMASK_LOW32, 0x80);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR17_REG, HI_BITMASK_LOW02, 0x1);
	plsw_reg_set(priv, base + HI_FST_H6CC_CSR22_REG, HI_BITMASK_LOW04, 0x1);
	if (priv->serdes_num == HI_SERDES_N)
		plsw_reg_set(priv, base + HI_FST_H6CC_CSR14_REG, HI_BITMASK_LOW32, 0xbf);
	return;
}

static void hi_xge_mac_2p5g_combophy_cfg(struct hi_combophy_priv *priv, uint32_t serdes_num)
{
	uintptr_t fst_base = (uintptr_t)(priv->fst_base);
	if (serdes_num == HI_SERDES_N) {
		plsw_reg_set(priv, fst_base + HI_UPS_CTL1_REG, HI_BITMASK_LOW32, 0x5);
		plsw_reg_set(priv, fst_base + HI_UPSPHY_2TO1_CTRL4, HI_BITMASK_LOW32, 0x829);
		plsw_reg_set(priv, fst_base + HI_UPS_CTL0_REG, HI_BITMASK_LOW32, 0x7);
		plsw_reg_set(priv, fst_base + HI_UPS_CTL2_REG, HI_BITMASK_LOW32, 0x1);
	} else if (serdes_num == HI_SERDES_S) {
		plsw_reg_set(priv, fst_base + HI_FST_S_UPS_CTL1_REG, HI_BITMASK_LOW32, 0x0);
		plsw_reg_set(priv, fst_base + HI_FS_UPSPHY_2TO1_CTRL1, HI_BITMASK_LOW32, 0x829);
		plsw_reg_set(priv, fst_base + HI_FST_S_UPS_CTL0_REG, HI_BITMASK_LOW32, 0x7);
		plsw_reg_set(priv, fst_base +  HI_FST_S_UPS_CTL2_REG, HI_BITMASK_LOW32, 0x1);
	} else {
		printk("combophy serdes_num %u\n", serdes_num);
	}
	plsw_reg_set(priv, fst_base + HI_UPSPHY_2TO1_CTRL6, 0xf800, 0x1000); /* bit11-15(0xf800) config 2(0x1000) */
}

static void hi_combophy_config(struct udevice *dev, int speed, int duplex)
{
	struct hi_combophy_priv *priv;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);
	struct clk_bulk clks;

	if (mii_dev == NULL) {
		dev_err(dev, "mii dev priv get err\n");
		return;
	}
	priv = (struct hi_combophy_priv *)(mii_dev + 1);
	hi_xge_mac_2p5g_combophy_cfg(priv, priv->serdes_num);
	if (clk_get_bulk(dev, &clks))
		return;
	clk_enable_bulk(&clks);
	mdelay(HI_PHY_RESET_DELAY);
	reset_assert(&priv->reset);
	if (priv->hwver == HI_CHIP_VER_321)
		h6cc_init(priv);
	else
		ups_upsphy_init(priv, speed);
	reset_deassert(&priv->reset);
	mdelay(1);
	return;
}

static void hi_combophy_reg_opt_init(struct udevice *dev, struct hi_combophy_priv *priv)
{
	priv->hi_reg_read = hi_reg_hw_read;
	priv->hi_reg_write = hi_reg_hw_write;
	priv->bus_type = HI_REG_BUS_AXI;
	return;
}

static int combophy_reset_prep(struct udevice *dev, struct hi_combophy_priv *priv)
{
	uint32_t ret;
	struct clk_bulk clks;
	struct ofnode_phandle_args phandle_args;

	if (clk_get_bulk(dev, &clks))
		return -EINVAL;
	clk_enable_bulk(&clks);
	mdelay(HI_PHY_RESET_DELAY);

	ret = dev_read_phandle_with_args(dev, "phys", NULL, 0, 0, &phandle_args);
	if (ret != 0) {
		dev_err(dev, "%s phys err: %d\n", dev->name, ret);
		return 0;
	}
	ret = reset_get_by_index_nodev(phandle_args.node, 0, &priv->reset);
	if (ret) {
		dev_err(dev, "%s upsphy err: %d\n", dev->name, ret);
		return -EINVAL;
	}
	ret = reset_get_by_index_nodev(phandle_args.node, 0x1, &priv->reset_apb);
	if (ret) {
		dev_err(dev, "%s upsphy_apb err: %d\n", dev->name, ret);
		return -EINVAL;
	}
	ret = reset_get_by_index_nodev(phandle_args.node, 0x2, &priv->reset_test);
	if (ret) {
		dev_err(dev, "%s upsphy_testrst err: %d\n", dev->name, ret);
		return -EINVAL;
	}
	reset_assert(&priv->reset_test);
	reset_assert(&priv->reset_apb);
	reset_deassert(&priv->reset_test);
	reset_deassert(&priv->reset_apb);
	return 0;
}

static int hi_combophy_setup(struct udevice *dev, struct hi_combophy_priv *priv)
{
	int32_t ret;
	struct resource res;

	hi_combophy_reg_opt_init(dev, priv);
	ret = dev_read_resource_byname(dev, "base", &res);
	if (ret == 0)
		priv->base = (void __iomem *)res.start;
	else
		dev_err(dev, "%s base resource err\n", dev->name);
	ret = dev_read_resource_byname(dev, "fst_base", &res);
	if (ret == 0)
		priv->fst_base = (void __iomem *)res.start;
	else
		dev_err(dev, "%s fst_base resource err\n", dev->name);
	if (priv->base == NULL || priv->fst_base == NULL) {
		dev_err(dev, "ioremap err\n");
		return -EINVAL;
	}

	ret = combophy_reset_prep(dev, priv);
	if (ret != 0)
		return -EINVAL;

	if (dev_read_u32(dev, "serdes_num", &priv->serdes_num))
		priv->serdes_num = 0;
	if (dev_read_u32(dev, "hwver", &priv->hwver))
		priv->hwver = HI_CHIP_VER_310;
	return 0;
}

static int hi_combophy_probe(struct udevice *dev)
{
	int ret;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);

	if (mii_dev == NULL)
		return -EINVAL;

	mii_dev->config = hi_combophy_config;
	ret = hi_combophy_setup(dev, (struct hi_combophy_priv *)(mii_dev + 1));
	if (ret) {
		dev_err(dev, "%s setup err\n", dev->name);
		return ret;
	}
	return 0;
}

static int hi_combophy_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_MII);
	return 0;
}

static const struct udevice_id hi_combophy_ids[] = {
	{ .compatible = "hsan,combophy_v300" },
	{ }
};

U_BOOT_DRIVER(combophy) = {
	.name = "combophy",
	.id = UCLASS_NOP,
	.of_match = hi_combophy_ids,
	.probe = hi_combophy_probe,
	.bind = hi_combophy_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_combophy_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_combophy_priv),
#endif
};
