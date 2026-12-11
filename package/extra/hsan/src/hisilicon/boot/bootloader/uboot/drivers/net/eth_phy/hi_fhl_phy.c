/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: Hisilicon FHL PHY Driver
 * Author: hsan
 * Create: 2024-7-1
 * History: 2024-7-1
 */
#include <common.h>
#include <phy.h>
#include <linux/delay.h>
#include <linux/bitmap.h>
#include <linux/netdevice.h>
#include "hi_bit.h"
#include "hi_comdef.h"
#include "hi_net_drv.h"

#define FHL_CPU_CTL                 0x180
#define FHL_GE_PK_CONTROL           8201
#define FHL_GE_PK_STATUS            8202
#define FHL_LINK_AN_STATUS          8209
#define FHL_STR_SIZE                64

#define FHL_PHY_MASK 0xffffff00
#define FHL_PHY_ID 0x20669b00
#define FHL_AN_GE_OFFSET            8192
#define FHL_ITCM0_END (0x10000 - 0x2)
#define FHL_ITCM1_END 0xc000
#define FHL_PATCH_RESET_TIME 50
#define FHL_PATCH_MAX_SIZE ((FHL_ITCM0_END + FHL_ITCM1_END) * 2)
#define MII_ADDR_C45		(1<<30)

enum fhl_devad_covert {
	FHL_ITCM0 = 8, // linux phy use 1-7 29 30 31
	FHL_ITCM1,
	FHL_DTCM,
	FHL_DBB_PCS0,
	FHL_DBB_PCS1,
	FHL_DBB_PCS2,
	FHL_DBB_PCS3,
	FHL_DBB_PMA_CH0,
	FHL_DBB_PMA_CH1,
	FHL_DBB_PMA_CH2,
	FHL_DBB_PMA_CH3,
	FHL_DBB_PMA_AD_MATCH,
	FHL_DBB_BASE_PAGE_PMA,
	FHL_DBB_BASE_PAGE_PCS,
	FHL_DBB_BASE_PAGE_AN,
	FHL_AFE_ANA_APBS,
	FHL_SGMII_APBS,
	FHL_CPU,
	FHL_TSENSOR_CTRL,
	FHL_WDT,
};

struct fhl_devad_record {
	uint16_t reg0;
	int32_t devad;
	int32_t devnum;
};

static struct fhl_devad_record g_fhl_devad_info[] = {
	/* reg0,  devad,     devnum */
	{0,      0,    0}, // pad
	{0,      1,    MDIO_MMD_PMAPMD},
	{0,      2,    MDIO_MMD_WIS},
	{0,      3,    MDIO_MMD_PCS},
	{0,      4,    MDIO_MMD_PHYXS},
	{0,      5,    MDIO_MMD_DTEXS},
	{0,      6,    MDIO_MMD_TC},
	{0,      7,    MDIO_MMD_AN},
	{1,      0,    FHL_ITCM0},
	{1,      1,    FHL_ITCM1},
	{1,      2,    FHL_DTCM},
	{1,      4,    FHL_DBB_PCS0},
	{1,      5,    FHL_DBB_PCS1},
	{1,      6,    FHL_DBB_PCS2},
	{1,      7,    FHL_DBB_PCS3},
	{1,      8,    FHL_DBB_PMA_CH0},
	{1,      9,    FHL_DBB_PMA_CH1},
	{1,      10,   FHL_DBB_PMA_CH2},
	{1,      11,   FHL_DBB_PMA_CH3},
	{1,      12,   FHL_DBB_PMA_AD_MATCH},
	{1,      20,   FHL_DBB_BASE_PAGE_PMA},
	{1,      21,   FHL_DBB_BASE_PAGE_PCS},
	{1,      22,   FHL_DBB_BASE_PAGE_AN},
	{1,      14,   FHL_AFE_ANA_APBS},
	{1,      15,   FHL_SGMII_APBS},
	{1,      16,   FHL_CPU},
	{1,      17,   FHL_TSENSOR_CTRL},
	{1,      18,   FHL_WDT},
	{0,      0,    0}, // pad
	{0,      29,   MDIO_MMD_C22EXT},
	{0,      30,   MDIO_MMD_VEND1},
	{0,      31,   MDIO_MMD_VEND2},
};

struct fhl_reg_record {
	uint32_t start;
	uint32_t end;
	int32_t devnum;
};

