/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes ponlink10t28v1 reg head file
 */

#ifndef PONLINK10T28V1_REG_H
#define PONLINK10T28V1_REG_H

#include "ponlink10t28v1_drv.h"

#ifdef __cplusplus
extern "C" {
#endif
#define CS_BASE 0
#define DSTX_BASE 0x4000
#define DSRX_BASE 0x4080
#define DSCLK_BASE 0x4100
#define DSAPI_BASE 0x13FBE
#define CMU_BASE 0x8000
#define CMUEXT_BASE 0x8080
#define CP_BASE 0x3FFDE
#define TOPAPI_BASE 0x13FFE
#define CSAPI_BASE 0x13FDE
#define HI_DS_OFSET 0x200
#define HI_DS_DOUBLE 0x2

static inline uint32_t hi_dstx_csr(uint32_t ds, uint32_t id)
{
	return DSTX_BASE + ds * HI_DS_OFSET + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_dsrx_csr(uint32_t ds, uint32_t id)
{
	return DSRX_BASE + ds * HI_DS_OFSET + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_dsclk_csr(uint32_t ds, uint32_t id)
{
	return DSCLK_BASE + ds * HI_DS_OFSET + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_dsapi_csr(uint32_t ds, uint32_t id)
{
	return DSAPI_BASE - ds * 0x20 + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_cmuext_csr(uint32_t cmu, uint32_t id)
{
	return CMUEXT_BASE + cmu * HI_DS_OFSET + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_cmu_csr(uint32_t cmu, uint32_t id)
{
	return CMU_BASE + cmu * HI_DS_OFSET + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_cs_csr(uint32_t id)
{
	return CS_BASE + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_cp_csr(uint32_t id)
{
	return CP_BASE + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_csapi_csr(uint32_t id)
{
	return CSAPI_BASE + id * HI_DS_DOUBLE;
}

static inline uint32_t hi_topapi_csr(uint32_t id)
{
	return TOPAPI_BASE + id * HI_DS_DOUBLE;
}

static inline struct hi_ponlink10t28v1_ds_info *ds_info(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	return (sdev->info.ds_info + ds);
}

#ifdef __cplusplus
}
#endif

#endif
