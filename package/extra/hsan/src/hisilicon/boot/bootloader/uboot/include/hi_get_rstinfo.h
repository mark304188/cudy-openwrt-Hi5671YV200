/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: get reset info headfile
 * Author: hsan
 * Create: 2021-7-1
 * History: 2021-7-1
 *
 */

#ifndef __HI_GET_RSTINFO_H__
#define __HI_GET_RSTINFO_H__

#include <hi_types.h>
#include <hi_comdef.h>
typedef union {
	struct {
		uint32_t reserv : 25;
		uint32_t hard_dog_or_key_rst : 1;
		uint32_t hard_rst : 4;
		uint32_t soft_rst : 2;
	} bits;
	uint32_t val;
} rstinfo_reg;

#define HI_MAX_HARD_RSTINFO_MAP_COUNT 8
#define HW_VERSION_1_WATCH_DOG_RESET_VALUE 0x2
#define HW_VERSION_2_WATCH_DOG_RESET_VALUE 0x1
#define HW_VERSION_2_KEY_PRESS_RESET_VALUE 0x4
#define HW_VERSION_1_RESET_BIT_MASK 0x3
#define HW_VERSION_2_RESET_BIT_MASK 0x7
#define RSTINFO_HWVER_1_0 hi_version(1, 0)
#define RSTINFO_HWVER_2_0 hi_version(2, 0)

int32_t hi_initr_rstinfo(void);

#endif /* __HI_GET_RSTINFO_H__ */
