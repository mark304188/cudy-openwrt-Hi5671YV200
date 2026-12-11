/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: header file of spi flash write protect.
 * Author: Hisilicon
 * Create: 2021-05-07
 * History: 2021-05-08
 */

#ifndef __HI_SPI_FLASH_PROTECT_H__
#define __HI_SPI_FLASH_PROTECT_H__

#include <hi_types.h>

enum hi_wp_mode {
	WP_MODE_UNLOCK = 0,
	WP_MODE_HARDWARE, /* hardware WP pin determines status */
	WP_MODE_POWER_CYCLE, /* WP active until power off/on cycle */
	WP_MODE_PERMANENT, /* status register permanently locked */
};

struct hi_spi_flash_wp {
	void (*hi_list_wp_ranges)(void);
	uint32_t (*hi_set_wp_ranges)(uint32_t start, uint32_t len);
	uint32_t (*hi_enable_wp)(enum hi_wp_mode mode);
	uint32_t (*hi_get_wp_status)(void);
};

struct hi_spi_flash_wp *hi_get_wp_for_spi_flash(void);

#endif /* __HI_SPI_FLASH_PROTECT_H__ */