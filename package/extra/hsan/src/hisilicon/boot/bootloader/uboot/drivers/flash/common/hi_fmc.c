/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2016-2019. All rights reserved.
 * Description: Basic fmc Interfaces file
 * Author: hsan
 * Create: 2016-12-23
 * History: 2019-1-29 hsan code restyle
 */

#include <common.h>
#include <dm.h>
#include <hi_types.h>
#include <hi_register.h>
#include <hi_comdef.h>
#include <hi_fmc.h>
#include <linux/delay.h>

#define HI_FMC_DELAY_NUM 100000
#define HI_FMC_CS_OFFSET 11
#define HI_FMC_WP_EN_OFFSET 6
#define HI_FMC_READ_DELAY 10
static struct hi_fmc_priv *g_fmc_ctrl = NULL;
static uint32_t g_fmc_cs = 0;

uint32_t hi_get_fmc_cs(void)
{
	return g_fmc_cs;
}

uint32_t hi_fmc_read(uint32_t offset)
{
	uint32_t val;
	hi_reg_read(g_fmc_ctrl->reg_base + offset, val);
	return val;
}

void hi_fmc_write(uint32_t offset, uint32_t val)
{
	hi_reg_write(g_fmc_ctrl->reg_base + offset, val);
}

void hi_fmc_mode_normal(void)
{
	union hi_fmc_reg_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	reg.bits.op_mode = 1;
	hi_fmc_write(HI_FMC_REG_CFG, reg.value);
}

uint32_t hi_fmc_get_ecctype(void)
{
	union hi_fmc_reg_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	return reg.bits.ecc_type;
}

uint32_t hi_fmc_get_page_size(void)
{
	union hi_fmc_reg_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	return reg.bits.page_size;
}

uint32_t hi_fmc_get_block_size(void)
{
	union hi_fmc_reg_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	return reg.bits.block_size;
}

void hi_fmc_ecctype_set(uint32_t ecc_value)
{
	union hi_fmc_reg_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	reg.bits.ecc_type = ecc_value & 0x7;
	hi_fmc_write(HI_FMC_REG_CFG, reg.value);
}

void hi_fmc_set_cs(uint32_t fm_cs)
{
	uint32_t reg_value;

	reg_value = hi_fmc_read(HI_FMC_REG_OP_CFG);
	reg_value |= (fm_cs & 0x1) << HI_FMC_CS_OFFSET;
	hi_fmc_write(HI_FMC_REG_OP_CFG, reg_value);
}

int32_t hi_fmc_write_reg_en(void)
{
	uint32_t ecctype = hi_fmc_get_ecctype();

	hi_fmc_ecctype_set(HI_ECC_TYPE_0_BIT);

	hi_fmc_write(HI_FMC_REG_CMD, 0x6);

	hi_fmc_write(HI_FMC_REG_OP, 0x81);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return -1;

	hi_fmc_ecctype_set(ecctype);
	return 0;
}

int32_t hi_fmc_status_check(uint32_t *reg)
{
	uint32_t delay;

	for (delay = 0; delay < HI_FMC_DELAY_NUM; delay++) {
		if ((hi_fmc_read((uint32_t)(uintptr_t)reg) & 0x1) == 0)
			return 0;
		udelay(HI_FMC_READ_DELAY);
	}

	printf("FMC: controller operation time out\n");
	return -1;
}

int32_t hi_fmc_wp_en_set(uint32_t en)
{
	uint32_t reg_value;

	/* bit6 means wp_en */
	reg_value = hi_fmc_read(HI_FMC_REG_GLOBAL_CFG);
	reg_value &= ~(0x1 << HI_FMC_WP_EN_OFFSET);
	reg_value |= (en & 0x1) << HI_FMC_WP_EN_OFFSET;
	hi_fmc_write(HI_FMC_REG_GLOBAL_CFG, reg_value);

	return 0;
}

int32_t hi_fmc_wp_en_check(void)
{
	uint32_t reg_value;

	reg_value = hi_fmc_read(HI_FMC_REG_GLOBAL_CFG);
	reg_value &= 0x1 << HI_FMC_WP_EN_OFFSET;

	return (int32_t)reg_value;
}

uint32_t hi_fmc_int_status_get(uint32_t int_mask)
{
	uint32_t reg_value;
	reg_value = hi_fmc_read(HI_FMC_REG_FMC_INT);
	return (reg_value & int_mask);
}

void hi_fmc_int_en_set(uint32_t int_mask, uint32_t enable)
{
	uint32_t reg_value;

	reg_value = hi_fmc_read(HI_FMC_REG_FMC_INT_EN);
	if (enable)
		reg_value |= int_mask;
	else
		reg_value &= ~int_mask;
	hi_fmc_write(HI_FMC_REG_FMC_INT_EN, reg_value);
}

void hi_fmc_int_clr_set(uint32_t int_mask)
{
	/* set the bit to clear int */
	hi_fmc_write(HI_FMC_REG_FMC_INT_CLR, int_mask);
}

void hi_fmc_reg_dump(void)
{
	uint32_t offset = HI_FMC_REG_CFG;

	printf("fmc reg:\n");
	for (; offset <= HI_FMC_REG_FLASH_INFO; offset += 0x4)
		printf("%08x\n", hi_fmc_read(offset));
}

void hi_fmc_set_randomizer(int32_t enable)
{
	union hi_fmc_global_cfg reg;

	reg.value = hi_fmc_read(HI_FMC_REG_GLOBAL_CFG);
	reg.bits.randomizer_en = ((uint32_t)enable & 0x1); /* limit to 1 bits */
	hi_fmc_write(HI_FMC_REG_GLOBAL_CFG, reg.value);
}

static int32_t hi_fmc_ofdata_to_platdata(struct udevice *dev)
{
	g_fmc_ctrl = dev_get_priv(dev);
	if (g_fmc_ctrl == NULL)
		return -ENODEV;

	g_fmc_ctrl->reg_base = dev_read_addr_index(dev, 0);
	g_fmc_ctrl->mem_base = dev_read_addr_index(dev, 1);
	g_fmc_cs = (uint32_t)dev_read_u32_default(dev, "spi_cs", 0);

	debug("reg_base:%lx\n", g_fmc_ctrl->reg_base);
	debug("mem_base:%lx\n", g_fmc_ctrl->mem_base);
	return 0;
}

static const struct udevice_id hi_fmc_match[] = {
	{ .compatible = "hsan,fmc" },
	{ } /* sentinel */
};

U_BOOT_DRIVER(hi_fmc) = {
	.name = "hi_fmc",
	.id = UCLASS_MTD,
	.of_match = hi_fmc_match,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_fmc_priv),
	.of_to_plat = hi_fmc_ofdata_to_platdata,
#else
	.priv_auto_alloc_size = sizeof(struct hi_fmc_priv),
	.ofdata_to_platdata = hi_fmc_ofdata_to_platdata,
#endif
};