struct fhl_reg_record g_fhl_reg_tab[] = {
	/* start,     end,      devnum */
	{0x08000000, 0x0801FFFF, FHL_ITCM0},
	{0x08020000, 0x08037FFF, FHL_ITCM1},
	{0x08400000, 0x0840BFFF, FHL_DTCM},
	{0x10000000, 0x1000FFFF, MDIO_MMD_PMAPMD},
	{0x10010000, 0x1001FFFF, MDIO_MMD_PCS},
	{0x10020000, 0x1002FFFF, MDIO_MMD_AN},
	{0x11000000, 0x1101FFFF, FHL_DBB_PCS0},
	{0x11020000, 0x1103FFFF, FHL_DBB_PCS1},
	{0x11040000, 0x1105FFFF, FHL_DBB_PCS2},
	{0x11060000, 0x1107FFFF, FHL_DBB_PCS3},
	{0x11080000, 0x1109FFFF, FHL_DBB_PMA_CH0},
	{0x110A0000, 0x110BFFFF, FHL_DBB_PMA_CH1},
	{0x110C0000, 0x110DFFFF, FHL_DBB_PMA_CH2},
	{0x110E0000, 0x110FFFFF, FHL_DBB_PMA_CH3},
	{0x11100000, 0x1111FFFF, FHL_DBB_PMA_AD_MATCH},
	{0x11120000, 0x1112FFFF, FHL_DBB_BASE_PAGE_PMA},
	{0x11130000, 0x1113FFFF, FHL_DBB_BASE_PAGE_PCS},
	{0x11140000, 0x1114FFFF, FHL_DBB_BASE_PAGE_AN},
	{0x12000000, 0x1201FFFF, FHL_AFE_ANA_APBS},
	{0x13000000, 0x1301FFFF, FHL_SGMII_APBS},
	{0x14000000, 0x14000FFF, FHL_CPU},
	{0x14001000, 0x140017FF, FHL_CPU},
	{0x14010000, 0x140101FF, FHL_CPU},
	{0x15000000, 0x15000FFF, FHL_TSENSOR_CTRL},
	{0x15001000, 0x15001FFF, FHL_TSENSOR_CTRL},
	{0x15002000, 0x15002FFF, FHL_TSENSOR_CTRL},
	{0x15800000, 0x15800FFF, FHL_WDT},
	{0x15801000, 0x15801FFF, FHL_WDT},
	{0x15802000, 0x15802FFF, FHL_WDT},
	{0x15803000, 0x15803FFF, FHL_WDT},
	{0x15804000, 0x15807FFF, FHL_WDT},
	{0x15808000, 0x15808FFF, FHL_WDT},
	{0x15809000, 0x15809FFF, FHL_WDT},
	{0x1580A000, 0x1580A7FF, FHL_WDT},
};

const static uint8_t g_firmware_20669b00[] = {
#include "hi_ephy_20669b00.bin"
};

const struct fhl_firmware {
	uint32_t phy_id;
	uint32_t hwver;
	const uint8_t *firmware;
	uint32_t size;
} g_fhl_firmware = {0x20669b00, 0, g_firmware_20669b00, sizeof(g_firmware_20669b00)};

static void fhl_config_mdio(struct phy_device *phydev, uint16_t val)
{
	phydev->bus->write(phydev->bus, phydev->addr, MDIO_MMD_VEND2, 0, val);
	phydev->bus->write(phydev->bus, phydev->addr, MDIO_MMD_VEND2, 1, 0);
}

static void fhl_dfx_dump_reg(struct phy_device *phydev);

static int32_t fhl_read_mmd(struct phy_device *phydev, int32_t devnum, int32_t regnum)
{
	if (devnum < 0 || devnum >= hi_array_size(g_fhl_devad_info))
		return -EINVAL;
	fhl_config_mdio(phydev, g_fhl_devad_info[devnum].reg0);
	if (g_fhl_devad_info[devnum].devad == 0) {
		regnum |= MII_ADDR_C45;
	}
	if (devnum == 0x1c) {
		fhl_dfx_dump_reg(phydev);
	}
	return phydev->bus->read(phydev->bus, phydev->addr,
				  g_fhl_devad_info[devnum].devad, regnum);
}

