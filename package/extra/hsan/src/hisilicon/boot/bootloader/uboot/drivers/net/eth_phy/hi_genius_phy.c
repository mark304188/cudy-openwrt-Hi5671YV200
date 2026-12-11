/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: hisilicon genius phy drivers
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#include <common.h>
#include <phy.h>
#include <linux/delay.h>
#include "hi_comdef.h"
#include "hi_net_drv.h"

#undef pr_fmt
#define pr_fmt(fmt) "[GEPHY]" fmt

#define HI_GENIUS_PHY_MASK 0xffffff00
#define HI_GENIUS_PHY_ID 0x20669a00

#define HI_PHY_EXPMD_REG 0x1d
#define HI_PHY_EXPMA_REG 0x1e

#define HI_PHY_VER_H 0x3802
#define HI_PHY_VER_L 0x3803

#define HI_PATCH_MIU 5
#define HI_PATCH_END 0x0
#define HI_PATCH_MORE 0xff
#define HI_PATCH_RESET_TIME 50  // MS

static uint32_t g_patch_ok_id[4] = {0};
static uint32_t g_phy_addr[] = {1, 2, 3, 4, 5};

const static uint8_t g_firmware_20669a02[] = {
#include "hi_ephy_20669a02.bin"
};
const static uint8_t g_firmware_20669a05[] = {
#include "hi_ephy_20669a05.bin"
};
const static uint8_t g_firmware_20669a09[] = {
#include "hi_ephy_20669a09.bin"
};
const static uint8_t g_firmware_20669a0b[] = {
#include "hi_ephy_20669a0b.bin"
};
const static uint8_t g_firmware_20669a0e[] = {
#include "hi_ephy_20669a0e.bin"
};
const static uint8_t g_firmware_20669a0f[] = {
#include "hi_ephy_20669a0f.bin"
};
const static uint8_t g_firmware_20669a22[] = {
#include "hi_ephy_20669a22.bin"
};
const static uint8_t g_firmware_20669a22_v100[] = {
#include "hi_ephy_20669a22v100.bin"
};
const static uint8_t g_firmware_20669a22_v200[] = {
#include "hi_ephy_20669a22v200.bin"
};

const struct phy_firmware {
	uint32_t phy_id;
	uint32_t hwver;
	const uint8_t *firmware;
	uint32_t size;
} g_phy_firmware[] = {
	{0x20669a02, 0, g_firmware_20669a02, sizeof(g_firmware_20669a02)},
	{0x20669a05, 0, g_firmware_20669a05, sizeof(g_firmware_20669a05)},
	{0x20669a09, 0, g_firmware_20669a09, sizeof(g_firmware_20669a09)},
	{0x20669a0b, 0, g_firmware_20669a0b, sizeof(g_firmware_20669a0b)},
	{0x20669a0e, 0, g_firmware_20669a0e, sizeof(g_firmware_20669a0e)},
	{0x20669a0f, 0, g_firmware_20669a0f, sizeof(g_firmware_20669a0f)},
	{0x20669a22, 0, g_firmware_20669a22, sizeof(g_firmware_20669a22)},
	{0x20669a22, 0x100, g_firmware_20669a22_v100, sizeof(g_firmware_20669a22_v100)},
	{0x20669a22, 0x200, g_firmware_20669a22_v200, sizeof(g_firmware_20669a22_v200)},
};

static int eth_phy_exwrite(struct phy_device *phydev, int addr, int devad, int reg, u16 val)
{
	phy_write(phydev, MDIO_DEVAD_NONE, HI_PHY_EXPMA_REG, reg);
	return phy_write(phydev, MDIO_DEVAD_NONE, HI_PHY_EXPMD_REG, val);
}

static int eth_phy_exread(struct phy_device *phydev, int addr, int devad, int reg)
{
	phy_write(phydev, MDIO_DEVAD_NONE, HI_PHY_EXPMA_REG, reg);
	return phy_read(phydev, MDIO_DEVAD_NONE, HI_PHY_EXPMD_REG);
}

static void eth_phy_all_port_down(struct mii_dev *bus)
{
	uint32_t i;
	uint32_t reg;

	for (i = 0; i < hi_array_size(g_phy_addr); i++) {
		reg = (uint32_t)bus->read(bus, g_phy_addr[i], MDIO_DEVAD_NONE, MII_BMCR);
		reg |= BMCR_PDOWN;
		bus->write(bus, g_phy_addr[i], MDIO_DEVAD_NONE, MII_BMCR, reg);
	}
	mdelay(HI_PATCH_RESET_TIME);
	return;
}

