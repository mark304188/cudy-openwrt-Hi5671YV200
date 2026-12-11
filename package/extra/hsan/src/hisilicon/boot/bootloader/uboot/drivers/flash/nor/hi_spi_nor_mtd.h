/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: sfc mtd interface header file
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#ifndef __HI_SPI_NOR_MTD_H__
#define __HI_SPI_NOR_MTD_H__

#include <hi_types.h>
#include <mtd.h>

int32_t hi_spi_nor_mtd_contact(struct mtd_info *mtd);
void hi_spi_nor_mtd_unregister(struct mtd_info *mtd);
int32_t hi_spi_nor_mtd_erase(struct mtd_info *mtd, struct erase_info *erase_info);
int32_t hi_spi_nor_mtd_write(struct mtd_info *mtd, loff_t dst_addr,
						size_t len, size_t *retlen, const unsigned char *buf);
int32_t hi_spi_nor_mtd_read(struct mtd_info *mtd, loff_t src_addr, size_t len, size_t *retlen, unsigned char *buf);

#endif /* __HI_SPI_NOR_MTD_H__ */
