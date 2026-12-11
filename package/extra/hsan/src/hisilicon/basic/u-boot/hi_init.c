/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Source file of init and exit for all uboot Basic modules.
 * Author: HSAN
 * Create: 2021-03-08
 * History: 2021-03-08 Hisilicon Init.
 */
#include "hi_types.h"
#include "hi_errno.h"
#include "hi_printf.h"

int32_t hi_basic_init(void)
{
	hi_printf("\r\nBasic driver of UBOOT install successfully ...!\n");
	return HI_RET_SUCC;
}

void hi_basic_exit(void)
{
	hi_printf("\r\nBasic driver of UBOOT uninstall successfully...\n");
	return;
}
