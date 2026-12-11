/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: eqm dio
 */
#ifndef HI_EQM_HW_REG_H
#define HI_EQM_HW_REG_H

#include <hi_types.h>

#define HI_EQM_BASE 0 // 0x11200000
#define HI_EQM_TAB_CFG_BASE \
	(HI_EQM_BASE + 0x0048)
#define HI_EQM_TAB_WDATA0_BASE \
	(HI_EQM_BASE + 0x005C)
#define HI_EQM_TAB_WDATA1_BASE \
	(HI_EQM_BASE + 0x0060)
#define HI_EQM_TAB_WDATA2_BASE \
	(HI_EQM_BASE + 0x0064)
#define HI_EQM_TAB_WDATA3_BASE \
	(HI_EQM_BASE + 0x0068)
#define HI_EQM_TAB_WDATA4_BASE \
	(HI_EQM_BASE + 0x0070)
#define HI_EQM_TAB_WDATA5_BASE \
	(HI_EQM_BASE + 0x0108)
#define HI_EQM_TAB_WDATA5_BASE_V250 \
	(HI_EQM_BASE + 0x0100)

struct hi_eqm_tab_cfg {
	uint32_t tab_addr : 16;
	uint32_t resv_0 : 4;
	uint32_t tab_idx : 7;
	uint32_t resv_1 : 2;
	uint32_t tab_op_err : 1;
	uint32_t tab_op_wr : 1;
	uint32_t tab_op_start : 1;
};

#endif
