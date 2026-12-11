/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: lsw reg api
 */

#ifndef HI_LSW_REG_H
#define HI_LSW_REG_H

#include <common.h>
#include <securec.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include "hi_register.h"
#include "hi_dp_port.h"

#ifdef __cplusplus
extern "C" {
#endif

#undef pr_fmt
#define pr_fmt(fmt) "[LSW]" fmt

#define HI_PSA_VER_10 hi_version(1, 0) // xiling
#define HI_PSA_VER_20 hi_version(2, 0) // jiuzhai

#define hi_lsw_write(addr, var) hi_reg_write(addr, var)
#define hi_lsw_read(addr, var) hi_reg_read(addr, *(var))

#define hi_lsw_write32(addr, var) hi_lsw_write((addr), *((uint32_t *)&(var)))
#define hi_lsw_read32(addr, var) hi_lsw_read((addr), (uint32_t *)(var))

#ifdef __cplusplus
}
#endif

#endif
