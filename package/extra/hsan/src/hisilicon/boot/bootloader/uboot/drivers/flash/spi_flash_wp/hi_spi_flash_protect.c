/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: file of flash write protect.
 * Author: Hisilicon
 * Create: 2021-05-07
 * History: 2021-05-08
 */

#include <common.h>
#include <nand.h>
#include <securec.h>
#include <hi_bit.h>
#include <hi_errno.h>
#include <hi_comdef.h>
#include <hi_fmc.h>
#include <hi_nand_drv.h>
#include <hi_spi_nor.h>
#include <hi_spi_flash_protect.h>
#include <linux/sizes.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/rawnand.h>
#include "hi_wp_private.h"

struct hi_spi_flash_wp_priv {
	struct hi_wp_range_descriptor *desc;
	int32_t num_entries;
};

static struct hi_spi_flash_wp_ids *g_spi_flash_dev = NULL;
static struct hi_spi_flash_wp_priv g_spi_flash_wp_priv;

/* spi nor */
static struct hi_wp_range_descriptor w25rq128_cmp0_ranges[] = {
	{ { X, X }, 0, { 0, 0 } }, /* NONE */
	{ { 0, 0 }, 0x1, { 0xfc0000, 0x100 * SZ_1K } }, /* Upper 1/64 */
	{ { 0, 0 }, 0x2, { 0xf80000, 0x200 * SZ_1K } }, /* Upper 1/32 */
	{ { 0, 0 }, 0x3, { 0xf00000, 0x400 * SZ_1K } }, /* Upper 1/16 */
	{ { 0, 0 }, 0x4, { 0xe00000, 0x800 * SZ_1K } }, /* Upper 1/8 */
	{ { 0, 0 }, 0x5, { 0xc00000, 0x1000 * SZ_1K } }, /* Upper 1/4 */
	{ { 0, 0 }, 0x6, { 0x800000, 0x2000 * SZ_1K } }, /* Upper 1/2 */
	{ { 0, 1 }, 0x1, { 0x000000, 0x100 * SZ_1K } }, /* Lower 1/64 */
	{ { 0, 1 }, 0x2, { 0x000000, 0x200 * SZ_1K } }, /* Lower 1/32 */
	{ { 0, 1 }, 0x3, { 0x000000, 0x400 * SZ_1K } }, /* Lower 1/16 */
	{ { 0, 1 }, 0x4, { 0x000000, 0x800 * SZ_1K } }, /* Lower 1/8 */
	{ { 0, 1 }, 0x5, { 0x000000, 0x1000 * SZ_1K } }, /* Lower 1/4 */
	{ { 0, 1 }, 0x6, { 0x000000, 0x2000 * SZ_1K } }, /* Lower 1/2 */
	{ { X, X }, 0x7, { 0x000000, 0x4000 * SZ_1K } }, /* ALL */
	{ { 1, 0 }, 0x1, { 0xfff000, 0x4 * SZ_1K } }, /* Upper 1/4096 */
	{ { 1, 0 }, 0x2, { 0xffe000, 0x8 * SZ_1K } }, /* Upper 1/2048 */
	{ { 1, 0 }, 0x3, { 0xffc000, 0x10 * SZ_1K } }, /* Upper 1/1024 */
	{ { 1, 0 }, 0x4, { 0xff8000, 0x20 * SZ_1K } }, /* Upper 1/512 */
	{ { 1, 0 }, 0x5, { 0xff8000, 0x20 * SZ_1K } }, /* Upper 1/512 */
	{ { 1, 1 }, 0x1, { 0x000000, 0x4 * SZ_1K } }, /* Lower 1/4096 */
	{ { 1, 1 }, 0x2, { 0x000000, 0x8 * SZ_1K } }, /* Lower 1/2048 */
	{ { 1, 1 }, 0x3, { 0x000000, 0x10 * SZ_1K } }, /* Lower 1/1024 */
	{ { 1, 1 }, 0x4, { 0x000000, 0x20 * SZ_1K } }, /* Lower 1/512 */
	{ { 1, 1 }, 0x5, { 0x000000, 0x20 * SZ_1K } }, /* Lower 1/512 */
};

