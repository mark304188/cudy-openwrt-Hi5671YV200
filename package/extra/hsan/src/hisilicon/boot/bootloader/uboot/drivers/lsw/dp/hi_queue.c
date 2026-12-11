/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: eqm queue api
 */
#include "hi_lsw_reg.h"
#include "hi_dp_init.h"
#include "hi_eqm_hw_reg.h"
#include "hi_eqm_reg.h"
#include "hi_net_drv.h"

#define HI_EQM_TAB_TIME_OUT 1000
#define HI_EQM_PRI_MAX 8
#define hi_qid(x) ((x) * HI_EQM_PRI_MAX + 1)
#define HI_QMS_NUM (HI_EQM_QUEUE_ID_MAX / 16)

static int32_t eqm_tab_ready(const struct hi_dp_info *info, uint32_t time_out)
{
	uint32_t cnt = 0;
	struct hi_eqm_tab_cfg cfg = { 0, 0, 0, 0, 0, 0, 0 };

	do {
		hi_lsw_read32(info->eqm_base + HI_EQM_TAB_CFG_BASE, &cfg);
		if (cfg.tab_op_start == HI_TRUE) {
			continue;
		}
		if (cfg.tab_op_err) {
			pr_err("tab op(%u) err, addr=%u, id=%u\n", cfg.tab_op_wr, cfg.tab_addr, cfg.tab_idx);
			return -HI_RET_TABLE_EXCEPT;
		}
		return HI_RET_SUCC;
	} while (cnt++ < time_out);
	pr_err("tab op(%u) timeout, addr=%u, id=%u\n", cfg.tab_op_wr, cfg.tab_addr, cfg.tab_idx);
	return -HI_RET_TIMEOUT;
}

static int32_t eqm_write_tab(const struct hi_dp_info *info, uint32_t table, uint32_t index,
			       const uint32_t *data)
{
	struct hi_eqm_tab_cfg cfg = { 0, 0, 0, 0, 0, 0, 0 };

	cfg.tab_idx = table;
	cfg.tab_addr = index;
	cfg.tab_op_wr = HI_EQM_OP_TYPE_WR;
	cfg.tab_op_start = HI_TRUE;
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA0_BASE, data[0x0]);
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA1_BASE, data[0x1]);
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA2_BASE, data[0x2]);
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA3_BASE, data[0x3]);
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA4_BASE, data[0x4]);
	if (info->hwver >= hi_version(0x25, 0) && info->hwver < hi_version(0x30, 0))
		hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA5_BASE_V250, data[0x5]);
	else
		hi_lsw_write32(info->eqm_base + HI_EQM_TAB_WDATA5_BASE, data[0x5]);
	hi_lsw_write32(info->eqm_base + HI_EQM_TAB_CFG_BASE, cfg);
	return eqm_tab_ready(info, HI_EQM_TAB_TIME_OUT);
}

static void queue_init_qms(const struct hi_dp_info *info)
{
	uint32_t data[8] = { 0x80808080, 0x80808080, 0x80808080, 0x80808080, 0x0, 0x0, 0x0, 0x0 };
	uint32_t i;
	for (i = 0; i < HI_QMS_NUM; ++i)
		eqm_write_tab(info, HI_EQM_TAB_QMS, i, data);
	return;
}

