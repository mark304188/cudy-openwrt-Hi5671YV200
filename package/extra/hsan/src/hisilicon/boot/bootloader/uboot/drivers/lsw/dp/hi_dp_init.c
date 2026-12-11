/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: dp init
 */
#include "hi_lsw_reg.h"
#include "hi_chip_reg.h"
#include "hi_dp_init.h"

#define hi_byte2cell(byte) (((byte) / 512) & 0xFFFFFFF8)

/***************** DP INIT ****************/
/* DP ddr addr */
static void hi_dp_set_ddr_base(const struct hi_dp_info *info)
{
	uint32_t value = HI_DP_DDR_EN_BIT | (uint32_t)(info->q_addr >> 0x10);
	uint32_t cfg_size = hi_byte2cell(info->q_size);
	uint32_t chip_size;

	hi_lsw_write(info->dp_base + HI_DP_DDR_CTRL_BASE, value);

	hi_lsw_read32(info->fam_base + HI_FAM_CID_TAB_INIT_CFG_BASE, &chip_size);
	/* def is max */
	if (chip_size > cfg_size) {
		chip_size = cfg_size;
		hi_lsw_write32(info->fam_base + HI_FAM_CID_TAB_INIT_CFG_BASE, chip_size);
	}

	/* 64 cell reserved for chip */
	hi_lsw_write(info->eqm_base + HI_EQM_CHIP_EFB_TOTAL_CFG_BASE, chip_size - 0x40);
	return;
}

static void hi_dp_set_ifb_and_efb(const struct hi_dp_info *info)
{
	uint32_t ifb_size;
	uint32_t value = info->q_addr & 0x7FFFFFFF;
	uint32_t val;

	hi_lsw_read32(info->dp_base + HI_DP_DDR_CTRL_BASE, &val);
	val |= 0x10000; /* 0x10000 means enable dp_ddr */
	hi_lsw_write(info->dp_base + HI_DP_DDR_CTRL_BASE, val);

	hi_lsw_write(info->dp_base + HI_DP_DDR_BASE_ADDR_BASE, value);
	hi_lsw_write(info->fam_base + HI_FAM_CID_TAB_INIT_CFG_BASE, 0x2000);
	hi_lsw_write(info->fam_base + HI_FAM_NM_CELL_NUM_CFG_BASE, 0);
	hi_lsw_read32(info->fam_base + HI_FAM_IFB_CELL_NUM_CFG_BASE, &ifb_size);
	hi_lsw_write(info->eqm_base + HI_EQM_CHIP_EFB_TOTAL_CFG_BASE, ifb_size + 0x2000 - 0x40);
	hi_lsw_write(info->fam_base + HI_FAM_NM_CELL_INIT_CFG_BASE, 0x1);
	return;
}

void hi_dp_init(const struct hi_dp_info *info)
{
	if (info->hwver >= 0x300) {
		hi_dp_set_ifb_and_efb(info);
		return;
	} else if (info->hwver >= 0x250) {
		hi_lsw_write(info->dp_base + HI_DP_LSW_MODE_SEL_BASE, 0);
	}

	hi_dp_set_ddr_base(info);
}