static struct hi_wp_range_descriptor w25rq128_cmp1_ranges[] = {
	{ { X, X }, 0x0, { 0x000000, 0x10 * SZ_1M } }, /* ALL */
	{ { 0, 0 }, 0x1, { 0x000000, 0x3f00 * SZ_1K } }, /* Lower 63/64 */
	{ { 0, 0 }, 0x2, { 0x000000, 0x3e00 * SZ_1K } }, /* Lower 31/32 */
	{ { 0, 0 }, 0x3, { 0x000000, 0xf * SZ_1M } }, /* Lower 15/16 */
	{ { 0, 0 }, 0x4, { 0x000000, 0xe * SZ_1M } }, /* Lower 7/8 */
	{ { 0, 0 }, 0x5, { 0x000000, 0xc * SZ_1M } }, /* Lower 3/4 */
	{ { 0, 0 }, 0x6, { 0x000000, 0x8 * SZ_1M } }, /* Lower 1/2 */
	{ { 0, 1 }, 0x1, { 0x040000, 0x3f00 * SZ_1K } }, /* Upper 63/64 */
	{ { 0, 1 }, 0x2, { 0x080000, 0x3e00 * SZ_1K } }, /* Upper 31/32 */
	{ { 0, 1 }, 0x3, { 0x100000, 0xf * SZ_1M } }, /* Upper 15/16 */
	{ { 0, 1 }, 0x4, { 0x200000, 0xe * SZ_1M } }, /* Upper 7/8 */
	{ { 0, 1 }, 0x5, { 0x400000, 0xc * SZ_1M } }, /* Upper 3/4 */
	{ { 0, 1 }, 0x6, { 0x800000, 0x8 * SZ_1M } }, /* Upper 1/2 */
	{ { X, X }, 0x7, { 0x000000, 0 } }, /* NONE */
	{ { 1, 0 }, 0x1, { 0x000000, 0x3ffc * SZ_1K } }, /* Lower 4095/4096 */
	{ { 1, 0 }, 0x2, { 0x000000, 0x3ff8 * SZ_1K } }, /* Lower 2048/2048 */
	{ { 1, 0 }, 0x3, { 0x000000, 0x3ff0 * SZ_1K } }, /* Lower 1023/1024 */
	{ { 1, 0 }, 0x4, { 0x000000, 0x3fe0 * SZ_1K } }, /* Lower 511/512 */
	{ { 1, 0 }, 0x5, { 0x000000, 0x3fe0 * SZ_1K } }, /* Lower 511/512 */
	{ { 1, 1 }, 0x1, { 0x001000, 0x3ffc * SZ_1K } }, /* Upper 4095/4096 */
	{ { 1, 1 }, 0x2, { 0x002000, 0x3ff8 * SZ_1K } }, /* Upper 2047/2048 */
	{ { 1, 1 }, 0x3, { 0x004000, 0x3ff0 * SZ_1K } }, /* Upper 1023/1024 */
	{ { 1, 1 }, 0x4, { 0x008000, 0x3fe0 * SZ_1K } }, /* Upper 511/512 */
	{ { 1, 1 }, 0x5, { 0x008000, 0x3fe0 * SZ_1K } }, /* Upper 511/512 */
};

static struct wp_register_layout w25q128jv_reg = {
	.bp0_pos = HI_WP_REG_POS_2,
	.bp_bits = HI_WP_REG_BP_BITNUM_3,
	.tb_pos = HI_WP_REG_POS_5,
	.sec_pos = HI_WP_REG_POS_6,
	.srp0_pos = HI_WP_REG_POS_0,
	.srp1_pos = NA,
	.wp_e_pos = NA
};

