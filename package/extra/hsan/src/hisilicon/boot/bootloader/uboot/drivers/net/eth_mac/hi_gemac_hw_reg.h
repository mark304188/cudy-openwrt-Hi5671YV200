/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: ge mac dio
 */
#ifndef HI_GEMAC_HW_REG_H
#define HI_GEMAC_HW_REG_H

#include "hi_types.h"

enum hi_mac_speed_sel {
	MAC_SPEED_10_CONF = 0,
	MAC_SPEED_100_CONF,
	MAC_SPEED_1000_CONF
};

#define HI_GE_MAC_SPEED_DUPLEX_SEL_OFFSET          0x0014
#define HI_GE_MAC_SOFT_RST_MAC_OFFSET              0x0018
#define HI_GE_MAC_CHANNEL_EN_OFFSET                0x001C

struct hi_ge_mac_speed_duplex_sel {
	uint32_t cf_speed_sel : 2;
	uint32_t cf_duplex : 1;
	uint32_t resv_0 : 29;
};

#endif
