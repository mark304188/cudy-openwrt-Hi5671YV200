/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: dp port define
 */

#ifndef HI_DP_PORT_H
#define HI_DP_PORT_H

#include "hi_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* dp port */
enum hi_dp_port {
	/* hw port */
	HI_DP_PORT_XPON = 0,

	HI_DP_PORT_PSA = 1,
	HI_DP_PORT_MQOE0 = 1,
	HI_DP_PORT_MQOE1 = 2,

	HI_DP_PORT_PRBS = 3,
	HI_DP_PORT_CPU0 = 4,
	HI_DP_PORT_CPU1 = 5,
	HI_DP_PORT_CPU2 = 6,
	HI_DP_PORT_CPU3 = 7,
	HI_DP_PORT_ETH0 = 8,
	HI_DP_PORT_ETH1 = 9,
	HI_DP_PORT_ETH2 = 10,
	HI_DP_PORT_ETH3 = 11,
	HI_DP_PORT_ETH4 = 12,
	HI_DP_PORT_ETH5 = 13,
	HI_DP_PORT_ETH6 = 14,
	HI_DP_PORT_ETH7 = 15,

	HI_DP_PORT_CHBA = 16, /* 0-15 */

	HI_DP_PORT_WOE = 20,
	HI_DP_PORT_LOOP_PRBS = 30,
	/* sw port */
	HI_DP_PORT_LOOP = 32,
	HI_DP_PORT_XOE_WIFI,
	HI_DP_PORT_XOE_PLC,
	HI_DP_PORT_XOE_OTHER,
	HI_DP_PORT_PRE0 = 40, /* 40-47 */
	HI_DP_PORT_TCONT0 = 48, /* 48-63 */
	HI_DP_PORT_NUM = 64
};

uint32_t hi_dp_get_port_bitmap(void);

#ifdef __cplusplus
}
#endif

#endif
