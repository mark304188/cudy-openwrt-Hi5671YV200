/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: reg define
 */

#ifndef HI_EQM_REG_H
#define HI_EQM_REG_H

#include "hi_eqm_hw_table_reg.h"

#define HI_EQM_QUEUE_ID_MAX 128

/* eqm tab op */
enum hi_eqm_tab_op_type {
	HI_EQM_OP_TYPE_RD = 0,
	HI_EQM_OP_TYPE_WR = 1,
	HI_EQM_OP_TYPE_MAX
};

enum hi_eqm_tab_type {
	HI_EQM_TAB_QMS = 0x10,
	HI_EQM_TAB_QMC = 0x11,
	HI_EQM_TAB_QGA = 0x13,

	HI_EQM_TAB_GSSA = 0x20,

	HI_EQM_TAB_QSL = 0x22,
	HI_EQM_TAB_STS = 0x23,
};

struct hi_eqm_qms_data {
	uint8_t q0_mode : 6;
	uint8_t resv_0 : 1;
	uint8_t q0_enq_en : 1;
};

struct hi_eqm_qms {
	struct hi_eqm_qms_data data[16];
	uint32_t rsv[4];
};

struct hi_eqm_qmc {
	struct hi_eqm_qmc_word0 word0;
	struct hi_eqm_qmc_word1 word1;
	struct hi_eqm_qmc_word2 word2;
	struct hi_eqm_qmc_word3 word3;
	struct hi_eqm_qmc_word4 word4;
	struct hi_eqm_qmc_word5 word5;
	uint32_t rsv[2];
};

struct hi_eqm_qmc_v250 {
	struct hi_eqm_qmc_word0_v250 word0;
	struct hi_eqm_qmc_word1_v250 word1;
	struct hi_eqm_qmc_word2_v250 word2;
	struct hi_eqm_qmc_word3_v250 word3;
	struct hi_eqm_qmc_word4_v250 word4;
	struct hi_eqm_qmc_word5_v250 word5;
	uint32_t rsv[2];
};

struct hi_eqm_qmc_v300 {
	struct hi_eqm_qmc_word0_v300 word0;
	struct hi_eqm_qmc_word1_v300 word1;
	struct hi_eqm_qmc_word2_v300 word2;
	struct hi_eqm_qmc_word3_v300 word3;
	struct hi_eqm_qmc_word4_v300 word4;
	struct hi_eqm_qmc_word5_v300 word5;
	uint32_t rsv[2];
};

struct hi_eqm_qga {
	struct hi_eqm_qga_word0 word0;
	struct hi_eqm_qga_word1 word1;
	struct hi_eqm_qga_word2 word2;
	struct hi_eqm_qga_word3 word3;
	struct hi_eqm_qga_word4 word4;
	struct hi_eqm_qga_word5 word5;
	uint32_t rsv[2];
};

struct hi_eqm_gssa {
	struct hi_eqm_gssa_word0 word0;
	struct hi_eqm_gssa_word1 word1;
	struct hi_eqm_gssa_word2 word2;
	uint32_t rsv[5];
};

struct hi_eqm_qsl {
	struct hi_eqm_qsl_word0 word0;
	uint32_t rsv[7];
};

struct hi_eqm_sts {
	struct hi_eqm_sts_word0 word0;
	struct hi_eqm_sts_word1 word1;
	uint32_t rsv[6];
};

#endif
