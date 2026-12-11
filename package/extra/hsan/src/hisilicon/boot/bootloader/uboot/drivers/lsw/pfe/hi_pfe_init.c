/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2021. All rights reserved.
 * Description: dp init
 */
#include "hi_errno.h"
#include "hi_bit.h"
#include "hi_lsw_reg.h"
#include "hi_ifc_hw_reg.h"
#include "hi_opp_hw_reg.h"
#include "hi_net_drv.h"
#include "hi_pfe_init.h"

#define ifc_op_check(info) hi_ifc_op_wait(info, 1000)
#define HI_PRI_MAX 8

enum hi_ifc_op {
	HI_IFC_OP_READ = 0,
	HI_IFC_OP_WRITE
};

enum hi_ifc_trans {
	HI_IFC_TRANS_FWD = 0,
	HI_IFC_TRANS_DROP,
	HI_IFC_TRANS_TOCPU,
	HI_IFC_TRANS_TOCPU_AND_FWD,
	HI_IFC_TRANS_POINT,
	HI_IFC_TRANS_SESSION = 7,
	HI_IFC_TRANS_ROUTE,
	HI_IFC_TRANS_TOCPU_AND_ROUTE,
	HI_IFC_TRANS_POLICY_ROUTE,
	HI_IFC_TRANS_NUM
};

static void hi_lsw_write_tab128(const void __iomem *base, uint32_t id, const uint32_t *val)
{
	hi_lsw_write(base + id * 0x10 + 0xc, *(val + 0x3));
	hi_lsw_write(base + id * 0x10 + 0x8, *(val + 0x2));
	hi_lsw_write(base + id * 0x10 + 0x4, *(val + 0x1));
	hi_lsw_write(base + id * 0x10 + 0x0, *val);
	return;
}

static int32_t hi_ifc_op_wait(const struct hi_pfe_info *info, uint32_t timeout)
{
	uint32_t cnt = 0;
	struct hi_ifc_indir_ctrl indir_ctrl = { 0 };

	do {
		hi_lsw_read32(info->ifc_base + HI_IFC_INDIR_CTRL_BASE, &indir_ctrl);
		if (indir_ctrl.tab_op_start)
			continue;
		return (indir_ctrl.tab_op_err != 0 ? -HI_RET_FAIL : HI_RET_SUCC);
	} while (cnt++ < timeout);
	pr_err("ifc set timeout\n");
	return -HI_RET_TIMEOUT;
}

static int32_t hi_ifc_map_ind_set(const struct hi_pfe_info *info, uint32_t id,
				 const struct hi_ifc_tab_map *key)
{
	const uint32_t *ptr = (const uint32_t *)key;
	struct hi_ifc_indir_ctrl indir_ctrl = { 0 };

	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA0_BASE, ptr[0x0]);
	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA1_BASE, ptr[0x1]);
	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA2_BASE, ptr[0x2]);
	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA3_BASE, ptr[0x3]);
	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA4_BASE, ptr[0x4]);
	hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA5_BASE, ptr[0x5]);
	if (info->hwver >= 0x300)
		hi_lsw_write(info->ifc_base + HI_IFC_MAP_TAB_WDATA6_BASE, ptr[0x6]);
	hi_lsw_read32(info->ifc_base + HI_IFC_INDIR_CTRL_BASE, &indir_ctrl);
	indir_ctrl.tab_addr = id & HI_BITMASK_LOW09;
	indir_ctrl.tab_op_wr = HI_IFC_OP_WRITE;
	indir_ctrl.tab_op_start = 1;
	hi_lsw_write32(info->ifc_base + HI_IFC_INDIR_CTRL_BASE, indir_ctrl);

	return ifc_op_check(info);
}

static void ifc_set(const struct hi_pfe_info *info, uint32_t id, struct hi_ifc_tab_map *key,
		      const struct hi_ifc_fact *act)
{
	int32_t ret;

	key->map_valid = 1;
	key->map_fidout = 1;
	key->map_fid = id;
	ret = hi_ifc_map_ind_set(info, id, key);
	if (ret) {
		pr_err("ifc set err:%d\n", ret);
		return;
	}
	if (info->hwver >= 0x300) {
		hi_lsw_write_tab128(info->ifc_base + HI_IFC_FACT_BASE, (id * 0x2),
				    (uint32_t *)&act->ifc_act0);
		hi_lsw_write_tab128(info->ifc_base + HI_IFC_FACT_BASE, (id * 0x2) + 0x1,
				    (uint32_t *)&act->ifc_act1);
	} else {
		hi_lsw_write_tab128(info->ifc_base + HI_IFC_FACT_BASE, id, (uint32_t *)&act->ifc_act0);
	}
	return;
}

static void ifc_all_to_cpu(uint32_t id, const struct hi_pfe_info *info)
{
	struct hi_ifc_tab_map key = {0};
	struct hi_ifc_fact act = {0};

	/* common */
	key.map_eof = 0x1;
	key.map_igr = (~(1u << HI_DP_PORT_CPU0)) & 0xffff;

	/* all pkt to cpu, low pri */
	act.ifc_act0.fwd_cmd = HI_IFC_TRANS_TOCPU;
	act.ifc_act0.egress = (1u << HI_DP_PORT_CPU0);
	ifc_set(info, id, &key, &act);
	return;
}

static void ifc_cpu_to_all(uint32_t id, const struct hi_pfe_info *info)
{
	struct hi_ifc_tab_map key = {0};
	struct hi_ifc_fact act = {0};

	/* common */
	key.map_eof = 0x1;
	key.map_igr = (1u << HI_DP_PORT_CPU0);

	/* all pkt to cpu, low pri */
	act.ifc_act0.fwd_cmd = HI_IFC_TRANS_POINT;
	act.ifc_act0.egress = (hi_net_get_port_bitmap() & HI_BITMASK_LOW16);
	ifc_set(info, id, &key, &act);
	return;
}

static void qid1_map_set(const struct hi_pfe_info *info, uint32_t port)
{
	uint32_t idx;
	uint32_t pri;
	struct hi_opp_qid1_map qid1_map = { 0 };

	if (port > HI_DP_PORT_ETH7)
		return;

	for (pri = 0; pri < HI_PRI_MAX; pri++) {
		idx = (port << 0x3) + pri;
		qid1_map.qid1_vld = 1;
		qid1_map.qid1_value = idx + 1;
		hi_lsw_write32(info->opp_base + HI_OPP_QID1_MAP_BASE + idx * 0x4, qid1_map);
	}
	return;
}

static void opp_queue_init(const struct hi_pfe_info *info)
{
	uint32_t port;
	uint32_t port_bitmap = (hi_net_get_port_bitmap() | (1u << HI_DP_PORT_CPU0));

	for (port = 0; port <= HI_DP_PORT_ETH7; port++) {
		if ((port_bitmap & (1u << port)) == 0)
			continue;
		qid1_map_set(info, port);
	}

	return;
}

static void opp_wan_map_disable(const struct hi_pfe_info *info)
{
	hi_lsw_write(info->opp_base + HI_OPP_WAN_MAP_BASE, 0);
	return;
}

void hi_pfe_init(const struct hi_pfe_info *info)
{
	ifc_all_to_cpu(0, info);
	ifc_cpu_to_all(1, info);
	opp_queue_init(info);
	if (info->hwver == 0x250)
		opp_wan_map_disable(info);
	return;
}
