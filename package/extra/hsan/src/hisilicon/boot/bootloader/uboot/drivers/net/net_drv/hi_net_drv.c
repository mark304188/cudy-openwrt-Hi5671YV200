/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: ethernet controller driver
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */
#include <common.h>
#include <clk.h>
#include <reset.h>
#include <dm/device.h>
#include <dm/device-internal.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include <securec.h>
#include <linux/delay.h>
#include "hi_register.h"
#include "hi_net_drv.h"

#undef pr_fmt
#define pr_fmt(fmt) "[NET]" fmt

#define HI_PHY_ANEG_TIMEOUT 5000
#define HI_PHY_TIMEOUT_STEP 200
#define HI_PHY_LINKUP_DELAY 10
#define HI_PHY_DEASSERT_DELAY 5

struct hi_net_dev_list {
	struct list_head list;
	enum hi_net_type type;
	struct udevice *dev;
	uint32_t flag;
};

static uint32_t g_net_port_bitmap = 0;

static LIST_HEAD(device_head_list);

static struct udevice *hi_net_mii_find_device(ofnode node)
{
	struct hi_net_dev_list *pos;

	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_MII)
			continue;
		if (dev_ofnode(pos->dev).np == node.np)
			return pos->dev;
	}
	return NULL;
}

static void hi_net_mii_config(struct udevice *mac_dev, int speed, int duplex)
{
	struct hi_net_mac_priv *priv;
	const char *interface_name;
	struct ofnode_phandle_args phandle_args;
	struct udevice *mii_dev;
	struct hi_net_mii_priv *mii_priv;
	int num;
	int i;

	priv = dev_get_priv(mac_dev);
	if (priv == NULL) {
		dev_err(mac_dev, "%s priv is null\n", mac_dev->name);
		return;
	}
	interface_name = phy_string_for_interface(priv->phy_interface);
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	num = dev_count_phandle_with_args(mac_dev, interface_name, NULL, 0);
#else
	num = dev_count_phandle_with_args(mac_dev, interface_name, NULL);
#endif
	if (num <= 0)
		return;
	for (i = 0; i < num; i++) {
		if (dev_read_phandle_with_args(mac_dev, interface_name, NULL, 0, i, &phandle_args) != 0) {
			dev_err(mac_dev, "%s %s does exist\n", mac_dev->name, interface_name);
			break;
		}
		mii_dev = hi_net_mii_find_device(phandle_args.node);
		if (mii_dev == NULL) {
			dev_err(mac_dev, "interface=%s %d cannot be found.\n", interface_name, i);
			continue;
		}
		mii_priv = dev_get_priv(mii_dev);
		if (mii_priv == NULL) {
			dev_err(mac_dev, "mii priv is null\n");
			continue;
		}
		mii_priv->config(mii_dev, speed, duplex);
	}
	return;
}

static void hi_net_set_speed(struct udevice *mac_dev)
{
	struct hi_net_mac_priv *priv;

	priv = dev_get_priv(mac_dev);
	if (priv == NULL) {
		dev_err(mac_dev, "priv is null\n");
		return;
	}
	if (priv->phydev == NULL)
		return;

	if (priv->phydev->link == 0) {
		dev_err(mac_dev, "%s link down.\n", mac_dev->name);
		return;
	}

	hi_net_mii_config(mac_dev, priv->phydev->speed, priv->phydev->duplex);

	if (priv->config != NULL)
		priv->config(mac_dev, priv->phydev->speed, priv->phydev->duplex);

	dev_info(mac_dev, "%s link up, Speed: %d, %s\n", mac_dev->name, priv->phydev->speed,
		 (priv->phydev->duplex > 0) ? "full" : "half");
	mdelay(HI_PHY_LINKUP_DELAY);
	return;
}

