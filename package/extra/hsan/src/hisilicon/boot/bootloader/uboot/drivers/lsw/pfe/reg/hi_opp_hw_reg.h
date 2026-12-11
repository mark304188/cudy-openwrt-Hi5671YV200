/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: opp dio
 * Author: hsan
 * Create: 2022-02-17
 * History:2022-02-17 hsan code restyle
 */
#ifndef HI_OPP_HW_REG_H
#define HI_OPP_HW_REG_H

#include <hi_types.h>

#define HI_OPP_BASE 0
#define HI_OPP_QID1_MAP_BASE \
	(HI_OPP_BASE + 0x42800)
#define HI_OPP_WAN_MAP_BASE \
	(HI_OPP_BASE + 0x0110)

struct hi_opp_qid1_map {
	uint32_t qid1_value : 8;
	uint32_t qid1_vld : 1;
	uint32_t resv_0 : 23;
};

#endif
