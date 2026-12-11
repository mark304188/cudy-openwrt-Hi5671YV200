/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: fdt overlay api
 * Author: hsan
 * Create: 2023-02-27
 * History:
 */

#ifndef HI_FDT_OVERLAY_H
#define HI_FDT_OVERLAY_H

#include <common.h>
#include <hi_types.h>

int hi_boot_apply_overlay(uintptr_t fdt, uintptr_t fdto);

#endif /* HI_FDT_OVERLAY_H */