static int32_t eth_phy_write_firmware(struct phy_device *phydev, const uint8_t *data,
					uint32_t size)
{
	uint32_t ret, j, len;
	uint32_t i = 0;
	uint16_t addr;

	while ((i + HI_PATCH_MIU) < size) {
		addr = data[i++] << 0x8;
		addr |= data[i++];
		len = data[i++] << 0x8;
		len |= data[i++];

		if ((len == 0) || ((i + len) >= size)) {
			pr_err("phy_patch err index:0x%x len:0x%x size:0x%x please check date!\n", i, len, size);
			return -EINVAL;
		}

		for (j = 0; j < len; j++) {
			ret = (uint32_t)eth_phy_exwrite(phydev, MDIO_DEVAD_NONE, MDIO_DEVAD_NONE, addr++, data[i++]);
			if (ret != 0) {
				pr_err("phy_patch exwrite err ret=%u,id=0x%x,addr=0x%x\n", ret, (uint32_t)phydev->addr,
				       addr);
				return -EINVAL;
			}
		}

		if (data[i] == HI_PATCH_END)
			break;

		if (data[i] != HI_PATCH_MORE) {
			pr_err("phy_patch err flag:%u please check date!\n", data[i]);
			return -EINVAL;
		}

		i++;
	}

	if ((i + 1) != size) {
		pr_err("phy_patch err total_len:%u pass_len:%u please check date!\n", size, (i + 1));
		return -EINVAL;
	}
	return 0;
}

static void eth_phy_load_firmware(struct phy_device *phydev)
{
	int32_t ret;
	uint32_t i;
	uint32_t size;
	uint32_t hwver;
	const uint8_t *firmware = NULL;
	ofnode mdio_node = ofnode_by_compatible(ofnode_null(), "hsan,mdio");
	ret = ofnode_read_u32_array(mdio_node, "hwver", &hwver, sizeof(hwver) / sizeof(int32_t));
	if (ret < 0)
		hwver = 0;
	for (i = 0; i < hi_array_size(g_phy_firmware); i++) {
		if (g_phy_firmware[i].phy_id == phydev->phy_id && hwver == g_phy_firmware[i].hwver) {
			firmware = g_phy_firmware[i].firmware;
			size = g_phy_firmware[i].size;
			break;
		}
	}

	for (i = 0; i < hi_array_size(g_patch_ok_id); i++) {
		if (g_patch_ok_id[i] == 0) {
			g_patch_ok_id[i] = phydev->phy_id;
			break;
		}
	}

	if (firmware == NULL) {
		pr_err("Patch file not found 0x%x\n", phydev->phy_id);
		return;
	}

	ret = eth_phy_write_firmware(phydev, firmware, size);
	if (ret < 0)
		return;

	mdelay(HI_PATCH_RESET_TIME);
	return;
}

static int32_t eth_phy_firmware_need_load(const struct phy_device *phydev)
{
	uint32_t i;

	for (i = 0; i < hi_array_size(g_patch_ok_id); i++) {
		if (g_patch_ok_id[i] == phydev->phy_id)
			return 0;
	}
	return 1;
}

static int hi_genius_probe(struct phy_device *phydev)
{
	uint32_t ver = 0;

	if (eth_phy_firmware_need_load(phydev)) {
		eth_phy_all_port_down(phydev->bus);
		eth_phy_load_firmware(phydev);
		ver = (uint32_t)eth_phy_exread(phydev, MDIO_DEVAD_NONE, MDIO_DEVAD_NONE, HI_PHY_VER_H);
		ver = (ver << 0x8) | (uint32_t)eth_phy_exread(phydev, MDIO_DEVAD_NONE, MDIO_DEVAD_NONE, HI_PHY_VER_L);
		pr_info("Genius Phy hwVer:0x%x fwVer:0x%x\n", phydev->phy_id, ver);
		if (phydev->phy_id == 0x20669a0e)
			eth_phy_exwrite(phydev, MDIO_DEVAD_NONE, MDIO_DEVAD_NONE, 0x3181, 0x2);
	}
	return 0;
}

static struct phy_driver hi_genius_driver = {
	.name = "Hisilicon Genius Phy",
	.uid = HI_GENIUS_PHY_ID,
	.mask = HI_GENIUS_PHY_MASK,
	.features = PHY_GBIT_FEATURES,
	.probe = hi_genius_probe,
	.config = genphy_config,
	.shutdown = genphy_shutdown,
	.readext = eth_phy_exread,
	.writeext = eth_phy_exwrite,
};

void hi_phy_genius_init(void)
{
	phy_register(&hi_genius_driver);
}
