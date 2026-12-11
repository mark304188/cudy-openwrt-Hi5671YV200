/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: flash util header
 * Author: hsan
 * Create: 2022.07.04
 * History: 2022.07.04 code init
 */

#ifndef __HI_MMC_PARTITION_H__
#define __HI_MMC_PARTITION_H__

#include <hi_types.h>
#include <mmc.h>

#define HI_MMC_PARTITION_MAX 16
#define HI_MMC_PARTITION_NAME_LEN 20

struct hi_mmc_partition {
	char name[HI_MMC_PARTITION_NAME_LEN];
	char id;
	uint64_t offset;
	uint64_t size;
};

int32_t hi_mmc_partition_init(void);
struct hi_mmc_partition* hi_mmc_get_partition(const char *name);
struct mmc *hi_init_mmc_dev(int dev, bool force_init);

#endif /* __HI_MMC_PARTITION_H__ */