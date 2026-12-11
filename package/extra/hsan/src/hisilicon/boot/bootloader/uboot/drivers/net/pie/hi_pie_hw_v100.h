/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie hw reg v100
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#ifndef HI_PIE_HW_V100_H
#define HI_PIE_HW_V100_H

#include "hi_types.h"

#define HI_PIE_BASE 0 // 0x10a70000
#define HI_PIE_RX_INT0_MASK_BASE \
	(HI_PIE_BASE + 0x0380)

/* PIE TX REGS */
#define HI_PIE_TX_CH_STR_ADDR_BASE \
	(HI_PIE_BASE + 0x2000)
#define HI_PIE_TX_CH_DCP_NUM_BASE \
	(HI_PIE_BASE + 0x2004)
#define HI_PIE_TX_CH_WPTR_BASE \
	(HI_PIE_BASE + 0x2008)
#define HI_PIE_TX_CH_RPTR_BASE \
	(HI_PIE_BASE + 0x200C)

/* PIE RX REGS */
#define HI_PIE_RX_CH_STR_ADDR_BASE \
	(HI_PIE_BASE + 0x3000)
#define HI_PIE_RX_CH_DCP_NUM_BASE \
	(HI_PIE_BASE + 0x3004)
#define HI_PIE_RX_CH_CUR_WPTR_BASE \
	(HI_PIE_BASE + 0x3008)
#define HI_PIE_RX_CH_RPTR_BASE \
	(HI_PIE_BASE + 0x300C)
#define HI_PIE_RX_CTRL_BASE \
	(HI_PIE_BASE + 0x3200)
#define HI_PIE_RX_DROP_EN_BASE \
	(HI_PIE_BASE + 0x3204)

struct hi_pie_rx_ch_cur_wptr {
	uint32_t pie_rx_ch_cur_wptr : 16;
	uint32_t pie_rx_ch_cur_rptr : 16;
};

#endif
