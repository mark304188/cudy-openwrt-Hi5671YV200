/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: flash util header
 * Author: hsan
 * Create: 2021-6-25
 * History: 2021-6-25 code init
 */

#ifndef __HI_FLASH_UTIL_H__
#define __HI_FLASH_UTIL_H__

#include <hi_types.h>
#include <mmc.h>
#include <mtd.h>

enum hi_flash_op_e {
	HI_FLASH_READ_E   = 0x0,
	HI_FLASH_WRITE_E  = 0x1,
};

struct hi_buffer_attr {
	uint8_t *buffer;
	uint64_t offset;
	size_t length;
};

struct mtd_info *hi_get_mtd_using_name(const char *name);
int32_t hi_flash_mtd_util_write(struct mtd_info *mtd, uint8_t *buffer, uint64_t offset, size_t length);
int32_t hi_flash_mtd_util_read(struct mtd_info *mtd, uint8_t *buffer, uint64_t offset, size_t length);
int32_t hi_flash_mtd_util_erase(struct mtd_info *mtd, uint64_t offset, size_t length);

int32_t hi_flash_mmc_util_erase(const char *part_name, struct mmc *mmc, uint64_t offset, size_t length);
int32_t hi_flash_mmc_util_read(const char *part_name, struct mmc *mmc,
	uint8_t *buffer, uint64_t offset, size_t length);
int32_t hi_flash_mmc_util_write(const char *part_name, struct mmc *mmc,
	uint8_t *buffer, uint64_t offset, size_t length);

int32_t hi_flash_util_write(const char *part_name, uint8_t *buffer, uint64_t offset, size_t length);
int32_t hi_flash_util_read(const char *part_name, uint8_t *buffer, uint64_t offset, size_t length);
int32_t hi_flash_util_erase(const char *part_name, uint64_t offset, size_t length);

#endif /* __HI_FLASH_UTIL_H__ */