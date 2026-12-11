/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: eqm table
 */

#ifndef HI_EQM_HW_TABLE_REG_H
#define HI_EQM_HW_TABLE_REG_H

#include <hi_types.h>

struct hi_eqm_qms_word0 {
	uint32_t q0_mode : 6;
	uint32_t resv_0 : 1;
	uint32_t q0_enq_en : 1;
	uint32_t q1_mode : 6;
	uint32_t resv_1 : 1;
	uint32_t q1_enq_en : 1;
	uint32_t q2_mode : 6;
	uint32_t resv_2 : 1;
	uint32_t q2_enq_en : 1;
	uint32_t q3_mode : 6;
	uint32_t resv_3 : 1;
	uint32_t q3_enq_en : 1;
};

struct hi_eqm_qms_word1 {
	uint32_t q4_mode : 6;
	uint32_t resv_0 : 1;
	uint32_t q4_enq_en : 1;
	uint32_t q5_mode : 6;
	uint32_t resv_1 : 1;
	uint32_t q5_enq_en : 1;
	uint32_t q6_mode : 6;
	uint32_t resv_2 : 1;
	uint32_t q6_enq_en : 1;
	uint32_t q7_mode : 6;
	uint32_t resv_3 : 1;
	uint32_t q7_enq_en : 1;
};

struct hi_eqm_qms_word2 {
	uint32_t q8_mode : 6;
	uint32_t resv_0 : 1;
	uint32_t q8_enq_en : 1;
	uint32_t q9_mode : 6;
	uint32_t resv_1 : 1;
	uint32_t q9_enq_en : 1;
	uint32_t q10_mode : 6;
	uint32_t resv_2 : 1;
	uint32_t q10_enq_en : 1;
	uint32_t q11_mode : 6;
	uint32_t resv_3 : 1;
	uint32_t q11_enq_en : 1;
};

struct hi_eqm_qms_word3 {
	uint32_t q12_mode : 6;
	uint32_t resv_0 : 1;
	uint32_t q12_enq_en : 1;
	uint32_t q13_mode : 6;
	uint32_t resv_1 : 1;
	uint32_t q13_enq_en : 1;
	uint32_t q14_mode : 6;
	uint32_t resv_2 : 1;
	uint32_t q14_enq_en : 1;
	uint32_t q15_mode : 6;
	uint32_t resv_3 : 1;
	uint32_t q15_enq_en : 1;
};

struct hi_eqm_qmc_word0 {
	uint32_t q_ifb_max : 13;
	uint32_t resv_0 : 2;
	uint32_t group_num0_5 : 1;
	uint32_t group_num0 : 5;
	uint32_t group_num1 : 6;
	uint32_t resv_1 : 1;
	uint32_t tail_drop_mode : 3;
	uint32_t drop_all : 1;
};

struct hi_eqm_qmc_word1 {
	uint32_t resv_0 : 28;
	uint32_t qmc_vp_use : 1;
	uint32_t resv_1 : 3;
};

struct hi_eqm_qmc_word2 {
	uint32_t q_efb_max : 16;
	uint32_t q_mcid_drop_mode : 4;
	uint32_t resv_0 : 12;
};

struct hi_eqm_qmc_word3 {
	uint32_t q_efb_cong : 16;
	uint32_t q_cong_exit_mode : 3;
	uint32_t resv_0 : 1;
	uint32_t q_efb_private : 9;
	uint32_t resv_1 : 3;
};

struct hi_eqm_qmc_word4 {
	uint32_t q_16b_private : 14;
	uint32_t resv_0 : 2;
	uint32_t q_16b_cong_l16 : 16;
};

struct hi_eqm_qmc_word5 {
	uint32_t q_16b_cong_h5 : 7;
	uint32_t resv_0 : 1;
	uint32_t q_16b_max : 23;
	uint32_t resv_1 : 1;
};

struct hi_eqm_qmc_word0_v250 {
	uint32_t q_ifb_max : 13;
	uint32_t resv : 3;
	uint32_t group_num0 : 5;
	uint32_t group_num1 : 5;
	uint32_t resv_1 : 2;
	uint32_t tail_drop_mode : 3;
	uint32_t drop_all : 1;
};

struct hi_eqm_qmc_word1_v250 {
	uint32_t resv : 28;
	uint32_t qmc_vp_use : 1;
	uint32_t resv_1 : 3;
};

struct hi_eqm_qmc_word2_v250 {
	uint32_t q_efb_max : 14;
	uint32_t resv : 1;
	uint32_t resv_1 : 1;
	uint32_t q_byte_cong_l16b : 16;
};

struct hi_eqm_qmc_word3_v250 {
	uint32_t q_efb_cong : 14;
	uint32_t resv : 1;
	uint32_t resv_1 : 5;
	uint32_t q_efb_private : 9;
	uint32_t resv_2 : 3;
};

