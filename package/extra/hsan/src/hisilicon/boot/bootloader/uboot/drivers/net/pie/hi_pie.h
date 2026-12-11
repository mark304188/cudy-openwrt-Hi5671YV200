/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie header
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#ifndef HI_PIE_H
#define HI_PIE_H

#include <common.h>

#undef pr_fmt
#define pr_fmt(fmt) "[PIE]" fmt

#define PIE_RX_CH_DCP_SIZE 3
#define PIE_RX_CH_DCP_NUM (1 << PIE_RX_CH_DCP_SIZE)
#define PIE_TX_CH_DCP_SIZE 3
#define PIE_TX_CH_DCP_NUM (1 << PIE_TX_CH_DCP_SIZE)

#define PIE_MTU 2048

struct hi_pie_hw_ctrl {
	uint32_t rx_desc_size;
	uint32_t tx_desc_size;
	void (*init)(void __iomem *base, void *rx_desc, const void *rx_pkt, const void *tx_desc);
	void (*enable)(void __iomem *base, uint32_t enable);

	void (*set_rx_rptr)(void __iomem *base, uint32_t rptr);
	void (*set_rx_wptr)(void __iomem *base, uint32_t wptr);
	uint32_t (*get_pkt_len)(void *rx_desc);

	void (*set_tx_wptr)(void __iomem *base, uint32_t wptr);
	int32_t (*send)(void __iomem *base, void *tx_desc, const void *packet, uint32_t length);
};

/* register ethernet options */
const struct hi_pie_hw_ctrl *hi_pie_get_hw_ctrl_v100(void);
const struct hi_pie_hw_ctrl *hi_pie_get_hw_ctrl_v200(void);

#endif
