/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: ether net drv api
 * Author: hsan
 * Create: 2022-04-11
 * History: 2022-04-11 code init
 */

#ifndef HI_NET_DRV_H
#define HI_NET_DRV_H

#include <dm/device.h>
#include <miiphy.h>
#include <asm/io.h>

enum hi_net_type {
	HI_NET_OPS = 0,
	HI_NET_MDIO,
	HI_NET_MII,
	HI_NET_NOP,
	HI_NET_MAC,
	HI_NET_BUTT,
};

/* PIE/PCU */
struct hi_net_ops_priv {
	/* ops */
	int32_t (*send)(struct udevice *dev, void *packet, uint32_t length);
	int32_t (*recv)(struct udevice *dev, int flags, uchar **packetp);
	int32_t (*free_pkt)(struct udevice *dev, uchar *packet, uint32_t length);
	int32_t (*start)(struct udevice *dev);
	void (*stop)(struct udevice *dev);
};

/* mdio */
struct hi_net_mdio_priv {
	struct mii_dev *bus;
};

/* mii */
struct hi_net_mii_priv {
	void (*config)(struct udevice *dev, int speed, int duplex);
};

/* mac */
struct hi_net_mac_priv {
	void (*enable)(struct udevice *dev, uint32_t enable);
	void (*config)(struct udevice *dev, int speed, int duplex);

	/* phy */
	int phy_addr;
	phy_interface_t phy_interface;
	int phy_max_speed;

	/* mdio */
	ofnode mdio_node;

	/* net use */
	struct phy_device *phydev;
	struct mii_dev *bus;
};

void hi_net_dev_register(struct udevice *dev, enum hi_net_type type);
void hi_net_dev_enable(struct udevice *dev);
void hi_mdio_precfg_phy(struct mii_dev *bus, ofnode mdio_node);
uint32_t hi_net_get_port_bitmap(void);

/* ge phy */
void hi_phy_genius_init(void);
#ifdef SUPPORT_BROADCOM_PHY
void hi_phy_broadcom_init(void);
#endif
#ifdef SUPPORT_REALTEK_PHY
void hi_phy_realtek_init(void);
#endif
#ifdef SUPPORT_FHL_PHY
void hi_phy_fhl_init(void);
#endif

#define hi_net_write(addr, var) hi_reg_write(addr, var)
#define hi_net_read(addr, var) hi_reg_read(addr, *(var))

#define hi_net_write32(addr, var) hi_net_write((addr), *((uint32_t *)&(var)))
#define hi_net_read32(addr, var) hi_net_read((addr), (uint32_t *)(var))

#endif
