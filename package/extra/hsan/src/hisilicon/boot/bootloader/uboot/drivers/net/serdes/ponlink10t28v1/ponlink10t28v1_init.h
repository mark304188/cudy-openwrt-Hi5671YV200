/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes ponlink10t28v1 init api
 */

#ifndef PONLINK10T28V1_INIT_H
#define PONLINK10T28V1_INIT_H

#include "ponlink10t28v1_drv.h"

#ifdef __cplusplus
extern "C" {
#endif

enum hi_ponlink10t28v1_cmu_mode {
	HI_PONLINK10T28V1_CMU_AUTO_SELECT = 0,
	HI_PONLINK10T28V1_CMU_NOT_SELECT,
};

int32_t hi_ponlink10t28v1_init(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds, enum hi_serdes_mode mode,
			       const struct hi_serdes_ds *attr);
void macro_power_up(struct hi_serdes_dev *dev);
int32_t hi_ponlink10t28v1_patch_ver_get(struct hi_ponlink10t28v1_dev *sdev, const uint8_t *data, uint32_t len);
void load_firmware_to_sram(struct hi_serdes_dev *dev, const uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