static int32_t fhl_write_mmd(struct phy_device *phydev, int32_t devnum, int32_t regnum, uint16_t val)
{
	if (devnum < 0 || devnum >= hi_array_size(g_fhl_devad_info))
		return -EINVAL;
	fhl_config_mdio(phydev, g_fhl_devad_info[devnum].reg0);
	if (g_fhl_devad_info[devnum].devad == 0) {
		regnum |= MII_ADDR_C45;
	}
	return phydev->bus->write(phydev->bus, phydev->addr,
				   g_fhl_devad_info[devnum].devad, regnum, val);
}

static uint32_t fhl_read(struct phy_device *phydev, int32_t devnum, uint16_t addr)
{
	uint32_t val;

	if (devnum < 0 || devnum >= hi_array_size(g_fhl_devad_info))
		return -EINVAL;

	fhl_config_mdio(phydev, g_fhl_devad_info[devnum].reg0);
	if (devnum == MDIO_MMD_PMAPMD || devnum == MDIO_MMD_PCS || devnum == MDIO_MMD_AN ||
	    devnum == FHL_DBB_BASE_PAGE_PMA || devnum == FHL_DBB_BASE_PAGE_PCS || devnum == FHL_DBB_BASE_PAGE_AN) {
		val = (uint32_t)phydev->bus->read(phydev->bus, phydev->addr,
						   g_fhl_devad_info[devnum].devad, addr / 0x2);
	} else {
		val = (uint32_t)phydev->bus->read(phydev->bus, phydev->addr, g_fhl_devad_info[devnum].devad, addr);
		val |= (uint32_t)phydev->bus->read(phydev->bus, phydev->addr, g_fhl_devad_info[devnum].devad,
					  addr + 1) << 16; /* high 16 bit */
	}

	return val;
}

static void fhl_write(struct phy_device *phydev, int32_t devnum, uint16_t addr, uint32_t val)
{
	if (devnum < 0 || devnum >= hi_array_size(g_fhl_devad_info))
		return;

	fhl_config_mdio(phydev, g_fhl_devad_info[devnum].reg0);
	if (devnum == MDIO_MMD_PMAPMD || devnum == MDIO_MMD_PCS || devnum == MDIO_MMD_AN ||
	    devnum == FHL_DBB_BASE_PAGE_PMA || devnum == FHL_DBB_BASE_PAGE_PCS || devnum == FHL_DBB_BASE_PAGE_AN) {
		phydev->bus->write(phydev->bus, phydev->addr, g_fhl_devad_info[devnum].devad,
				    addr / 0x2, (uint16_t)val);
	} else {
		phydev->bus->write(phydev->bus, phydev->addr, g_fhl_devad_info[devnum].devad,
				    addr, (uint16_t)val);
		phydev->bus->write(phydev->bus, phydev->addr, g_fhl_devad_info[devnum].devad,
				    addr + 1, (uint16_t)(val >> 16)); /* high 16 bit */
	}
}

static uint16_t fhladdr_covert_mdioaddr(uint32_t fhl_addr, int32_t devnum_id)
{
	uint16_t addr;
	uint32_t offset;

	offset = g_fhl_reg_tab[devnum_id].start & 0xffff;
	addr = (fhl_addr - g_fhl_reg_tab[devnum_id].start + offset) / 0x2;
	return addr;
}

static void fhl_print_regval(uint32_t devad, uint32_t reg, struct phy_device *phydev)
{
	uint32_t val;
	uint16_t addr;
	int32_t devnum = g_fhl_reg_tab[devad].devnum;

	addr = fhladdr_covert_mdioaddr(reg, devad);
	val = fhl_read(phydev, devnum, addr);

	if (devnum == MDIO_MMD_PMAPMD || devnum == MDIO_MMD_PCS || devnum == MDIO_MMD_AN ||
	    devnum == FHL_DBB_BASE_PAGE_PMA || devnum == FHL_DBB_BASE_PAGE_PCS || devnum == FHL_DBB_BASE_PAGE_AN)
		pr_info(" %04x", val);
	else
		pr_info(" %08x", val);
}

static void fhl_dfx_show_reg(uint32_t start, uint32_t end, struct phy_device *phydev)
{
	uint32_t i;
	uint32_t row = 0;
	uint32_t addr;

	for (i = 0; i < hi_array_size(g_fhl_reg_tab); ++i) {
		if (start >= g_fhl_reg_tab[i].start && end <= g_fhl_reg_tab[i].end) {
			row = i;
			break;
		}
	}
	if (row == hi_array_size(g_fhl_reg_tab)) {
		pr_err("invalid reg start:0x%08x, end:0x%08x\n,", start, end);
		return;
	}

	for (addr = start; addr <= end; addr += 0x4) {
		if ((addr % 0x10) == 0)
			pr_info("\n0x%08x:", addr);
		fhl_print_regval(row, addr, phydev);
	}
}