/* spi nand wp */
static struct hi_wp_range_descriptor w25n01gv_ranges[] = {
	{ { NA, X }, 0, { 0, 0 } }, /* NONE */
	{ { NA, 0 }, 0x1, { 0xff80, 0x100 * SZ_1K } }, /* Upper 1/512 */
	{ { NA, 0 }, 0x2, { 0xff00, 0x200 * SZ_1K } }, /* Upper 1/256 */
	{ { NA, 0 }, 0x3, { 0xfe00, 0x400 * SZ_1K } }, /* Upper 1/128 */
	{ { NA, 0 }, 0x4, { 0xfc00, 0x800 * SZ_1K } }, /* Upper 1/64 */
	{ { NA, 0 }, 0x5, { 0xf800, 0x1000 * SZ_1K } }, /* Upper 1/32 */
	{ { NA, 0 }, 0x6, { 0xf000, 0x2000 * SZ_1K } }, /* Upper 1/16 */
	{ { NA, 0 }, 0x7, { 0xe000, 0x4000 * SZ_1K } }, /* Upper 1/8 */
	{ { NA, 0 }, 0x8, { 0xc000, 0x8000 * SZ_1K } }, /* Upper 1/4 */
	{ { NA, 0 }, 0x9, { 0x8000, 0x10000 * SZ_1K } }, /* Upper 1/2 */
	{ { NA, 1 }, 0x1, { 0x0000, 0x100 * SZ_1K } }, /* Lower 1/512 */
	{ { NA, 1 }, 0x2, { 0x0000, 0x200 * SZ_1K } }, /* Lower 1/256 */
	{ { NA, 1 }, 0x3, { 0x0000, 0x400 * SZ_1K } }, /* Lower 1/128 */
	{ { NA, 1 }, 0x4, { 0x0000, 0x800 * SZ_1K } }, /* Lower 1/64 */
	{ { NA, 1 }, 0x5, { 0x0000, 0x1000 * SZ_1K } }, /* Lower 1/32 */
	{ { NA, 1 }, 0x6, { 0x0000, 0x2000 * SZ_1K } }, /* Lower 1/16 */
	{ { NA, 1 }, 0x7, { 0x0000, 0x4000 * SZ_1K } }, /* Lower 1/8 */
	{ { NA, 1 }, 0x8, { 0x0000, 0x8000 * SZ_1K } }, /* Lower 1/4 */
	{ { NA, 1 }, 0x9, { 0x0000, 0x10000 * SZ_1K } }, /* Lower 1/2 */
	{ { NA, X }, 0xA, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
	{ { NA, X }, 0xB, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
	{ { NA, X }, 0xC, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
	{ { NA, X }, 0xD, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
	{ { NA, X }, 0xE, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
	{ { NA, X }, 0xF, { 0x0000, 0x20000 * SZ_1K } }, /* ALL */
};

static struct wp_register_layout w25n01gv_reg = {
	.bp0_pos = HI_WP_REG_POS_3,
	.bp_bits = HI_WP_REG_BP_BITNUM_4,
	.tb_pos = HI_WP_REG_POS_2,
	.sec_pos = NA,
	.srp0_pos = HI_WP_REG_POS_7,
	.srp1_pos = HI_WP_REG_POS_0,
	.wp_e_pos = HI_WP_REG_POS_1
};

static  inline uint8_t generic_get_bp_mask(struct wp_register_layout reg)
{
	return ((1 << (reg.bp0_pos + reg.bp_bits)) - 1) ^ \
		((1 << reg.bp0_pos) - 1);
}

/* w25q128jv */
static uint32_t hi_w25q128jv_wp_config(void)
{
	uint32_t status;
	uint32_t ret;

	ret = hi_spi_nor_drv_read_reg(&status, g_spi_flash_dev->hi_spi_nor_cfg.
		read_config_reg_cmd, 1);
	if (ret)
		return HI_RET_FAIL;

	if (status & HI_BIT06_1) {
		/* CMP == 1 */
		g_spi_flash_wp_priv.desc = w25rq128_cmp1_ranges;
		g_spi_flash_wp_priv.num_entries = (int32_t)ARRAY_SIZE(w25rq128_cmp1_ranges);
	} else {
		/* CMP == 0 */
		g_spi_flash_wp_priv.desc = w25rq128_cmp0_ranges;
		g_spi_flash_wp_priv.num_entries = (int32_t)ARRAY_SIZE(w25rq128_cmp0_ranges);
	}

	return HI_RET_SUCC;
}

static void hi_w25q128jv_read_status(struct wp_register_value *regval)
{
	uint32_t status;
	uint32_t config;
	uint32_t ret;
	if (regval == NULL)
		return;

	ret = hi_spi_nor_drv_read_reg(&status, g_spi_flash_dev->hi_spi_nor_cfg.
		read_status_reg_cmd, 1);
	if (ret)
		return;
	ret = hi_spi_nor_drv_read_reg(&config, g_spi_flash_dev->hi_spi_nor_cfg.
		read_config_reg_cmd, 1);
	if (ret)
		return;
	printf("status register %x, config register %x\n", status, config);

	regval->bp = (status & generic_get_bp_mask(w25q128jv_reg)) >>
		w25q128jv_reg.bp0_pos;
	regval->tb = (status & (1 << w25q128jv_reg.tb_pos)) >>
		w25q128jv_reg.tb_pos;
	regval->sec = (status & (1 << w25q128jv_reg.sec_pos)) >>
		w25q128jv_reg.sec_pos;
	regval->srp0 = (config & (1 << w25q128jv_reg.srp0_pos)) >>
		w25q128jv_reg.srp0_pos;
	regval->srp1 = NA;
	regval->wp_e = NA;

	return;
}

static void hi_w25q128jv_write_bp(const struct wp_register_value *regval)
{
	uint32_t status;
	uint32_t ret;
	if (regval == NULL)
		return;

	ret = hi_spi_nor_drv_read_reg(&status, g_spi_flash_dev->hi_spi_nor_cfg.
		read_status_reg_cmd, 1);
	if (ret)
		return;

	status &= ~generic_get_bp_mask(w25q128jv_reg);
	status |= regval->bp << w25q128jv_reg.bp0_pos;

	hi_clr_bit(status, w25q128jv_reg.tb_pos);
	status |= regval->tb << w25q128jv_reg.tb_pos;

	hi_clr_bit(status, w25q128jv_reg.sec_pos);
	status |= regval->sec << w25q128jv_reg.sec_pos;

	hi_spi_nor_drv_write_reg(status, g_spi_flash_dev->hi_spi_nor_cfg.
		write_status_reg_cmd, 1);
	return;
}

static void hi_w25q128jv_write_srp(const struct wp_register_value *regval)
{
	uint32_t config;
	uint32_t ret;
	if (regval == NULL)
		return;

	ret = hi_spi_nor_drv_read_reg(&config, g_spi_flash_dev->hi_spi_nor_cfg.
		read_config_reg_cmd, 1);
	if (ret)
		return;

	hi_clr_bit(config, w25q128jv_reg.srp0_pos);
	config |= regval->srp0 << w25q128jv_reg.srp0_pos;
	hi_spi_nor_drv_write_reg(config, g_spi_flash_dev->hi_spi_nor_cfg.
		write_config_reg_cmd, 1);

	return;
}

static uint32_t hi_w25q_enable_wp(enum hi_wp_mode wp_mode)
{
	struct wp_register_value regval;
	switch (wp_mode) {
	case WP_MODE_UNLOCK:
		regval.srp0 = 0x0;
		g_spi_flash_dev->write_srp(&regval);
		break;
	case WP_MODE_HARDWARE:
		printf("This mode is not supported.. \n");
		break;
	case WP_MODE_POWER_CYCLE:
		regval.srp0 = 0x1;
		g_spi_flash_dev->write_srp(&regval);
		break;
	case WP_MODE_PERMANENT:
		printf("This mode is not supported.. \n");
		break;
	default:
		printf("%s(): invalid mode %d\n", __func__, wp_mode);
		return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

/* w25n01gv */
static uint32_t hi_w25n01gv_wp_config(void)
{
	g_spi_flash_wp_priv.desc = w25n01gv_ranges;
	g_spi_flash_wp_priv.num_entries = (int32_t)ARRAY_SIZE(w25n01gv_ranges);

	return HI_RET_SUCC;
}
static void hi_w25n01gv_read_status(struct wp_register_value *regval)
{
	uint8_t status;
	int32_t ret;
	if (regval == NULL)
		return;

	ret = hi_spi_nand_drv_read_feature(g_spi_flash_dev->hi_spi_nand_cfg.
		status_reg_addr, g_spi_flash_dev->hi_spi_nand_cfg.
		read_reg_cmd, &status);
	if (ret)
		return;

	regval->bp = (status & generic_get_bp_mask(w25n01gv_reg)) >>
		w25n01gv_reg.bp0_pos;
	regval->tb = (status & (1 << w25n01gv_reg.tb_pos)) >>
		w25n01gv_reg.tb_pos;
	regval->sec = NA;
	regval->srp0 = (status & (1 << w25n01gv_reg.srp0_pos)) >>
		w25n01gv_reg.srp0_pos;
	regval->srp1 = (status & (1 << w25n01gv_reg.srp1_pos)) >>
		w25n01gv_reg.srp1_pos;
	regval->wp_e = (status & (1 << w25n01gv_reg.wp_e_pos)) >>
		w25n01gv_reg.wp_e_pos;

	return;
}

static void hi_w25n01gv_write_bp(const struct wp_register_value *regval)
{
	uint8_t status;
	int32_t ret;

	if (regval == NULL)
		return;

	ret = hi_spi_nand_drv_read_feature(g_spi_flash_dev->hi_spi_nand_cfg.
		status_reg_addr, g_spi_flash_dev->hi_spi_nand_cfg.
		read_reg_cmd, &status);
	if (ret)
		return;

	status &= ~generic_get_bp_mask(w25n01gv_reg);
	status |= (uint8_t)(regval->bp << w25n01gv_reg.bp0_pos);

	hi_clr_bit(status, w25n01gv_reg.tb_pos);
	status |= (uint8_t)(regval->tb << w25n01gv_reg.tb_pos);

	hi_spi_nand_drv_write_feature(g_spi_flash_dev->hi_spi_nand_cfg.
		status_reg_addr, g_spi_flash_dev->hi_spi_nand_cfg.
		write_reg_cmd, status);
	return;
}

static void hi_w25n01gv_write_srp(const struct wp_register_value *regval)
{
	uint8_t config;
	int32_t ret;

	if (regval == NULL)
		return;

	ret = hi_spi_nand_drv_read_feature(g_spi_flash_dev->hi_spi_nand_cfg.
		status_reg_addr, g_spi_flash_dev->hi_spi_nand_cfg.
		read_reg_cmd, &config);
	if (ret)
		return;

	hi_clr_bit(config, w25n01gv_reg.srp0_pos);
	config |= (uint8_t)(regval->srp0 << w25n01gv_reg.srp0_pos);

	hi_clr_bit(config, w25n01gv_reg.srp1_pos);
	config |= (uint8_t)(regval->srp1 << w25n01gv_reg.srp1_pos);

	hi_clr_bit(config, w25n01gv_reg.wp_e_pos);
	config |= (uint8_t)(regval->wp_e << w25n01gv_reg.wp_e_pos);

	hi_spi_nand_drv_write_feature(g_spi_flash_dev->hi_spi_nand_cfg.
		status_reg_addr, g_spi_flash_dev->hi_spi_nand_cfg.
		write_reg_cmd, config);

	return;
}

static uint32_t hi_w25n_enable_wp(enum hi_wp_mode wp_mode)
{
	struct wp_register_value regval;
	switch (wp_mode) {
	case WP_MODE_UNLOCK:
		regval.srp0 = 0x0;
		regval.srp1 = 0x0;
		regval.wp_e = 0x0;
		g_spi_flash_dev->write_srp(&regval);
		break;
	case WP_MODE_HARDWARE:
		regval.srp0 = 0x1;
		regval.srp1 = 0x0;
		regval.wp_e = 0x0;
		g_spi_flash_dev->write_srp(&regval);
		hi_fmc_wp_en_set(HI_TRUE);
		break;
	case WP_MODE_POWER_CYCLE:
		regval.srp0 = 0x0;
		regval.srp1 = 0x1;
		regval.wp_e = 0x0;
		g_spi_flash_dev->write_srp(&regval);
		break;
	case WP_MODE_PERMANENT:
		printf("This mode is not supported.. \n");
		break;
	default:
		printf("%s(): invalid mode %d\n", __func__, wp_mode);
		return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

/* common */
static void hi_generic_list_ranges(void)
{
	struct hi_wp_range_descriptor *desc;
	uint32_t i, num_entries;
	desc = g_spi_flash_wp_priv.desc;
	num_entries = (uint32_t)g_spi_flash_wp_priv.num_entries;
	for (i = 0; i < num_entries; i++)
		printf("start: 0x%06x, length: 0x%06x\n",
			desc[i].range.start,
			desc[i].range.len);

	return;
}

static uint32_t hi_generic_range_to_status(uint32_t start, uint32_t len,
	struct wp_register_value *regval)
{
	struct hi_wp_range_descriptor *desc = NULL;
	uint32_t i, range_found = 0;
	uint32_t num_entries;

	if (regval == NULL)
		return HI_RET_FAIL;

	desc = g_spi_flash_wp_priv.desc;
	num_entries = (uint32_t)g_spi_flash_wp_priv.num_entries;
	for (i = 0; i < num_entries; i++) {
		struct hi_wp_range *r = &desc[i].range;
		if ((start == r->start) && (len == r->len)) {
			regval->bp = desc[i].bp;
			regval->tb = desc[i].m.tb & 1 ;
			if (desc[i].m.sec != NA)
				regval->sec = desc[i].m.sec & 1;
			else
				regval->sec = desc[i].m.sec;
			range_found = 1;
			break;
		}
	}
	if (range_found == 0) {
		printf("%s: matching range not found\n", __func__);
		return HI_RET_FAIL;
	}
	return HI_RET_SUCC;
}

static uint32_t hi_generic_set_range(uint32_t start, uint32_t len)
{
	struct wp_register_value expected;
	struct wp_register_value tmp;

	g_spi_flash_dev->read_status(&expected);
	if (hi_generic_range_to_status(start, len, &expected))
		return HI_RET_FAIL;
	printf("status.bp: %x, status.tb: %x, status.sec: %x\n", expected.bp,
		expected.tb, expected.sec);
	g_spi_flash_dev->write_bp(&expected);
	g_spi_flash_dev->read_status(&tmp);
	printf("new status.bp: %x, new status.tb: %x, new status.sec: %x\n",
		tmp.bp, tmp.tb, tmp.sec);
	if ((tmp.bp != expected.bp) || (tmp.tb != expected.tb) ||
		(tmp.sec != expected.sec)) {
		printf("hi_generic_set_range error.\n");
		return HI_RET_FAIL;
	}
	return HI_RET_SUCC;
}

static uint32_t hi_generic_status_to_range(const struct wp_register_value *regval,
	uint32_t *start, uint32_t *len)
{
	struct hi_wp_range_descriptor *desc = NULL;
	uint32_t i;
	uint8_t status_found = 0;
	uint32_t num_entries;
	uint32_t table_bp, table_tb, table_sec;

	if (regval == NULL || start == NULL || len == NULL)
		return HI_RET_FAIL;

	desc = g_spi_flash_wp_priv.desc;
	num_entries = (uint32_t)g_spi_flash_wp_priv.num_entries;

	for (i = 0; i < num_entries; i++) {
		table_bp = desc[i].bp;
		table_tb = desc[i].m.tb;
		table_sec = desc[i].m.sec;
		printf("comparing  0x%x 0x%x / 0x%x 0x%x \n",
			regval->bp, desc[i].bp,
			regval->tb, desc[i].m.tb);
		if ((regval->bp == table_bp || table_bp == X) &&
			(regval->tb == table_tb || table_tb == X) &&
			(regval->sec == table_sec || table_sec == X ||
			table_sec == NA)) {
				*start = desc[i].range.start;
				*len = desc[i].range.len;
				status_found = 1;
				break;
		}
	}
	if (status_found == 0) {
		printf("matching status not found\n");
		return HI_RET_FAIL;
	}
	return HI_RET_SUCC;
}

static uint32_t hi_generic_list_wp_status(void)
{
	uint32_t start, len;
	struct wp_register_value tmp;

	g_spi_flash_dev->read_status(&tmp);
	if (tmp.srp1 == NA)
		printf("WP: write protect is %s.\n",
			(tmp.srp0 != 0) ? "enabled" : "disabled");
	else
		printf("WP: write protect is %s.\n",
			(tmp.srp0 != 0 || tmp.srp1 != 0) ? "enabled" : "disabled");
	printf("WP: write protect range: ");
	if (hi_generic_status_to_range(&tmp, &start, &len)) {
		printf("(cannot resolve the range)\n");
		return HI_RET_FAIL;
	} else {
		printf("start=0x%08x, len=0x%08x\n", start, len);
		return HI_RET_SUCC;
	}
}

struct hi_spi_flash_wp wp_w25q = {
	.hi_list_wp_ranges = hi_generic_list_ranges,
	.hi_set_wp_ranges = hi_generic_set_range,
	.hi_enable_wp = hi_w25q_enable_wp,
	.hi_get_wp_status = hi_generic_list_wp_status,
};

struct hi_spi_flash_wp wp_w25n = {
	.hi_list_wp_ranges = hi_generic_list_ranges,
	.hi_set_wp_ranges = hi_generic_set_range,
	.hi_enable_wp = hi_w25n_enable_wp,
	.hi_get_wp_status = hi_generic_list_wp_status,
};

static struct hi_spi_flash_wp_ids g_spi_flash_wp_ids[] = {
	/* id | len | nand_cfg | nor_cfg | wp | config | rd_status | wr_bp | wr_srp */
	{
		/* spi nand wp ids */
		{ 0xef, 0xAA, 0x21 },
		3,
		.hi_spi_nand_cfg = {0xA0, 0xB0, 0x0F, 0x1F},
		.hi_spi_nor_cfg = {0x0}, /* don't care */
		&wp_w25n,
		hi_w25n01gv_wp_config,
		hi_w25n01gv_read_status,
		hi_w25n01gv_write_bp,
		hi_w25n01gv_write_srp
	},
	{
		/* spi nor wp ids */
		{ 0xef, 0x40, 0x18 },
		3,
		.hi_spi_nand_cfg = {0x0}, /* don't care */
		.hi_spi_nor_cfg = {0x5, 0x01, 0x35, 0x31},
		&wp_w25q,
		hi_w25q128jv_wp_config,
		hi_w25q128jv_read_status,
		hi_w25q128jv_write_bp,
		hi_w25q128jv_write_srp
	},
	{
		{ 0x0 },
		0x0,
		{0x0},
		{0x0},
		NULL,
		NULL,
		NULL,
		NULL,
		NULL
	}

};

static struct hi_spi_flash_wp_ids *hi_wp_tbl_get_flash_type(uint8_t *id, uint32_t len)
{
	struct hi_spi_flash_wp_ids *spi_flash_wp_dev = NULL;

	if (id == NULL)
		return NULL;

	for (spi_flash_wp_dev = g_spi_flash_wp_ids; spi_flash_wp_dev->id_len;
		spi_flash_wp_dev++) {
		if (len < spi_flash_wp_dev->id_len) {
			printf("ERROR! wrong id_len %u\n", spi_flash_wp_dev->id_len);
			continue;
		}
		if (memcmp(id, spi_flash_wp_dev->uac_id,
			spi_flash_wp_dev->id_len))
			continue;
		g_spi_flash_dev = spi_flash_wp_dev;
		return spi_flash_wp_dev;
	}

	return NULL;
}

struct hi_spi_flash_wp *hi_get_wp_for_spi_flash(void)
{
	uint8_t id_buf[HI_SPI_FLASH_ID_MAX_LEN] = {0};
	struct hi_spi_flash_wp_ids *spi_flash_protect_dev = NULL;
	enum hi_flash_type flash_type = hi_flash_get_type();
	struct nand_chip *chip = NULL;
	struct mtd_info *mtd = NULL;
	int32_t ret;

	if (flash_type == HI_FLASH_TYPE_SPI_NAND_E) {
		mtd = get_nand_dev_by_index(0x0);
		if (mtd == NULL)
			return NULL;
		chip = mtd_to_nand(mtd);
		ret = nand_readid_op(chip, 0, id_buf, HI_SPI_FLASH_ID_MAX_LEN);
		if (ret)
			return NULL;
	} else if (flash_type == HI_FLASH_TYPE_SPI_NOR_E) {
		hi_spi_nor_drv_read_id(id_buf, HI_SPI_FLASH_ID_MAX_LEN);
	}

	printf("SPI ID : 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n",
		id_buf[0], id_buf[1], id_buf[2], id_buf[3],
		id_buf[4], id_buf[5], id_buf[6], id_buf[7]);
	spi_flash_protect_dev = hi_wp_tbl_get_flash_type(id_buf, HI_SPI_FLASH_ID_MAX_LEN);
	if (spi_flash_protect_dev == NULL) {
		printf("ERROR! do not support this spi device\n");
		return NULL;
	}

	if (spi_flash_protect_dev->config != NULL)
		spi_flash_protect_dev->config();

	if (spi_flash_protect_dev->wp != NULL)
		return spi_flash_protect_dev->wp;

	return NULL;
}
