/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of printf APIs for uboot.
 * Author: HSAN
 * Create: 2021-1-30
 * History: 2021-03-08 Hisilicon Init.
 */

#ifndef HI_OS_PRINTF_H
#define HI_OS_PRINTF_H

#include <linux/printk.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Redefine uboot API */
#define hi_printf(fmt, ...)  printk(fmt, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_OS_PRINTF_H */
