/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie hw v100
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */
#include <common.h>
#include "hi_net_drv.h"
#include "hi_pie.h"
#include "hi_register.h"
#include "hi_pie_desc_v200.h"
#include "hi_pie_hw_v200.h"

static void hi_pie_hw_rx_init(void __iomem *base, void *rx_desc, const void *rx_pkt)
{
	uint32_t i;
	struct hi_pie_rx_desc *desc = (struct hi_pie_rx_desc *)rx_desc;

	hi_reg_write(base + HI_PIE_RX_CH_STR_ADDR_BASE, (uintptr_t)rx_desc);
	hi_reg_write(base + HI_PIE_RX_CH_DCP_NUM_BASE, PIE_RX_CH_DCP_SIZE);

	/* init rx desc */
	for (i = 0; i < PIE_RX_CH_DCP_NUM; i++) {
		desc->buffer_addr = (__le32)rx_pkt;
		desc->dd = PIE_DESC_OWN_BY_NIC;
		desc++;
		rx_pkt += PIE_MTU;
	}
	hi_reg_write(base + HI_PIE_RX_CH_CUR_WPTR_BASE, PIE_RX_CH_DCP_NUM - 1);
	return;
}

static void hi_pie_hw_tx_init(void __iomem *base, const void *tx_desc)
{
	hi_reg_write(base + HI_PIE_TX_CH_STR_ADDR_BASE, (uintptr_t)tx_desc);
	hi_reg_write(base + HI_PIE_TX_CH_DCP_NUM_BASE, PIE_TX_CH_DCP_SIZE);
	hi_reg_write(base + HI_PIE_TX_CH_WPTR_BASE, 0);
	return;
}

static void hi_pie_hw_glb_init(void __iomem *base)
{
	uint32_t value;
	struct hi_pie_rx_conifg *rx_conifg = (struct hi_pie_rx_conifg *)&value;

	/* config rx/tx desc 64bit, pkt big end */

	/* use chnl 0 only */
	hi_reg_read(base + HI_PIE_RX_CTRL_BASE, value);
	rx_conifg->rx_allin1_cfg = 1;
	rx_conifg->rx_drop_en0 = 0;
	hi_reg_write(base + HI_PIE_RX_CTRL_BASE, value);

	/* close irq */
	return;
}

static void hi_pie_hw_init(void __iomem *base, void *rx_desc, const void *rx_pkt, const void *tx_desc)
{
	hi_pie_hw_glb_init(base);
	hi_pie_hw_rx_init(base, rx_desc, rx_pkt);
	hi_pie_hw_tx_init(base, tx_desc);
	return;
}

static void hi_pie_hw_enable(void __iomem *base, uint32_t enable)
{
	uint32_t value;
	struct hi_pie_rx_conifg *rx_conifg = (struct hi_pie_rx_conifg *)&value;

	/* pie rx enable */
	hi_reg_read(base + HI_PIE_RX_CTRL_BASE, value);
	rx_conifg->rx_port_en = enable;
	hi_reg_write(base + HI_PIE_RX_CTRL_BASE, value);
	return;
}

static void hi_pie_hw_set_rx_rptr(void __iomem *base, uint32_t rptr)
{
	uint32_t value;
	struct hi_pie_rx_ch_cur_wptr *wptr_p = (struct hi_pie_rx_ch_cur_wptr *)&value;

	hi_reg_read(base + HI_PIE_RX_CH_CUR_WPTR_BASE, value);
	wptr_p->pie_rx_ch_cur_rptr = rptr;
	hi_reg_write(base + HI_PIE_RX_CH_CUR_WPTR_BASE, value);
	return;
}

static void hi_pie_hw_set_rx_wptr(void __iomem *base, uint32_t wptr)
{
	uint32_t value;
	struct hi_pie_rx_ch_cur_wptr *wptr_p = (struct hi_pie_rx_ch_cur_wptr *)&value;

	hi_reg_read(base + HI_PIE_RX_CH_CUR_WPTR_BASE, value);
	wptr_p->pie_rx_ch_cur_wptr = wptr;
	hi_reg_write(base + HI_PIE_RX_CH_CUR_WPTR_BASE, value);
	return;
}

static uint32_t hi_pie_hw_get_pkt_len(void *rx_desc)
{
	struct hi_pie_rx_desc *desc = (struct hi_pie_rx_desc *)rx_desc;
	if (desc->dd == PIE_DESC_OWN_BY_NIC)
		return 0;
	desc->dd = PIE_DESC_OWN_BY_NIC;
	return desc->len;
}

static void hi_pie_hw_set_tx_wptr(void __iomem *base, uint32_t wptr)
{
	hi_reg_write(base + HI_PIE_TX_CH_WPTR_BASE, wptr);
	return;
}

static int32_t hi_pie_hw_send(void __iomem *base, void *tx_desc, const void *packet, uint32_t length)
{
	struct hi_pie_tx_desc *desc = (struct hi_pie_tx_desc *)tx_desc;

	if (desc->dd == PIE_DESC_OWN_BY_NIC)
		return -EPERM;

	desc->buffer_addr = (__le32)packet;
	desc->len = length;
	desc->eop = 0x1;
	desc->dd = PIE_DESC_OWN_BY_NIC;
	return 0;
}

/* register ethernet options */
const struct hi_pie_hw_ctrl *hi_pie_get_hw_ctrl_v200(void)
{
	static const struct hi_pie_hw_ctrl pie_hw_ops = {
		.rx_desc_size = sizeof(struct hi_pie_rx_desc),
		.tx_desc_size = sizeof(struct hi_pie_tx_desc),
		.init = hi_pie_hw_init,
		.enable = hi_pie_hw_enable,
		.set_rx_rptr = hi_pie_hw_set_rx_rptr,
		.set_rx_wptr = hi_pie_hw_set_rx_wptr,
		.get_pkt_len = hi_pie_hw_get_pkt_len,
		.set_tx_wptr = hi_pie_hw_set_tx_wptr,
		.send = hi_pie_hw_send,
	};
	return &pie_hw_ops;
};
