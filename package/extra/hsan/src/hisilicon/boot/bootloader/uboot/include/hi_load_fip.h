/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description:
 * Author: hsan
 * Create: 2020-09-28
 * History: 2020-09-28
 *
 */

#ifndef __HI_LOAD_FIP_H__
#define __HI_LOAD_FIP_H__

#include <hi_types.h>

enum bootfip_type {
	BOOTFIP_FROM_ATF = 0,
	BOOTFIP_FROM_TEE,
	BOOTFIP_FROM_KERNEL,
	BOOTFIP_TYPE_ERR,
};

int32_t hi_bootm_fip(uintptr_t addr, int32_t bootm_flag);

#endif /* __HI_LOAD_FIP_H__ */
