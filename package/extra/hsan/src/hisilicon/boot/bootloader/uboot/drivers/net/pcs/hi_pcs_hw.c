/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: pcs hw api
 */
#include <common.h>
#include <miiphy.h>
#include <hi_comdef.h>
#include <linux/delay.h>
#include "hi_register.h"
#include "hi_bit.h"
#include "hi_pcs_hw_reg.h"
#include "hi_pcs_hw.h"

#define reg_write32(base, addr, var) hi_reg_write((base) + (addr), *((uint32_t *)&(var)))
#define reg_read32(base, addr, var) hi_reg_read((base) + (addr), *(uint32_t *)(var))

void hi_pcs_serdes_ctrl(void __iomem *base, uint32_t auto_enable, uint32_t rx_tbi_order)
{
	struct hi_pcs_ctrl pcs_ctrl;

	reg_read32(base, HI_PCS_CTRL_OFFSET, &pcs_ctrl);
	pcs_ctrl.an_enable = auto_enable & HI_BITMASK_LOW01;
	pcs_ctrl.rx_tbi_order = rx_tbi_order & HI_BITMASK_LOW01;
	pcs_ctrl.los_sel = 0;
	reg_write32(base, HI_PCS_CTRL_OFFSET, pcs_ctrl);
	return;
}

void hi_pcs_restart_an(void __iomem *base)
{
	struct hi_pcs_ctrl pcs_ctrl;

	reg_read32(base, HI_PCS_CTRL_OFFSET, &pcs_ctrl);
	pcs_ctrl.restart_an = 1;
	reg_write32(base, HI_PCS_CTRL_OFFSET, pcs_ctrl);
	return;
}

void hi_pcs_sgmii_ctrl(void __iomem *base, uint32_t auto_enable, int32_t speed)
{
	struct hi_pcs_sgmii_ctrl sgmii_ctrl;

	reg_read32(base, HI_PCS_SGMII_CTRL_OFFSET, &sgmii_ctrl);
	sgmii_ctrl.sgmii_en = 1;
	sgmii_ctrl.sgmii_an_en = auto_enable & HI_BITMASK_LOW01;
	if (speed == SPEED_10)
		sgmii_ctrl.sgmii_speed_sel = 0; // 10M
	else if (speed == SPEED_100)
		sgmii_ctrl.sgmii_speed_sel = 0x1; // 100M
	else
		sgmii_ctrl.sgmii_speed_sel = 0x2; // 1000M
	reg_write32(base, HI_PCS_SGMII_CTRL_OFFSET, sgmii_ctrl);
	return;
}

void hi_pcs_soft_rst(void __iomem *base)
{
	struct hi_pcs_soft_reset soft_rst = {0};

	soft_rst.soft_rst_rx = 1;
	soft_rst.soft_rst_tx = 1;
	reg_write32(base, HI_PCS_SOFT_RESET_OFFSET, soft_rst);
	udelay(1);
	soft_rst.soft_rst_rx = 0;
	soft_rst.soft_rst_tx = 0;
	reg_write32(base, HI_PCS_SOFT_RESET_OFFSET, soft_rst);
	return;
}