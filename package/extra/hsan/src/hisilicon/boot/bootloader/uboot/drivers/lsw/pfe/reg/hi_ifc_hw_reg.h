/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: ifc dio
 * Author: hsan
 * Create: 2022-02-17
 * History:2022-02-17 hsan code restyle
 */
#ifndef HI_IFC_HW_REG_H
#define HI_IFC_HW_REG_H

#include <hi_types.h>
#include "hi_ifc_hw_table_reg.h"

#define HI_IFC_BASE 0
#define HI_IFC_INDIR_CTRL_BASE \
	(HI_IFC_BASE + 0x120)
#define HI_IFC_MAP_TAB_WDATA0_BASE \
	(HI_IFC_BASE + 0x0138)
#define HI_IFC_MAP_TAB_WDATA1_BASE \
	(HI_IFC_BASE + 0x013C)
#define HI_IFC_MAP_TAB_WDATA2_BASE \
	(HI_IFC_BASE + 0x0140)
#define HI_IFC_MAP_TAB_WDATA3_BASE \
	(HI_IFC_BASE + 0x0144)
#define HI_IFC_MAP_TAB_WDATA4_BASE \
	(HI_IFC_BASE + 0x0148)
#define HI_IFC_MAP_TAB_WDATA5_BASE \
	(HI_IFC_BASE + 0x014C)
#define HI_IFC_MAP_TAB_WDATA6_BASE \
	(HI_IFC_BASE + 0x0154)
#define HI_IFC_FACT_BASE \
	(HI_IFC_BASE + 0x50000)

struct hi_ifc_indir_ctrl {
	uint32_t tab_addr : 9;
	uint32_t resv_0 : 20;
	uint32_t tab_op_err : 1;
	uint32_t tab_op_wr : 1;
	uint32_t tab_op_start : 1;
};

struct hi_ifc_fact {
	struct hi_ifc_tab_act0 ifc_act0;
	struct hi_ifc_tab_act1 ifc_act1;
};

#endif