struct hi_eqm_qmc_word4_v250 {
	uint32_t q_byte_private : 19;
	uint32_t resv : 1;
	uint32_t q_byte_cong_h10b : 9;
	uint32_t resv_1 : 1;
	uint32_t resv_2 : 2;
};

struct hi_eqm_qmc_word5_v250 {
	uint32_t q_byte_max : 25;
	uint32_t resv : 1;
	uint32_t resv_1 : 6;
};

/* V300:1x */
struct hi_eqm_qmc_word0_v300 {
	uint32_t group_num0 : 5;
	uint32_t resv_0 : 7;
	uint32_t group_num1 : 5;
	uint32_t resv_1 : 7;
	uint32_t tail_drop_mode : 3;
	uint32_t resv_2 : 3;
	uint32_t drop_all : 1;
	uint32_t qmc_vp_use : 1;
};

struct hi_eqm_qmc_word1_v300 {
	uint32_t q_efb_max : 16;
	uint32_t resv_0 : 4;
	uint32_t q_efb_private : 9;
	uint32_t resv_1 : 3;
};

struct hi_eqm_qmc_word2_v300 {
	uint32_t q_efb_cong : 16;
	uint32_t resv_0 : 4;
	uint32_t q_cong_exit_mode : 3;
	uint32_t resv_1 : 1;
	uint32_t resv_2 : 4;
	uint32_t resv_3 : 4;
};

struct hi_eqm_qmc_word3_v300 {
	uint32_t q_16b_max : 23;
	uint32_t resv_0 : 9;
};

struct hi_eqm_qmc_word4_v300 {
	uint32_t q_16b_private : 14;
	uint32_t resv_0 : 18;
};

struct hi_eqm_qmc_word5_v300 {
	uint32_t q_16b_cong : 23;
	uint32_t resv_0 : 9;
};

struct hi_eqm_qga_word0 {
	uint32_t group_efb_max : 16;
	uint32_t group_ifb_max : 13;
	uint32_t resv_0 : 3;
};

struct hi_eqm_qga_word1 {
	uint32_t group_efb_cong : 16;
	uint32_t group_ifb_cong : 13;
	uint32_t resv_0 : 3;
};

struct hi_eqm_qga_word2 {
	uint32_t chip_drop_group_efb : 16;
	uint32_t chip_drop_group_ifb : 13;
	uint32_t resv_0 : 3;
};

struct hi_eqm_qga_word3 {
	uint32_t group_16b_max : 23;
	uint32_t resv_0 : 9;
};

struct hi_eqm_qga_word4 {
	uint32_t group_16b_cong : 23;
	uint32_t resv_0 : 9;
};

struct hi_eqm_qga_word5 {
	uint32_t chip_drop_group_16b : 23;
	uint32_t resv_0 : 9;
};

struct hi_eqm_gssa_word0 {
	uint32_t eqm_chid : 8;
	uint32_t resv_0 : 8;
	uint32_t specific_sch_sel : 2;
	uint32_t resv_1 : 14;
};

struct hi_eqm_gssa_word1 {
	uint32_t input0_gnum : 3;
	uint32_t input1_gnum : 3;
	uint32_t input2_gnum : 3;
	uint32_t input3_gnum : 3;
	uint32_t input4_gnum : 3;
	uint32_t input5_gnum : 3;
	uint32_t input6_gnum : 3;
	uint32_t input7_gnum : 3;
	uint32_t resv_0 : 8;
};

struct hi_eqm_gssa_word2 {
	uint32_t input8_gnum : 3;
	uint32_t input9_gnum : 3;
	uint32_t input10_gnum : 3;
	uint32_t input11_gnum : 3;
	uint32_t input12_gnum : 3;
	uint32_t input13_gnum : 3;
	uint32_t input14_gnum : 3;
	uint32_t input15_gnum : 3;
	uint32_t resv_0 : 8;
};

struct hi_eqm_qsl_word0 {
	uint32_t sch_num : 7;
	uint32_t resv_0 : 6;
	uint32_t sch_logic : 1;
	uint32_t vp_num_qsl : 4;
	uint32_t vp_use : 1;
	uint32_t resv_1 : 13;
};

struct hi_eqm_sts_word0 {
	uint32_t pir_token_7_0 : 8;
	uint32_t pir_tk_borr_st_wrr : 1;
	uint32_t resv_0 : 6;
	uint32_t schrule_sel : 1;
	uint32_t pir_wgt : 8;
	uint32_t wgt_unit_sel : 2;
	uint32_t resv_1 : 6;
};

struct hi_eqm_sts_word1 {
	uint32_t pir_token_21_9 : 14;
	uint32_t pir_tk_borr_st_drr : 1;
	uint32_t resv_0 : 17;
};

#endif
