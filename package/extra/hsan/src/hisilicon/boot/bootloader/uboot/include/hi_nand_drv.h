/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: nand core driver file
 * Author: hsan
 * Create: 2013-4-20
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_NAND_DRV_H__
#define __HI_NAND_DRV_H__
#include <mtd.h>
#include <hi_fmc.h>
#include <hi_nand.h>
#include <hi_types.h>
#include <linux/mtd/rawnand.h>

#define HI_FLASH_ERASED_VAL 0xff

#ifndef CONFIG_SYS_NAND_DRIVER_ECC_LAYOUT
#define CONFIG_SYS_NAND_DRIVER_ECC_LAYOUT
#endif

#define HI_NFC_ECC_DEFAULT_OOB_SIZE     32

#define HI_NFC_MAX_DMA_BUF_LEN          0x1000

enum hi_nand_addr_num_e {
	HI_NAND_ADDR_NUM_5CYCLE_E = 0x0,
	HI_NAND_ADDR_NUM_4CYCLE_E = 0x1,
};

enum hi_nand_bus_width_e {
	HI_NAND_BUS_WIDTH_8BIT_E = 0x0,
	HI_NAND_BUS_WIDTH_16BIT_E = 0x1,
};

struct hi_nand_host;

typedef int32_t(*hi_nand_init_cb)(struct hi_nand_host *host);
typedef int32_t(*hi_nand_read_cb)(struct hi_nand_host *host, uint32_t src_addr);
typedef int32_t(*hi_nand_read_oob_cb)(struct hi_nand_host *host, uint32_t src_addr);
typedef int32_t(*hi_nand_reset_cb)(void);

struct hi_nand_host {
	struct hi_nand_chip *chip;
	struct mtd_info *mtd;
	dma_addr_t dma;
	dma_addr_t dma_extern;
	dma_addr_t dma_oob;
	uint8_t *buffer;
	uint8_t *buffer_extern;
	uint8_t *oob_buffer;
	uint32_t offset;
	uint32_t column;
	uint32_t command;
	uint32_t page_addr;
	uint32_t chip_sel;
	uint32_t hi_options; /* bit[0]: HI_NAND_INNER_ECC_EN */
	hi_nand_init_cb init;
};

struct hi_nand_func_s {
	hi_nand_init_cb     init;
	hi_nand_read_cb     read;
	hi_nand_read_oob_cb read_oob;
	hi_nand_reset_cb    reset;
};

struct hi_nand_chip *hi_nand_get_flashinfo(void);
struct hi_nand_chip *hi_spi_nand_get_flashinfo(void);
int32_t hi_spi_nand_init(struct nand_chip *nand);
int32_t hi_nand_init(struct nand_chip *nand);
int32_t hi_spi_nand_drv_write_feature(uint8_t addr, uint8_t cmd, uint8_t data);
int32_t hi_spi_nand_drv_read_feature(uint8_t addr, uint8_t cmd, uint8_t *data);

#endif /* __HI_NAND_DRV_H__ */