static void fhl_dfx_dump_reg(struct phy_device *phydev)
{
	uint32_t i;
	uint32_t item;
	const struct fhl_reg {
		uint32_t start;
		uint32_t end;
	} phyreg[] = {
		{0x10020000, 0x1002006c},
		{0x10020080, 0x10020084},
		{0x100200f0, 0x10020104},
		{0x10028000, 0x100281ac},
		{0x10000000, 0x1000003c},
		{0x10000050, 0x1000005c},
		{0x10000200, 0x1000024c},
		{0x10008000, 0x10008080},
		{0x10010000, 0x10010058},
		{0x10010080, 0x10010084},
		{0x10018000, 0x10018050},
		{0x14000100, 0x1400010c},
		{0x08400000, 0x08400bfc},
		{0x15802a40, 0x15802a40},
		{0x13018000, 0x1301810c},
	};

	if (phydev == NULL)
		return;
	pr_info("--------- dump port phy reg ---------\n");

	item = hi_array_size(phyreg);
	for (i = 0; i < item; i++)
		fhl_dfx_show_reg(phyreg[i].start, phyreg[i].end, phydev);
	pr_info("\n");
}

int fhl_c45_an_disable_aneg(struct phy_device *phydev)
{
	return phy_clear_bits_mmd(phydev, MDIO_MMD_AN, MDIO_CTRL1,
				  MDIO_AN_CTRL1_ENABLE | MDIO_AN_CTRL1_RESTART);
}

#define LINK_MODE_10baseT_Half_BIT 0
#define LINK_MODE_10baseT_Full_BIT 1
#define LINK_MODE_100baseT_Half_BIT 2
#define LINK_MODE_100baseT_Full_BIT 3
#define LINK_MODE_1000baseT_Half_BIT 4
#define LINK_MODE_1000baseT_Full_BIT 5
#define LINK_MODE_10000baseT_Full_BIT 12
#define LINK_MODE_Pause_BIT 13
#define LINK_MODE_2500baseT_Full_BIT 47
#define LINK_MODE_5000baseT_Full_BIT 48
#define LINK_MODE_Asym_Pause_BIT 14
#define LINK_MODE_MASK_NBITS 92
#define SPEED_5000		5000

#define MDIO_AN_10GBT_CTRL_ADV2_5G	0x0080 /* Advertise 2.5GBASE-T */
#define MDIO_AN_10GBT_CTRL_ADV5G	0x0100 /* Advertise 5GBASE-T */
#define MDIO_AN_10GBT_CTRL_ADV10G	0x1000 /* Advertise 10GBASE-T */
#define MDIO_CTRL1_SPEED2_5G		(MDIO_CTRL1_SPEEDSELEXT | 0x18)
#define MDIO_CTRL1_SPEED5G			(MDIO_CTRL1_SPEEDSELEXT | 0x1c)
#define MDIO_CTRL1_SPEED10G			(MDIO_CTRL1_SPEEDSELEXT | 0x00)
#define MDIO_PMA_CTRL2_2_5GBT		0x0030 /* 2.5GBaseT type */
#define MDIO_PMA_CTRL2_5GBT			0x0031 /* 5GBaseT type */
#define MDIO_PMA_CTRL2_10GBT		0x0009 /* 10GBASE-T type */
static int fhl_c45_get_speed_ctrl(struct phy_device *phydev, int *ctrl1, int *ctrl2)
{
	*ctrl1 = phy_read_mmd(phydev, MDIO_MMD_PMAPMD, MDIO_CTRL1);
	if (*ctrl1 < 0)
		return *ctrl1;

	*ctrl2 = phy_read_mmd(phydev, MDIO_MMD_PMAPMD, MDIO_CTRL2);
	if (*ctrl2 < 0)
		return *ctrl2;

	*ctrl1 &= ~MDIO_CTRL1_SPEEDSEL;
	*ctrl2 &= ~(MDIO_PMA_CTRL2_TYPE | 0x30);
	return 0;
}

