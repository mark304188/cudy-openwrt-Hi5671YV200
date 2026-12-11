/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: Common header file of the nand driver interface
 * Author: hsan
 * Create: 2013-4-20
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_NAND_H__
#define __HI_NAND_H__

#include <hi_types.h>
#include <hi_fmc.h>

#define HI_NAND_INNER_ECC_EN        1
#define HI_NAND_INNER_ECC_DIS       0

#define LOW_FOUR_BYTE               ((1<<6) | (1<<7))
#define READ_ID_LEN                 0x5

#define HI_SPI_NAND_STATUS_BUSY                  0x01
#define HI_SPI_NAND_STATUS_WRITE_ENABLE          0x02
#define HI_SPI_NAND_STATUS_ERASE_FAIL            0x04
#define HI_SPI_NAND_STATUS_WRITE_FAIL            0x08

#define HI_SPI_NAND_STD_E                        0x0
#define HI_SPI_NAND_DUALIN_DUALOUT_E             0x1
#define HI_SPI_NAND_DUAL_IO_E                    0x2
#define HI_SPI_NAND_QUADIN_QUADOUT_E             0x3
#define HI_SPI_NAND_QUAD_IO_E                    0x4
#define HI_SPI_NAND_STD_READ_DUMMY_NUM           0x1
#define HI_SPI_NAND_QUAD_READ_DUMMY_NUM          0x2
#define HI_SPI_NAND_WRITE_DUMMY_NUM              0x0
#define HI_SPI_NAND_CMD_READ                     0x03 /* Read Data bytes */
#define HI_SPI_NAND_CMD_READ_DUAL                0x3B /* fast read dual output */
#define HI_SPI_NAND_CMD_READ_QUAD                0x6B /* fast read quad output */
#define HI_SPI_NAND_CMD_READ_DUAL_ADDR           0xBB /* Dual I/O High Performance Read */
#define HI_SPI_NAND_CMD_READ_QUAD_ADDR           0xEB /* Quad I/O High Performance Read */
#define HI_SPI_NAND_CMD_PP                       0x02 /* Page Programming */
#define HI_SPI_NAND_CMD_WRITE_DUAL               0xA2 /* fast program dual input */
#define HI_SPI_NAND_CMD_WRITE_QUAD               0x32 /* fast program quad input */

/* Standard spi nand flash Command */
#define HI_SPI_NAND_CMD_READ_ID                  0x9F
#define HI_SPI_NAND_CMD_READ_PAGE                0x13
#define HI_SPI_NAND_CMD_WRITE_PAGE               0x10
#define HI_SPI_NAND_CMD_READ_CACHE               0x03
#define HI_SPI_NAND_CMD_WRITE_CACHE              0x02
#define HI_SPI_NAND_CMD_WRITE_FEATURE            0x1F
#define HI_SPI_NAND_CMD_READ_FEATURE             0x0F
#define HI_SPI_NAND_CMD_ERASE                    0xD8
#define HI_SPI_NAND_CMD_RESET                    0xff

#define HI_NAND_ERASE_CMD                        0xd060

#define HI_NAND_DEFAULT_PAGE_SIZE   2048
#define HI_NAND_DEFAULT_BLOCK_SIZE  64

/* Maximum NAND ID length */
#define HI_NAND_ID_MAX_LEN          8

/* A maximum of 8 KB pages are supported */
#define HI_NAND_MAX_PAGE_SIZE       0x2000

/* In ECC0 mode, the maximum length is 512 bytes. In non-ECC0 mode, the length is HI_NFC_ECC_OOB_SIZE. */
#define HI_NAND_MAX_OOB_SIZE        0x200

enum hi_nand_block_size_e {
	HI_NAND_BLOCK_SIZE_64_E  = 0x00, /* 64 page */
	HI_NAND_BLOCK_SIZE_128_E = 0x01, /* 128 page */
	HI_NAND_BLOCK_SIZE_256_E = 0x02, /* 256 page */
};

enum hi_page_size_e {
	HI_NAND_PAGE_2K_E = 0x01,
	HI_NAND_PAGE_4K_E = 0x02,
	HI_NAND_PAGE_8K_E = 0x03,
	HI_NAND_PAGE_16K_E = 0x04,
};

enum hi_spi_nand_read_uid_if {
	HI_SPI_NAND_READ_UID_IF_OTP = 0x0,
	HI_SPI_NAND_READ_UID_IF_MAX,
};

struct hi_spi_nand_rw_cfg_s {
	uint8_t read_if_type;
	uint8_t read_cmd;
	uint8_t read_dummy_num;
	uint8_t write_if_type;
	uint8_t write_cmd;
	uint8_t write_dummy_num;
	uint8_t rsv[2];
};

