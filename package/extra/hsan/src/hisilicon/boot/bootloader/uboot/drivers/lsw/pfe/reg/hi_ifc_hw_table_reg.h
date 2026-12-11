/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: ifc table
 * Author: hsan
 * Create: 2022-02-17
 * History:2022-02-17 hsan code restyle
 */
#ifndef HI_IFC_HW_TABLE_REG_H
#define HI_IFC_HW_TABLE_REG_H

#include <hi_types.h>

struct hi_ifc_tab_map {
	uint32_t map_key0 : 32;
	uint32_t map_key1 : 16;
	uint32_t map_key2 : 16;
	uint32_t map_g0s : 7;
	uint32_t resv_0 : 1;
	uint32_t map_g1s : 7;
	uint32_t resv_1 : 1;
	uint32_t map_g2s : 7;
	uint32_t resv_2 : 1;
	uint32_t map_g0mask : 5;
	uint32_t resv_3 : 3;
	uint32_t map_g1mask : 5;
	uint32_t map_g2mask : 4;
	uint32_t resv_4 : 1;
	uint32_t map_eq0 : 2;
	uint32_t map_eq1 : 2;
	uint32_t map_eq2 : 2;
	uint32_t map_igr : 16;
	uint32_t map_fid : 9;
	uint32_t resv_5 : 2;
	uint32_t map_fidout : 1;
	uint32_t map_pri : 4;
	uint32_t map_eof : 1;
	uint32_t map_valid : 1;
	uint32_t map_label : 4;
	uint32_t map_uidout : 1;
	uint32_t resv_6 : 1;
	uint32_t map_slpid : 5;
	uint32_t map_slpid_en : 1;
	uint32_t resv_7 : 2;
	uint32_t metadata : 24;
	uint32_t meta_updt_mode : 1;
	uint32_t meta_updt_en : 1;
	uint32_t resv_8 : 1;
	uint32_t statis_m1_en : 1;
	uint32_t statis_m2_en : 1;
	uint32_t resv_9 : 3;
	uint32_t igr_h : 16;
	uint32_t slpid_h : 4;
	uint32_t resv_10 : 12;
	uint32_t resv_11 : 32;
};

struct hi_ifc_tab_act0 {
	uint32_t tag_idx : 8;
	uint32_t tag_val : 1;
	uint32_t resv_0 : 1;
	uint32_t fwd_cmd : 4;
	uint32_t resv_1 : 1;
	uint32_t igr_flow_mir : 1;
	uint32_t egress : 16;
	uint32_t wan_id : 4;
	uint32_t car_en : 1;
	uint32_t car_id : 7;
	uint32_t resv_2 : 1;
	uint32_t statis_id : 7;
	uint32_t pq_en : 2;
	uint32_t pq : 3;
	uint32_t tfrt_en : 1;
	uint32_t tfrt_id : 4;
	uint32_t car_dis : 1;
	uint32_t ude_vld : 1;
	uint32_t ude : 4;
	uint32_t tocpu_reason : 4;
	uint32_t l3nhp : 9;
	uint32_t l3intf : 5;
	uint32_t resv_3 : 1;
	uint32_t dscp_value : 6;
	uint32_t dscp_act : 1;
	uint32_t fwd_cmd_pri : 2;
	uint32_t dscp_profile_id : 2;
	uint32_t resv_4 : 2;
	uint32_t tag_idx_ex : 1;
	uint32_t pq_ex : 1;
	uint32_t loopback : 1;
	uint32_t ip_tuple5_sel : 2;
	uint32_t dscp_profile_id_ex : 1;
	uint32_t statis_id_ex : 1;
	uint32_t pq_pri : 1;
	uint32_t lrn_dis : 1;
	uint32_t slpid : 5;
	uint32_t slpid_en : 1;
	uint32_t dlpid : 9;
	uint32_t slpid_h : 4;
};

struct hi_ifc_tab_act1 {
	uint32_t gro_ind : 1;
	uint32_t egr_type : 1;
	uint32_t resv_0 : 2;
	uint32_t loadb_en : 1;
	uint32_t oe_en : 1;
	uint32_t resv_1 : 2;
	uint32_t oe_qid : 8;
	uint32_t uid : 5;
	uint32_t resv_2 : 2;
	uint32_t uid_vld : 1;
	uint32_t ude_h : 1;
	uint32_t resv_3 : 7;
	uint32_t resv_4 : 32;
	uint32_t resv_5 : 32;
	uint32_t resv_6 : 32;
};

#endif