static int fhl_c45_set_speed_ctrl1(struct phy_device *phydev, int *ctrl1)
{
	int ret;
	switch (phydev->speed) {
	case SPEED_10:
		break;
	case SPEED_100:
		*ctrl1 |= MDIO_PMA_CTRL1_SPEED100;
		break;
	case SPEED_1000:
		*ctrl1 |= MDIO_PMA_CTRL1_SPEED1000;
		break;
	case SPEED_2500:
		*ctrl1 |= MDIO_CTRL1_SPEED2_5G;
		break;
	case SPEED_5000:
		*ctrl1 |= MDIO_CTRL1_SPEED5G;
		break;
	case SPEED_10000:
		*ctrl1 |= MDIO_CTRL1_SPEED10G;
		break;
	default:
		return -EINVAL;
	}
	ret = phy_write_mmd(phydev, MDIO_MMD_PMAPMD, MDIO_CTRL1, *ctrl1);
	if (ret < 0)
		return ret;
	return 0;
}

static int fhl_c45_set_speed_ctrl2(struct phy_device *phydev, int *ctrl2)
{
	int ret;
	switch (phydev->speed) {
	case SPEED_10:
		*ctrl2 |= MDIO_PMA_CTRL2_10BT;
		break;
	case SPEED_100:
		*ctrl2 |= MDIO_PMA_CTRL2_100BTX;
		break;
	case SPEED_1000:
		*ctrl2 |= MDIO_PMA_CTRL2_1000BT;
		break;
	case SPEED_2500:
		*ctrl2 |= MDIO_PMA_CTRL2_2_5GBT;
		break;
	case SPEED_5000:
		*ctrl2 |= MDIO_PMA_CTRL2_5GBT;
		break;
	case SPEED_10000:
		*ctrl2 |= MDIO_PMA_CTRL2_10GBT;
		break;
	default:
		return -EINVAL;
	}
	ret = phy_write_mmd(phydev, MDIO_MMD_PMAPMD, MDIO_CTRL2, *ctrl2);
	if (ret < 0)
		return ret;
	return 0;
}

static int fhl_c45_pma_setup_forced(struct phy_device *phydev)
{
	int ctrl1, ctrl2, ret;
	/* Half duplex is not supported */
	if (phydev->duplex != DUPLEX_FULL)
		return -EINVAL;
	ret = fhl_c45_get_speed_ctrl(phydev, &ctrl1, &ctrl2);
	if (ret < 0)
		return ret;
	ret = fhl_c45_set_speed_ctrl1(phydev, &ctrl1);
	if (ret < 0)
		return ret;
	ret = fhl_c45_set_speed_ctrl2(phydev, &ctrl2);
	if (ret < 0)
		return ret;
	return fhl_c45_an_disable_aneg(phydev);
}

static int fhl_c45_restart_aneg(struct phy_device *phydev)
{
	return phy_set_bits_mmd(phydev, MDIO_MMD_AN, MDIO_CTRL1,
				MDIO_AN_CTRL1_ENABLE | MDIO_AN_CTRL1_RESTART);
}

static int bitmap_and(unsigned int *dst, const unsigned int *src1,
			const unsigned int *src2, unsigned int nbits)
{
	return (*dst = *src1 & *src2 & BITMAP_LAST_WORD_MASK(nbits)) != 0;
}

static u32 linkmode_adv_to_mii_adv_t(unsigned int *advertising)
{
	u32 result = 0;

	if (test_bit(LINK_MODE_10baseT_Half_BIT, advertising))
		result |= ADVERTISE_10HALF;
	if (test_bit(LINK_MODE_10baseT_Full_BIT, advertising))
		result |= ADVERTISE_10FULL;
	if (test_bit(LINK_MODE_100baseT_Half_BIT, advertising))
		result |= ADVERTISE_100HALF;
	if (test_bit(LINK_MODE_100baseT_Full_BIT, advertising))
		result |= ADVERTISE_100FULL;
	if (test_bit(LINK_MODE_Pause_BIT, advertising))
		result |= ADVERTISE_PAUSE_CAP;
	if (test_bit(LINK_MODE_Asym_Pause_BIT, advertising))
		result |= ADVERTISE_PAUSE_ASYM;

	return result;
}

