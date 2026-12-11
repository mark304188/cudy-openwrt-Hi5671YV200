/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: broadcom phy drivers
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#include <common.h>
#include <phy.h>
#include "hi_net_drv.h"

#define PHY_BCM54219_EXTREG_ADDR 0x1E
#define PHY_BCM54219_EXTREG_DATA 0x1F
#define BCM54219_ID_MASK 0xfffffff0
#define BCM54219_PHY_ID 0x600d8595
#define BCM54219_RGMII_TO_COPPER 0x021
#define BCM54219_RGMII_TO_COPPER_MASK 0xfff9
#define BCM54219_RGMII_MODE 0x02f
#define BCM54219_RGMII_MODE_MASK 0x0080
#define BCM54219_RGMII_HSTL 0x810
#define BCM54219_RGMII_HSTL_MASK 0x3
#define BCM54219_RGMII_RX_DELAY 0x02f
#define BCM54219_RGMII_DISABLE_RX_DELAY_MASK 0xfeff
#define BCM54219_RGMII_ENABLE_RXC_DELAY_MASK 0x100

static int bcm54219_extread(struct phy_device *phydev, int addr, int devad, int reg)
{
	phy_write(phydev, MDIO_DEVAD_NONE, PHY_BCM54219_EXTREG_ADDR, reg);

	return phy_read(phydev, MDIO_DEVAD_NONE, PHY_BCM54219_EXTREG_DATA);
}

static int bcm54219_extwrite(struct phy_device *phydev, int addr, int devad, int reg, u16 val)
{
	phy_write(phydev, MDIO_DEVAD_NONE, PHY_BCM54219_EXTREG_ADDR, reg);

	return phy_write(phydev, MDIO_DEVAD_NONE, PHY_BCM54219_EXTREG_DATA, val);
}

static int bcm54219_config(struct phy_device *phydev)
{
	unsigned short data;

	/* reset the PHY */
	data = (uint16_t)phy_read(phydev, MDIO_DEVAD_NONE, MII_BMCR);
	data |= BMCR_RESET;
	phy_write(phydev, MDIO_DEVAD_NONE, MII_BMCR, data);

	/* mode control [0:15]: RGMII to copper */
	data = (uint16_t)bcm54219_extread(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_TO_COPPER);
	data &= BCM54219_RGMII_TO_COPPER_MASK;
	bcm54219_extwrite(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_TO_COPPER, data);

	/* copper miscellaneous control [7]: RGMII mode */
	data = (uint16_t)bcm54219_extread(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_MODE);
	data |= BCM54219_RGMII_MODE_MASK;
	bcm54219_extwrite(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_MODE, data);

	/* top level configuration [0:1]: RGMII 1.8V HSTL */
	data = (uint16_t)bcm54219_extread(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_HSTL);
	data = BCM54219_RGMII_HSTL_MASK;
	bcm54219_extwrite(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_HSTL, data);

	/* copper miscellaneous control [8]: disable internal RXC delay */
	data = (uint16_t)bcm54219_extread(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_RX_DELAY);
	data &= BCM54219_RGMII_DISABLE_RX_DELAY_MASK;
	bcm54219_extwrite(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_RX_DELAY, data);

	/* restart auto-negotiation */
	data = (uint16_t)phy_read(phydev, MDIO_DEVAD_NONE, MII_BMCR);
	data |= BMCR_ANRESTART;
	phy_write(phydev, MDIO_DEVAD_NONE, MII_BMCR, data);

	/* copper miscellaneous control [8]: enable internal RXC delay */
	data = (uint16_t)bcm54219_extread(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_RX_DELAY);
	data |= BCM54219_RGMII_ENABLE_RXC_DELAY_MASK;
	bcm54219_extwrite(phydev, 0, MDIO_DEVAD_NONE, BCM54219_RGMII_RX_DELAY, data);

	/* power up */
	data = (uint16_t)phy_read(phydev, MDIO_DEVAD_NONE, MII_BMCR);
	data &= ~BMCR_PDOWN;
	phy_write(phydev, MDIO_DEVAD_NONE, MII_BMCR, data);

	/* config capability and restart auto-negotiation */
	genphy_config(phydev);

	return 0;
}

static struct phy_driver bcm54219_phy_driver = {
	.name = "Broadcom 54219 GPHY",
	.uid = BCM54219_PHY_ID,
	.mask = BCM54219_ID_MASK,
	.features = PHY_GBIT_FEATURES,
	.config = &bcm54219_config,
	.shutdown = &genphy_shutdown,
	.readext = &bcm54219_extread,
	.writeext = &bcm54219_extwrite,
};

void hi_phy_broadcom_init(void)
{
	phy_register(&bcm54219_phy_driver);
}