static int hi_net_startup(struct phy_device *phydev)
{
	unsigned int mii_reg;

 	if (phydev->bus->read != NULL) {
		mii_reg = (uint32_t)phy_read(phydev, MDIO_DEVAD_NONE, MII_BMSR);
		if ((mii_reg & BMSR_LSTATUS) == 0)
			return -EFAULT;
	}

	return genphy_startup(phydev);
}

static int hi_net_updata_speed(struct udevice *mac_dev)
{
	struct hi_net_mac_priv *priv = dev_get_priv(mac_dev);

	if (priv == NULL) {
		dev_err(mac_dev, "priv is null\n");
		return -EFAULT;
	}

	if (priv->phydev == NULL)
		return -EFAULT;

	if (priv->phydev->drv->startup == NULL)
		return hi_net_startup(priv->phydev);

	if (priv->phydev->drv->uid == 0xffffffff)
		return -EFAULT;

	return phy_startup(priv->phydev);
}

static int32_t hi_net_mac_start(void)
{
	struct hi_net_dev_list *pos;
	struct hi_net_mac_priv *priv;
	int ret = -ENODEV;
	int phy_exist = 0;
	int fix_exist = 0;

	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_MAC)
			continue;
		priv = dev_get_priv(pos->dev);
		if (priv == NULL)
			continue;
		if (priv->enable != NULL)
			priv->enable(pos->dev, 1);
		if (priv->bus->read != NULL)
			phy_exist = 1;
		if (hi_net_updata_speed(pos->dev) != 0)
			continue;
		hi_net_set_speed(pos->dev);
		if (priv->enable != NULL)
			priv->enable(pos->dev, 1);
		if (priv->bus->read != NULL)
			ret = 0;
		else
			fix_exist = 1;
	}
	if ((fix_exist != 0) && (phy_exist == 0))
		ret = 0;
	return ret;
}

static void hi_net_mac_stop(void)
{
	struct hi_net_dev_list *pos;
	struct hi_net_mac_priv *priv;

	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_MAC)
			continue;
		priv = dev_get_priv(pos->dev);
		if (priv != NULL && priv->enable != NULL)
			priv->enable(pos->dev, 0);
	}
	return;
}

static int hi_net_write_hwaddr(struct udevice *dev)
{
	return 0;
}

static int hi_net_free_pkt(struct udevice *dev, uchar *packet, int len)
{
	struct hi_net_ops_priv *ops_priv = dev_get_priv(dev);

	if (ops_priv != NULL && ops_priv->free_pkt != NULL)
		return ops_priv->free_pkt(dev, packet, len);
	return 0;
}

static int hi_net_recv(struct udevice *dev, int flags, uchar **packetp)
{
	struct hi_net_ops_priv *ops_priv = dev_get_priv(dev);
	if (ops_priv != NULL && ops_priv->recv != NULL)
		return ops_priv->recv(dev, flags, packetp);
	return 0;
}

static int hi_net_send(struct udevice *dev, void *packet, int length)
{
	struct hi_net_ops_priv *ops_priv = dev_get_priv(dev);

	if (ops_priv != NULL && ops_priv->send != NULL)
		return ops_priv->send(dev, packet, length);
	return 0;
}

static int hi_net_start(struct udevice *dev)
{
	int32_t ret;
	uint32_t timeout = 0;
	struct hi_net_ops_priv *ops_priv = dev_get_priv(dev);

	/* Start up NIC driver */
	if (ops_priv != NULL && ops_priv->start != NULL) {
		ret = ops_priv->start(dev);
		if (ret != 0)
			return ret;
	}

	while (hi_net_mac_start() != 0) {
		mdelay(HI_PHY_TIMEOUT_STEP);
		timeout += HI_PHY_TIMEOUT_STEP;
		if (timeout > HI_PHY_ANEG_TIMEOUT) {
			dev_info(dev, "%s link timeout\n", dev->name);
			return -ETIMEDOUT;
		}
	}
	return 0;
}

static void hi_net_stop(struct udevice *dev)
{
	struct hi_net_ops_priv *priv = dev_get_priv(dev);

	hi_net_mac_stop();
	if (priv != NULL && priv->stop != NULL)
		priv->stop(dev);
	return;
}

