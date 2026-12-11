/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: ethernet controller driver
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */
#include <common.h>
#include <dm/device.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_net_drv.h"
#include "hi_gemac_hw_reg.h"
#include "hi_register.h"

#undef pr_fmt
#define pr_fmt(fmt) "[ETH]" fmt

struct hi_eth_mac_priv {
	struct hi_net_mac_priv net_mac;

	/* mac */
	void __iomem *base;
};

static void hi_eth_mac_enable(struct udevice *dev, uint32_t enable)
{
	struct hi_eth_mac_priv *priv = dev_get_priv(dev);
	if (priv == NULL) {
		dev_err(dev, "Invalid priv.\n");
		return;
	}
	hi_reg_write(priv->base + HI_GE_MAC_CHANNEL_EN_OFFSET, enable);
	return;
}

static void hi_eth_mac_config(struct udevice *dev, int speed, int duplex)
{
	struct hi_eth_mac_priv *priv = dev_get_priv(dev);
	struct hi_ge_mac_speed_duplex_sel speed_duplex_sel = {0};
	if (priv == NULL) {
		dev_err(dev, "Invalid priv.\n");
		return;
	}
	if (duplex == DUPLEX_FULL)
		speed_duplex_sel.cf_duplex = 1;

	if (speed >= SPEED_1000)
		speed_duplex_sel.cf_speed_sel = MAC_SPEED_1000_CONF;

	if (speed == SPEED_100)
		speed_duplex_sel.cf_speed_sel = MAC_SPEED_100_CONF;

	if (speed == SPEED_10)
		speed_duplex_sel.cf_speed_sel = MAC_SPEED_10_CONF;

	hi_reg_write(priv->base + HI_GE_MAC_SOFT_RST_MAC_OFFSET, 0x1);
	hi_reg_write(priv->base + HI_GE_MAC_SPEED_DUPLEX_SEL_OFFSET, *(uint32_t *)&speed_duplex_sel);
	hi_reg_write(priv->base + HI_GE_MAC_SOFT_RST_MAC_OFFSET, 0x0);
	return;
}

static int hi_eth_ofdata_to_platdata(struct udevice *dev)
{
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct eth_pdata *pdata = dev_get_plat(dev);
#else
	struct eth_pdata *pdata = dev_get_platdata(dev);
#endif
	struct hi_eth_mac_priv *priv = dev_get_priv(dev);
	struct ofnode_phandle_args phandle_args;
	const char *phy_mode = NULL;

	if (priv == NULL || pdata == NULL) {
		dev_err(dev, "Invalid ptr.\n");
		return -EINVAL;
	}
	priv->base = dev_remap_addr_index(dev, 0);

	if (dev_read_enabled(dev) == false)
		return 0;

	priv->net_mac.enable = hi_eth_mac_enable;
	priv->net_mac.config = hi_eth_mac_config;

	if (dev_read_phandle_with_args(dev, "phy-handle", NULL, 0, 0, &phandle_args) != 0) {
		priv->net_mac.phy_interface = PHY_INTERFACE_MODE_GMII;
		priv->net_mac.phy_addr = 0;
		priv->net_mac.phy_max_speed = 0;
		return 0;
	}

	phy_mode = dev_read_prop(dev, "phy-mode", NULL);
	if (phy_mode != NULL)
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
		pdata->phy_interface = dev_read_phy_mode(dev);
#else
		pdata->phy_interface = phy_get_interface_by_name(phy_mode);
#endif
	if (pdata->phy_interface == -1) {
		dev_err(dev, "%s Invalid PHY interface\n", dev->name);
		return -EINVAL;
	}

	priv->net_mac.phy_interface = pdata->phy_interface;
	priv->net_mac.phy_addr = (int32_t)ofnode_read_u32_default(phandle_args.node, "reg", -1);
	priv->net_mac.phy_max_speed = (int32_t)ofnode_read_u32_default(phandle_args.node, "max-speed", SPEED_1000);
	if (priv->net_mac.phy_max_speed > SPEED_1000)
		priv->net_mac.phy_max_speed = SPEED_1000;
	priv->net_mac.mdio_node = ofnode_get_parent(phandle_args.node);
	return 0;
}

static int hi_eth_mac_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_MAC);
	return 0;
}

static const struct udevice_id hi_eth_ids[] = {
	{ .compatible = "hsan,mac" },
	{ }
};

U_BOOT_DRIVER(hsan_mac) = {
	.name = "hsan_mac",
	.id = UCLASS_NOP,
	.of_match = hi_eth_ids,
	.bind = hi_eth_mac_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.of_to_plat = hi_eth_ofdata_to_platdata,
	.priv_auto = sizeof(struct hi_eth_mac_priv),
	.plat_auto = sizeof(struct eth_pdata),
#else
	.ofdata_to_platdata = hi_eth_ofdata_to_platdata,
	.priv_auto_alloc_size = sizeof(struct hi_eth_mac_priv),
	.platdata_auto_alloc_size = sizeof(struct eth_pdata),
#endif
};
