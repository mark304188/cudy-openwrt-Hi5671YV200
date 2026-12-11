/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes api
 */

#ifndef HI_SERDES_H
#define HI_SERDES_H

#include "hi_types.h"
#include "hi_dp_port.h"

#ifdef __cplusplus
extern "C" {
#endif

enum hi_serdes_mode {
	HI_GE_1G1G = 0,
	HI_GE_1G10G,
	HI_GE_2D5G2D5G,
	HI_PON_MODE_BUTT
};

#define HI_SERDES_MODE_STRS \
	{ \
		"GE_1G1G", \
		"GE_1G10G", \
		"GE_2D5G2D5G", \
	}

int32_t hi_serdes_init(enum hi_dp_port port, enum hi_serdes_mode mode);

#ifdef __cplusplus
}
#endif

#endif