void hi_net_dev_enable(struct udevice *dev)
{
	struct clk_bulk clks;
	struct reset_ctl_bulk resets;

	if (clk_get_bulk(dev, &clks))
		return;
	clk_enable_bulk(&clks);

	if (reset_get_bulk(dev, &resets))
		return;
	reset_assert_bulk(&resets);
	reset_deassert_bulk(&resets);
	mdelay(1);
	return;
}

static void hi_net_dev_probe(struct udevice *dev, uint32_t *flag)
{
	int ret;
	if (*flag)
		return;
	*flag = 1;
	hi_net_dev_enable(dev);
	ret = device_probe(dev);
	if (ret != 0)
		dev_err(dev, "%s probe err:%d\n", dev->name, ret);
	else
		dev_info(dev, "%s probe succ\n", dev->name);
	return;
}

static void hi_net_mdio_dev_probe(struct udevice *mac_dev)
{
	struct hi_net_mac_priv *priv = dev_get_priv(mac_dev);
	struct hi_net_mdio_priv *mdio_priv;
	struct hi_net_dev_list *pos;
	if (priv == NULL) {
		dev_err(mac_dev, "%s priv is null.\n", mac_dev->name);
		return;
	}
	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_MDIO)
			continue;
		if (dev_ofnode(pos->dev).np == priv->mdio_node.np) {
			hi_net_dev_probe(pos->dev, &pos->flag);
			mdio_priv = dev_get_priv(pos->dev);
			if (mdio_priv == NULL)
				continue;
			priv->bus = mdio_priv->bus;
			return;
		}
	}
	priv->bus = mdio_alloc();
	dev_err(mac_dev, "%s no find mdio bus.\n", mac_dev->name);
	return;
}

static void hi_net_mii_dev_probe(void)
{
	struct hi_net_dev_list *pos;
	int ret;

	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_MII)
			continue;
		ret = device_probe(pos->dev);
		if (ret != 0)
			dev_err(pos->dev, "%s probe err:%d\n", pos->dev->name, ret);
		else
			dev_info(pos->dev, "%s probe succ\n", pos->dev->name);
	}
	return;
}

static void hi_net_nop_dev_probe(void)
{
	struct hi_net_dev_list *pos;

	list_for_each_entry(pos, &device_head_list, list) {
		if (pos->type != HI_NET_NOP)
			continue;
		hi_net_dev_probe(pos->dev, &pos->flag);
	}
	return;
}

static int hi_net_ops_dev_probe(struct udevice *dev)
{
	const struct driver *old_driver = *(struct driver **)(dev->driver + 1);

	hi_net_dev_enable(dev);
	if (old_driver != NULL && old_driver->probe != NULL)
		return old_driver->probe(dev);
	return 0;
}

static void hi_net_phy_init(struct udevice *mac_dev)
{
	struct hi_net_mac_priv *priv = dev_get_priv(mac_dev);
	static int phy_init = 0;

	if (priv == NULL) {
		dev_err(mac_dev, "priv is null\n");
		return;
	}
	/* phy driver register */
	if (phy_init == 0) {
		phy_init = 1;
		mdelay(HI_PHY_DEASSERT_DELAY);
		hi_phy_genius_init();
#ifdef SUPPORT_BROADCOM_PHY
		hi_phy_broadcom_init();
#endif
#ifdef SUPPORT_REALTEK_PHY
		hi_phy_realtek_init();
#endif
#ifdef SUPPORT_FHL_PHY
		hi_phy_fhl_init();
#endif
	}

	hi_mdio_precfg_phy(priv->bus, priv->mdio_node);

	/* phy connect: phy_reset() will be called */
	priv->phydev = phy_connect(priv->bus, priv->phy_addr, mac_dev, priv->phy_interface);
	if (priv->phydev == NULL) {
		dev_err(mac_dev, "%s no phy device\n", mac_dev->name);
		return;
	}

	if (priv->phy_max_speed != 0)
		phy_set_supported(priv->phydev, priv->phy_max_speed);

	priv->phydev->advertising = priv->phydev->supported;
	priv->phydev->autoneg = AUTONEG_ENABLE;

	/* phy config: specific phy config and auto-negotiation restart */
	phy_config(priv->phydev);
	return;
}

