/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: Header file of delay APIs for u-boot (from basic/linux/os)
 * Author: HSAN
 * Create: 2022-09-29
 * History: 2022-09-29 Hisilicon Init.
 */

#ifndef HI_OS_DELAY_H
#define HI_OS_DELAY_H

#include <linux/delay.h>

static inline void hi_udelay(uint32_t usecs)
{
	udelay(usecs);
}

#endif /* __HI_OS_DELAY_H__ */