static void queue_init_qmc(const struct hi_dp_info *info)
{
	struct hi_eqm_qmc qmc = { 0 };
	struct hi_eqm_qmc_v250 *qmc_v250 = (struct hi_eqm_qmc_v250 *)&qmc;
	struct hi_eqm_qmc_v300 *qmc_v300 = (struct hi_eqm_qmc_v300 *)&qmc;

	if (info->hwver >= hi_version(0x30, 0)) {
		qmc_v300->word0.qmc_vp_use = HI_TRUE;
		qmc_v300->word1.q_efb_max = 0x3E8;
		qmc_v300->word1.q_efb_private = 0x20;
		qmc_v300->word2.q_efb_cong = 0xC8;
		qmc_v300->word3.q_16b_max = 0x7FFFFF;
		qmc_v300->word4.q_16b_private = 0x3FFF;
		qmc_v300->word5.q_16b_cong = 0x7FFFFF;
	} else if (info->hwver >= hi_version(0x25, 0)) {
		qmc_v250->word1.qmc_vp_use = HI_TRUE;
		qmc_v250->word2.q_efb_max = 0x3E8;
		qmc_v250->word3.q_efb_private = 0x20;
		qmc_v250->word3.q_efb_cong = 0xC8;

		/* byte */
		qmc_v250->word4.q_byte_private = 0x3FFF;
		qmc_v250->word2.q_byte_cong_l16b = 0xFFFF;
		qmc_v250->word4.q_byte_cong_h10b = 0x7F;
		qmc_v250->word5.q_byte_max = 0x7FFFFF;
	} else {
		qmc.word1.qmc_vp_use = HI_TRUE;
		qmc.word2.q_efb_max = 0x3E8;
		qmc.word3.q_efb_private = 0x20;
		qmc.word3.q_efb_cong = 0xC8;

		/* 18 16b */
		qmc.word4.q_16b_private = 0x3FFF;
		qmc.word4.q_16b_cong_l16 = 0xFFFF;
		qmc.word5.q_16b_cong_h5 = 0x7F;
		qmc.word5.q_16b_max = 0x7FFFFF;
	}
	eqm_write_tab(info, HI_EQM_TAB_QMC, 0, (uint32_t *)&qmc);
	return;
}

static void queue_init_qga(const struct hi_dp_info *info)
{
	struct hi_eqm_qga qga = { 0 };

	qga.word0.group_efb_max = 0xFFFF;
	qga.word1.group_efb_cong = 0xFFFF;
	qga.word2.chip_drop_group_efb = 0xFFFF;
	qga.word3.group_16b_max = 0xFFFFF;
	qga.word4.group_16b_cong = 0xFFFFF;
	qga.word5.chip_drop_group_16b = 0xFFFFF;
	eqm_write_tab(info, HI_EQM_TAB_QGA, 0, (uint32_t *)&qga);
	return;
}

static void queue_set_gssa(const struct hi_dp_info *info, uint32_t port)
{
	struct hi_eqm_gssa gssa = { 0 };

	if (port == HI_DP_PORT_XPON)
		gssa.word0.eqm_chid = 0x80;
#ifdef HI_EQM_TAB_V300
	else if (port == HI_DP_PORT_ETH5)
		gssa.word0.eqm_chid = 0xE0;
#endif
	else
		gssa.word0.eqm_chid = port << 0x3;
	eqm_write_tab(info, HI_EQM_TAB_GSSA, port, (uint32_t *)&gssa);
	return;
}

static void queue_add(const struct hi_dp_info *info, uint32_t qid, uint32_t pri, uint32_t port)
{
	struct hi_eqm_qsl qsl = { 0 };
	struct hi_eqm_sts sts = { 0 };

	/* 1 SET QSL */
	qsl.word0.vp_use = 1;
	qsl.word0.sch_logic = 1;
	qsl.word0.vp_num_qsl = pri;
	qsl.word0.sch_num = port;
	eqm_write_tab(info, HI_EQM_TAB_QSL, qid, (uint32_t *)&qsl);

	/* 2 SET STS */
	sts.word0.pir_wgt = 0x3F;
	eqm_write_tab(info, HI_EQM_TAB_STS, qid, (uint32_t *)&sts);
	return;
}

static void queue_init_port(const struct hi_dp_info *info, uint32_t qid, uint32_t port)
{
	uint32_t pri;
	for (pri = 0; pri < HI_EQM_PRI_MAX; pri++)
		queue_add(info, qid + pri, pri, port);
	return;
}

void hi_queue_init(const struct hi_dp_info *info)
{
	uint32_t port;
	uint32_t port_bitmap = (hi_net_get_port_bitmap() | (1u << HI_DP_PORT_CPU0));

	queue_init_qga(info);
	queue_init_qmc(info);
	queue_init_qms(info);

	for (port = 0; port <= HI_DP_PORT_ETH7; port++) {
		if ((port_bitmap & (1u << port)) == 0)
			continue;

		queue_set_gssa(info, port);
		queue_init_port(info, hi_qid(port), port);
	}
	return;
}
