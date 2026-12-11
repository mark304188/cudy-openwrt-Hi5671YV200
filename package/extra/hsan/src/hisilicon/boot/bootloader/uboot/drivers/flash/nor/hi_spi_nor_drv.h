/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: sfc core driver file
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#ifndef __HI_SPI_NOR_DRV_H__
#define __HI_SPI_NOR_DRV_H__

#include <hi_types.h>
#include <hi_spi_nor.h>

#define SECTOR_SIZE_4K                  0x1000
#define BLOCK_SIZE_64K                  0x10000
#define BLOCK_SIZE_256K                 0x40000

#define HI_SFC_DMA_RW                   1
#define HI_SFC_DMA_BUF_SIZE             0x100000

struct hi_sfc_host {
	struct hi_sfc_chip *chip;
	struct mtd_info *mtd;
	struct udevice *dev;
	void *iobase;
	uint8_t *dma_buf;
	uint32_t dma_addr;
};

enum hi_sfc_cmd_rw_e {
	HI_SFC_CMD_WRITE_E = 0x0,
	HI_SFC_CMD_READ_E = 0x1,
};

enum hi_sfc_bus_flash_size_e {
	HI_FLASH_SIZE_0_E     = 0x0,
	HI_FLASH_SIZE_512K_E  = 0x1,
	HI_FLASH_SIZE_1MB_E   = 0x2,
	HI_FLASH_SIZE_2MB_E   = 0x3,
	HI_FLASH_SIZE_4MB_E   = 0x4,
	HI_FLASH_SIZE_8MB_E   = 0x5,
	HI_FLASH_SIZE_16MB_E  = 0x6,
	HI_FLASH_SIZE_32MB_E  = 0x7,
	HI_FLASH_SIZE_64MB_E  = 0x8,
	HI_FLASH_SIZE_128MB_E = 0x9,
	HI_FLASH_SIZE_256MB_E = 0xa,
	HI_FLASH_SIZE_512MB_E = 0xb,
	HI_FLASH_SIZE_1GB_E   = 0xc,
	HI_FLASH_SIZE_2GB_E   = 0xd,
	HI_FLASH_SIZE_4GB_E   = 0xe,
	HI_FLASH_SIZE_8GB_E   = 0xf
};

enum hi_spi_nor_addr_cycle_e {
	HI_SPI_NOR_ADDR_CYCLE_3_E = 0x3,
	HI_SPI_NOR_ADDR_CYCLE_4_E = 0x4
};

void hi_spi_nor_drv_init(void);
int32_t hi_spi_nor_drv_dma_read(struct hi_sfc_host *host, uint8_t *buf,
	uint32_t src_addr, uint32_t len);
int32_t hi_spi_nor_drv_dma_write(struct hi_sfc_host *host, uint8_t *buf,
	uint32_t dst_addr, uint32_t len);
int32_t hi_spi_nor_drv_reg_read(struct hi_sfc_host *host, uint8_t *buf,
	uint32_t src_addr, uint32_t len);
int32_t hi_spi_nor_drv_reg_write(struct hi_sfc_host *host, uint8_t *buf,
	uint32_t dst_addr, uint32_t len);
int32_t hi_spi_nor_drv_erase_sector(const struct hi_sfc_host *host, uint32_t dst_addr,
	uint32_t erase_len);
int32_t hi_spi_nor_drv_write(struct hi_sfc_host *host, const uint8_t *buf,
	uint32_t dst_addr, uint32_t len);
int32_t hi_spi_nor_drv_read(struct hi_sfc_host *host, const uint8_t *buf, uint32_t src_addr,
	uint32_t len);

#endif /* __HI_SPI_NOR_DRV_H__ */