static u32 linkmode_adv_to_mii_10gbt_adv_t(unsigned int *advertising)
{
	u32 result = 0;

	if (test_bit(LINK_MODE_2500baseT_Full_BIT,
			      advertising))
		result |= MDIO_AN_10GBT_CTRL_ADV2_5G;
	if (test_bit(LINK_MODE_5000baseT_Full_BIT,
			      advertising))
		result |= MDIO_AN_10GBT_CTRL_ADV5G;
	if (test_bit(LINK_MODE_10000baseT_Full_BIT,
			      advertising))
		result |= MDIO_AN_10GBT_CTRL_ADV10G;

	return result;
}

static int phy_modify_mmd_changed(struct phy_device *phydev, int devad, u32 regnum,
			     u16 mask, u16 set)
{
	int ret;

	ret = phy_clear_bits_mmd(phydev, devad, regnum, mask);
	if (ret < 0)
		return ret;
	return phy_set_bits_mmd(phydev, devad, regnum, set);
}

static int32_t fhl_write_firmware(struct phy_device *phydev, const uint8_t *data, uint32_t size)
{
	int32_t devad = FHL_ITCM0;
	int32_t reg = 0;
	uint16_t val = 0;
	uint32_t i = 0;

	if (data == NULL) {
		pr_err("patch is null!\n");
		return -EINVAL;
	}

	if (size > FHL_PATCH_MAX_SIZE) {
		pr_err("phy_patch over max len: please check patch!\n");
		return -EINVAL;
	}

	fhl_config_mdio(phydev, g_fhl_devad_info[devad].reg0);
	
	while (i < size) {
		if (g_fhl_devad_info[devad].devad == 0) {
			reg |= MII_ADDR_C45;
		}

		val = (data[i + 1] << 0x8) + data[i];
		phydev->bus->write(phydev->bus, phydev->addr, g_fhl_devad_info[devad].devad, reg, val); /* low 16 bit */

		val = (data[i + 0x3] << 0x8) + data[i + 0x2];
		phydev->bus->write(phydev->bus, phydev->addr, g_fhl_devad_info[devad].devad, reg + 1, val); /* high 16 bit */

		i += 0x4;
		if ((reg & 0xffff) == FHL_ITCM0_END) { /* have writen 128kB (0x10000 * 2B), begin write devad 1, reset reg 0 */
			devad = FHL_ITCM1;
			reg = 0;
		} else {
			reg += 0x2;
		}
	}

	return 0;
}

static void fhl_load_firmware(struct phy_device *phydev)
{
	int32_t result;
	if (g_fhl_firmware.phy_id == phydev->phy_id) {
		result = fhl_write_firmware(phydev, g_fhl_firmware.firmware, g_fhl_firmware.size);
		if (result < 0) {
			pr_err("fhl_load_firmware write firmware fail\n");
			return;
		}
	} else {
		pr_err("Patch file not found %#x\n", phydev->phy_id);
	}
	return;
}

static void fhl_ctrl_cpu_wait(struct phy_device *phydev, uint32_t enable)
{
	uint32_t val;

	val = fhl_read(phydev, FHL_CPU, FHL_CPU_CTL);
	if (enable)
		fhl_write(phydev, FHL_CPU, FHL_CPU_CTL, (val & ~HI_BIT04_1) | HI_BIT04_1);
	else
		fhl_write(phydev, FHL_CPU, FHL_CPU_CTL, val & ~HI_BIT04_1);
}

static int fhl_startup(struct phy_device *phydev)
{
	int32_t val = 0;
	uint32_t speed_bit = 2;

	val = phy_read_mmd(phydev, MDIO_MMD_AN, FHL_LINK_AN_STATUS);
	if (val < 0)
		return val;
	if (((uint32_t)val & MDIO_STAT1_LSTATUS))
		phydev->link = 1;
	else
		phydev->link = 0;
	phydev->duplex = (int32_t)hi_bit_get((uint32_t)val, HI_BIT01_1);

	speed_bit = hi_bits_get(val, 0x3, 0x3); /* bit3-bit5:start bit3,len is 3 */
	if (speed_bit == 0x3)
		phydev->speed = SPEED_2500;
	else if (speed_bit == 0x2)
		phydev->speed = SPEED_1000;
	else if (speed_bit == 1)
		phydev->speed = SPEED_100;
	else if (speed_bit == 0)
		phydev->speed = SPEED_10;

	if (phydev->link == 1)
		return 0;
	else
		return 1;
}

