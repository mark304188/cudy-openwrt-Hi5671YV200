/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: eth sgmii driver
 */

#include <common.h>
#include <dm.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_errno.h"
#include "hi_net_drv.h"
#include "hi_register.h"
#include "hi_pcs_hw.h"

struct hi_pcs_priv {
	void __iomem *base;
	uint32_t auto_enable;
	uint32_t rx_tbi_order;
	void __iomem *tx_tbi_order_reg;
	uint32_t tx_tbi_order_mask;
	uint32_t tx_tbi_order_val;
};

struct hi_pcs_tx_tbi_order {
	uint32_t reg;
	uint32_t mask;
	uint32_t value;
};

static void hi_pcs_config(struct udevice *dev, int speed, int duplex)
{
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);
	struct hi_pcs_priv *priv = NULL;
	uint32_t tx_tbi_order;

	if (mii_dev == NULL) {
		dev_err(dev, "mii dev priv get err\n");
		return;
	}
	priv = (struct hi_pcs_priv *)(mii_dev + 1);

	hi_net_dev_enable(dev);

	hi_pcs_serdes_ctrl(priv->base, priv->auto_enable, priv->rx_tbi_order);

	if (priv->tx_tbi_order_reg != NULL) {
		hi_reg_read(priv->tx_tbi_order_reg, tx_tbi_order);
		tx_tbi_order = ((~priv->tx_tbi_order_mask) & tx_tbi_order) | priv->tx_tbi_order_val;
		hi_reg_write(priv->tx_tbi_order_reg, tx_tbi_order);
	}

	hi_pcs_sgmii_ctrl(priv->base, priv->auto_enable, speed);
	hi_pcs_soft_rst(priv->base);
	if (priv->auto_enable != 0)
		hi_pcs_restart_an(priv->base);
	return;
}

static int hi_pcs_setup(struct udevice *dev, struct hi_net_mii_priv *mii_dev)
{
	struct hi_pcs_priv *priv = (struct hi_pcs_priv *)(mii_dev + 1);
	struct hi_pcs_tx_tbi_order tx_tbi_order;

	priv->base = dev_remap_addr(dev);
	if (priv->base == NULL) {
		dev_err(dev, "ioremap err\n");
		return -EINVAL;
	}

	if (dev_read_u32(dev, "auto-negotiation", &priv->auto_enable) != 0)
		priv->auto_enable = 0;
	if (dev_read_u32(dev, "rx-tbi-order", &priv->rx_tbi_order) != 0)
		priv->rx_tbi_order = 0;

	if (dev_read_u32_array(dev, "tx-tbi-order", (uint32_t *)&tx_tbi_order, sizeof(tx_tbi_order) / sizeof(uint32_t)) == 0) {
		priv->tx_tbi_order_reg = map_physmem(tx_tbi_order.reg, sizeof(tx_tbi_order.reg), MAP_NOCACHE);
		priv->tx_tbi_order_mask = tx_tbi_order.mask;
		priv->tx_tbi_order_val = tx_tbi_order.value;
	} else {
		priv->tx_tbi_order_reg = NULL;
	}

	mii_dev->config = hi_pcs_config;
	return 0;
}

static int hi_pcs_probe(struct udevice *dev)
{
	int ret;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);

	if (mii_dev == NULL)
		return -EINVAL;

	ret = hi_pcs_setup(dev, mii_dev);
	if (ret != 0) {
		dev_err(dev, "setup err\n");
		return ret;
	}
	return 0;
}

static int hi_pcs_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_MII);
	return 0;
}

static const struct udevice_id hi_pcs_ids[] = {
	{ .compatible = "hsan,pcs" },
	{ }
};

U_BOOT_DRIVER(pcs) = {
	.name = "pcs",
	.id = UCLASS_NOP,
	.of_match = hi_pcs_ids,
	.probe = hi_pcs_probe,
	.bind = hi_pcs_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_pcs_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_pcs_priv),
#endif
};