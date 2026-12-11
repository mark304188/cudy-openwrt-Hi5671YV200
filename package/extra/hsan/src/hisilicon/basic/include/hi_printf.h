/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of printf APIs.
 * Author: Hisilicon
 * Create: 2021-03-08
 * History: 2021-03-08 Hisilicon Init.
 */

#ifndef HI_PRINTF_H
#define HI_PRINTF_H

#include "os/hi_printf.h"

#define hi_pr_commit(module) \
	hi_printf("\n%s module commit_id:%s\n", module, HI_SDK_MODULE_COMMITID)

#endif /* HI_PRINTF_H */