static int32_t fhl_probe(struct phy_device *phydev)
{
	phydev->flags |= PHY_FLAG_BROKEN_RESET;
	fhl_ctrl_cpu_wait(phydev, 1);
	fhl_load_firmware(phydev);
	fhl_ctrl_cpu_wait(phydev, 0);
	mdelay(FHL_PATCH_RESET_TIME);
	return 0;
}

static void fhl_set_duplex(struct phy_device *phydev)
{
	if (phydev->autoneg == AUTONEG_DISABLE && phydev->duplex == DUPLEX_HALF)
		phy_clear_bits_mmd(phydev, MDIO_MMD_AN, FHL_AN_GE_OFFSET + MII_BMCR, BMCR_FULLDPLX);
	else
		phy_set_bits_mmd(phydev, MDIO_MMD_AN, FHL_AN_GE_OFFSET + MII_BMCR, BMCR_FULLDPLX);
}

static int32_t fhl_c45_setup_forced(struct phy_device *phydev)
{
	int32_t duplex = phydev->duplex;
	int32_t result;

	phydev->duplex = DUPLEX_FULL;
	result = fhl_c45_pma_setup_forced(phydev);
	if (result < 0)
		return result;
	phydev->duplex = duplex;
	fhl_set_duplex(phydev);
	return result;
}

static int32_t fhl_advertise_1000m_ability(struct phy_device *phydev)
{
	uint16_t advertise = 0;

	if (test_bit(LINK_MODE_1000baseT_Half_BIT, &phydev->advertising))
		advertise |= ADVERTISE_1000HALF;
	if (test_bit(LINK_MODE_1000baseT_Full_BIT, &phydev->advertising))
		advertise |= ADVERTISE_1000FULL;
	return phy_modify_mmd_changed(phydev, MDIO_MMD_AN, FHL_GE_PK_CONTROL,
				      ADVERTISE_1000FULL | ADVERTISE_1000HALF, advertise);
}

static int fhl_c45_advertise_mii_ability(struct phy_device *phydev)
{
	uint16_t adv;

	adv = (uint16_t)linkmode_adv_to_mii_adv_t(&phydev->advertising);
	return phy_modify_mmd_changed(phydev, MDIO_MMD_AN, MDIO_AN_ADVERTISE,
				     ADVERTISE_ALL | ADVERTISE_100BASE4 |
				     ADVERTISE_PAUSE_CAP | ADVERTISE_PAUSE_ASYM,
				     adv);
}

static int fhl_c45_advertise_10gbt_ability(struct phy_device *phydev)
{
	uint16_t adv;

	adv = linkmode_adv_to_mii_10gbt_adv_t(&phydev->advertising);
	return phy_modify_mmd_changed(phydev, MDIO_MMD_AN, MDIO_AN_10GBT_CTRL,
				     MDIO_AN_10GBT_CTRL_ADV10G |
				     MDIO_AN_10GBT_CTRL_ADV5G |
				     MDIO_AN_10GBT_CTRL_ADV2_5G, adv);
}

static int32_t fhl_c45_config_aneg(struct phy_device *phydev)
{
	int32_t ret;

	fhl_set_duplex(phydev);
	ret = fhl_advertise_1000m_ability(phydev);
	if (ret < 0)
		return ret;
	bitmap_and(&phydev->advertising, &phydev->advertising,
		     &phydev->supported, LINK_MODE_MASK_NBITS);
	/* config 100m/10m ability */
	ret = fhl_c45_advertise_mii_ability(phydev);
	if (ret < 0)
		return ret;
	/* config 2500m ability */
	ret = fhl_c45_advertise_10gbt_ability(phydev);
	if (ret < 0)
		return ret;
	return fhl_c45_restart_aneg(phydev);
}

static int32_t fhl_config_aneg(struct phy_device *phydev)
{
	if (phydev->autoneg == AUTONEG_DISABLE)
		return fhl_c45_setup_forced(phydev);
	else
		return fhl_c45_config_aneg(phydev);
}

static struct phy_driver fhl_phy_driver = {
	.name = "fhl Phy",
	.uid = FHL_PHY_ID,
	.mask = FHL_PHY_MASK,
	.probe = fhl_probe,
	.features = (PHY_GBIT_FEATURES & (~BIT(0))),
	.config = fhl_config_aneg,
	.read_mmd = fhl_read_mmd,
	.write_mmd = fhl_write_mmd,
	.startup = fhl_startup,
};

void hi_phy_fhl_init(void)
{
	phy_register(&fhl_phy_driver);
}