static void hi_net_mac_dev_probe(void)
{
	struct hi_net_mac_priv *priv;
	struct hi_net_dev_list *pos;

	list_for_each_entry(pos, &device_head_list, list) {
		if ((pos->type != HI_NET_MAC) || pos->flag > 0)
			continue;
		hi_net_dev_probe(pos->dev, &pos->flag);
		hi_net_mdio_dev_probe(pos->dev);

#ifdef CONFIG_PHYLIB
		/* init phy */
		hi_net_phy_init(pos->dev);
#endif
		priv = dev_get_priv(pos->dev);
		if (priv != NULL && priv->enable != NULL)
			priv->enable(pos->dev, 0);
	}
	return;
}

static int hi_net_probe(struct udevice *dev)
{
	int ret;

	hi_net_nop_dev_probe();
	hi_net_mac_dev_probe();
	hi_net_mii_dev_probe();
	ret = hi_net_ops_dev_probe(dev);
	if (ret)
		dev_err(dev, "%s probe err:%d\n", dev->name, ret);
	else
		dev_info(dev, "%s probe succ\n", dev->name);
	return ret;
}

static int hi_net_remove(struct udevice *dev)
{
	const struct driver *old_driver = *(struct driver **)(dev->driver + 1);

	if (old_driver != NULL && old_driver->remove != NULL)
		old_driver->remove(dev);
	dev_info(dev, "%s remove succ\n", dev->name);
	return 0;
}

/* api */
static const struct eth_ops hi_net_ops = {
	.start = hi_net_start,
	.send = hi_net_send,
	.recv = hi_net_recv,
	.free_pkt = hi_net_free_pkt,
	.stop = hi_net_stop,
	.write_hwaddr = hi_net_write_hwaddr,
};

static void hi_net_rep_drv(struct udevice *dev)
{
	struct driver *new_driver =
		(struct driver *)memalign(ARCH_DMA_MINALIGN, sizeof(struct driver) + sizeof(dev->driver));

	if (new_driver == NULL) {
		dev_err(dev, "%s memalign err\n", dev->name);
		return;
	}
	if (memcpy_s(new_driver, sizeof(struct driver), dev->driver, sizeof(struct driver))  != EOK) {
		free(new_driver);
		return;
	}
	new_driver->ops = &hi_net_ops;
	new_driver->probe = hi_net_probe;
	new_driver->remove = hi_net_remove;
	*(const struct driver **)(new_driver + 1) = dev->driver;
	dev->driver = new_driver;
	return;
}

uint32_t hi_net_get_port_bitmap(void)
{
	return g_net_port_bitmap;
}

static void hi_net_set_port_bitmap(struct udevice *dev)
{
	uint32_t port;

	dev_read_u32(dev, "port", &port);
	g_net_port_bitmap |= (1u << port);
	return;
}

void hi_net_dev_register(struct udevice *dev, enum hi_net_type type)
{
	struct hi_net_dev_list *dev_list =
		(struct hi_net_dev_list *)memalign(ARCH_DMA_MINALIGN, sizeof(struct hi_net_dev_list));

	if (dev_list == NULL) {
		dev_err(dev, "%s memalign err\n", dev->name);
		return;
	}
	dev_list->dev = dev;
	dev_list->flag = 0;
	dev_list->type = type;
	list_add_tail(&dev_list->list, &device_head_list);

	if (type == HI_NET_MAC)
		hi_net_set_port_bitmap(dev);

	if (type == HI_NET_OPS)
		hi_net_rep_drv(dev);
	return;
}