/* Basic parameters of the NAND chip. The data structure must match the kernel. */
#define FLASH_CHIP_NAME_MAX_LEN 64
struct hi_nand_spec {
	uint32_t options; /* Retains support for standard linux kernels */
	uint32_t chip_size; /* The unit is byte. The maximum value is 4 GB. */
	uint32_t block_size;
	uint32_t page_size;
	uint32_t oob_size;
	uint32_t page_shift;
	uint32_t erase_shift;
	uint32_t bbt_erase_shift;
	uint32_t bbt_len;
	uint32_t ecc_type; /* Support 1bit/4bit/8bit/24bit */
	uint8_t read_addr_cycle;
	uint8_t write_addr_cycle;
	uint8_t erase_addr_cycle;
	uint8_t unique_id_if;
	struct hi_spi_nand_rw_cfg_s spi_nand_rw_cfg;
	uint8_t protect_feature_reg; /* feature reg:0xA0 */
	uint8_t config_feature_reg; /* feature reg:0xB0 */
	uint8_t status_feature_reg; /* feature reg:0xC0 */
};

struct hi_nand_chip {
	struct hi_nand_spec spec;
	char *name;
	uint8_t *oob_poi;
	struct hi_nand_buffers *buffers;
	uint8_t *bbt;
	void *priv;
	char nand_flash_type;
};

/* List of the standard NAND flash used by the BOOTROM */
struct hi_nand_dev {
	uint8_t id;
	uint8_t ecc_type;
	uint8_t page_size;
	uint8_t block_size;
};

/* List of standard NAND flash memory used by the BOOTRAM */
struct hi_nand_ids_s {
	struct hi_nand_dev dev;
	char *name;
	uint32_t page_size;
	uint32_t chip_size; /* The unit is MB. The maximum value is 4096. */
	uint32_t erase_size;
	uint8_t read_addr_cycle;
	uint8_t write_addr_cycle;
	uint8_t erase_addr_cycle;
	uint8_t rsv;
	uint32_t options;
	struct hi_spi_nand_rw_cfg_s spi_nand_rw_cfg;
};

/* List of non-standard NAND flash memory used by the BOOTROM */
struct hi_nand_spl_dev {
	uint8_t id[8]; /* A maximum of 8 IDs are supported. */
	uint8_t id_len;                 /* ID Length */
	uint8_t ecc_type;
	uint8_t page_size;
	uint8_t block_size;
	uint8_t read_addr_cycle;
	uint8_t write_addr_cycle;
	uint8_t erase_addr_cycle;
	uint8_t rsv;
};

/* Non-standard NAND flash memory used by the BOOTRAM */
struct hi_nand_spl_ids_s {
	struct hi_nand_spl_dev dev;
	char *name;
	uint32_t chip_size; /* The unit is MB. The maximum value is 4096. */
	uint32_t page_size;
	uint32_t erase_size;
	uint32_t oob_size;
	uint8_t read_addr_cycle;
	uint8_t write_addr_cycle;
	uint8_t erase_addr_cycle;
	uint8_t rsv;
	uint32_t options;
	struct hi_spi_nand_rw_cfg_s spi_nand_rw_cfg;
	uint32_t(*config)(void);
};

enum hi_nand_ecc_type_e {
	HI_NAND_ECC_0BIT_E  = 0x0,
	HI_NAND_ECC_4BIT_E  = 0x1,
	HI_NAND_ECC_8BIT_E  = 0x2,
	HI_NAND_ECC_12BIT_E = 0x3,
	HI_NAND_ECC_14BIT_E = 0x4,
	HI_NAND_ECC_20BIT_E = 0x5,
	HI_NAND_ECC_32BIT_E = 0x6,
};

enum hi_nand_op_e {
	HI_NAND_READ_E      = 0x0,
	HI_NAND_WRITE_E     = 0x1,
	HI_NAND_READ_OOB_E  = 0x2,
	HI_NAND_WRITE_OOB_E = 0x3,
	HI_NAND_ERASE_E     = 0x4,
};

enum hi_nand_addr_cycle_e {
	HI_NAND_ADDR_CYCLE_0_E,
	HI_NAND_ADDR_CYCLE_1_E,
	HI_NAND_ADDR_CYCLE_2_E,
	HI_NAND_ADDR_CYCLE_3_E,
	HI_NAND_ADDR_CYCLE_4_E,
	HI_NAND_ADDR_CYCLE_5_E
};

enum hi_nand_flash_type_e {
	HI_SPI_NAND_E = 0x1,
	HI_NAND_E = 0x2
};

struct hi_page_size_map {
	uint32_t page_size;
	uint8_t value;
};

struct hi_ecc_type_map {
	uint32_t ecc_type;
	uint8_t value;
};

struct hi_block_size_map {
	uint32_t block_size;
	uint8_t value;
};

void hi_nand_boot_set_spec(uint8_t *buffer, uint32_t *spec_len, enum hi_flash_type flash_type);
uint32_t hi_nand_get_block_size(void);
int32_t hi_nand_read(uint8_t *buf, uint32_t offset, uint32_t len);
int32_t hi_nand_oob_read(uint8_t *buf, uint32_t offset);
int32_t hi_nand_probe(uintptr_t dma_base);

#endif /* __HI_NAND_H__ */
