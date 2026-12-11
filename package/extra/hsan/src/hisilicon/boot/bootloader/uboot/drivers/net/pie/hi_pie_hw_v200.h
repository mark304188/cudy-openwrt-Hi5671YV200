/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie hw reg v200
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#ifndef HI_PIE_HW_V200_H
#define HI_PIE_HW_V200_H

#include "hi_types.h"

#define HI_PIE_BASE 0
#define HI_PIE_RX_INT0_MASK_BASE \
	(HI_PIE_BASE + 0x0380)

/* PIE TX REGS */
#define HI_PIE_TX_CH_STR_ADDR_BASE \
	(HI_PIE_BASE + 0x0240)
#define HI_PIE_TX_CH_DCP_NUM_BASE \
	(HI_PIE_BASE + 0x0244)
#define HI_PIE_TX_CH_WPTR_BASE \
	(HI_PIE_BASE + 0x0248)
#define HI_PIE_TX_CH_RPTR_BASE \
	(HI_PIE_BASE + 0x024C)

/* PIE RX REGS */
#define HI_PIE_RX_CH_STR_ADDR_BASE \
	(HI_PIE_BASE + 0x0100)
#define HI_PIE_RX_CH_DCP_NUM_BASE \
	(HI_PIE_BASE + 0x0104)
#define HI_PIE_RX_CH_CUR_WPTR_BASE \
	(HI_PIE_BASE + 0x0108)
#define HI_PIE_RX_CH_RPTR_BASE \
	(HI_PIE_BASE + 0x010C)
#define HI_PIE_RX_CTRL_BASE \
	(HI_PIE_BASE + 0x0180)

struct hi_pie_rx_ch_cur_wptr {
	uint32_t pie_rx_ch_cur_wptr : 16;
	uint32_t pie_rx_ch_cur_rptr : 16;
};

struct hi_pie_rx_conifg {
	uint32_t rx_drop_en0 : 1;
	uint32_t rx_drop_en1 : 1;
	uint32_t rx_drop_en2 : 1;
	uint32_t rx_drop_en3 : 1;
	uint32_t rx_drop_en4 : 1;
	uint32_t rx_drop_en5 : 1;
	uint32_t rx_drop_en6 : 1;
	uint32_t rx_drop_en7 : 1;
	uint32_t rx_allin1_cfg : 1;
	uint32_t rx_buf_size_cfg : 3;
	uint32_t rx_port_en : 1;
	uint32_t rx_fifo_afull_th : 7;
	uint32_t resv_0 : 1;
	uint32_t pie_rx_clr : 1;
	uint32_t resv_1 : 10;
};

#endif
