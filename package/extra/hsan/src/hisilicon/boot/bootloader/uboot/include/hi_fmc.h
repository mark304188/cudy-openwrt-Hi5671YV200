/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2016-2019. All rights reserved.
 * Description: header files
 * Author: hsan
 * Create: 2016-12-24
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_FMC_H__
#define __HI_FMC_H__

#include <hi_register.h>
#include <hi_types.h>

struct hi_fmc_priv {
	uintptr_t reg_base;
	uintptr_t mem_base;
};

#ifndef CONFIG_HIFMC_MAX_CHIP
#define CONFIG_HIFMC_MAX_CHIP    1
#endif

#define HI_FMC_REG_CFG               0x00
#define HI_FMC_REG_GLOBAL_CFG        0x04
#define HI_FMC_REG_TIMINT_SPI_CFG    0x08
#define HI_FMC_REG_PND_PWIDTH_CFG    0x0C
#define HI_FMC_REG_FMC_INT           0x18
#define HI_FMC_REG_FMC_INT_EN        0x1C
#define HI_FMC_REG_FMC_INT_CLR       0x20
#define HI_FMC_REG_CMD               0x24
#define HI_FMC_REG_ADDRH             0x28
#define HI_FMC_REG_ADDRL             0x2C
#define HI_FMC_REG_OP_CFG            0x30
#define HI_FMC_REG_DATA_NUM          0x38
#define HI_FMC_REG_OP                0x3C
#define HI_FMC_REG_DMA_LEN           0x40
#define HI_FMC_REG_DMA_SADDR_D0      0x4C
#define HI_FMC_REG_DMA_SADDR_D1      0x50
#define HI_FMC_REG_DMA_SADDR_OOB     0x5C
#define HI_FMC_REG_OP_CTRL           0x68
#define HI_FMC_REG_FLASH_INFO        0xAC

#define HI_OP_MODE_BOOT    0
#define HI_OP_MODE_NORMAL  1

#define START_REG_OP       0x1
#define EN_READ_STATUS     0x1
#define EN_READ_DATA       0x1
#define EN_WAIT_READY      0x1
#define EN_CMD_2           0x1
#define EN_WRITE_DATA      0x1
#define EN_DAAR            0x1
#define EN_CMD1            0x1
#define EN_DUMMY           0x1

#define READY_DMA_OP        0x1
#define USE_DMA_READ        0x0
#define USE_DMA_WRITE       0x1
#define READ_TOTAL_PAGE     0x0
#define READ_ONLY_OOB       0x1

union hi_fmc_reg_cfg {
	struct {
		uint32_t op_mode : 1;
		uint32_t flash_sel : 2;
		uint32_t page_size : 2;
		uint32_t ecc_type : 3;
		uint32_t block_size : 2;
		uint32_t spi_nor_addr_mode : 1;
		uint32_t spi_nand_plane_en : 2;
		uint32_t nf_mode : 3;
		uint32_t resv_0 : 16;
	} bits;
	uint32_t value;
};

union hi_fmc_fmc_op_cfg {
	struct {
		uint32_t dummy_num : 4;
		uint32_t addr_num : 3;
		uint32_t mem_if_type : 3;
		uint32_t force_cs_en : 1;
		uint32_t fm_cs : 2;
		uint32_t oen_multicycle : 1;
		uint32_t resv_0 : 18;
	} bits;
	uint32_t value;
};

union hi_fmc_fmc_op {
	struct {
		uint32_t reg_op_start : 1;
		uint32_t read_status_en : 1;
		uint32_t read_data_en : 1;
		uint32_t wait_ready_en : 1;
		uint32_t cmd2_en : 1;
		uint32_t write_data_en : 1;
		uint32_t addr_en : 1;
		uint32_t cmd1_en : 1;
		uint32_t dummy_en : 1;
		uint32_t read_id_en : 1;
		uint32_t rw_reg_en : 1;
		uint32_t reserved : 21;
	} bits;
	uint32_t value;
};

union hi_fmc_fmc_op_ctrl {
	struct {
		uint32_t dma_op_ready : 1;
		uint32_t rw_op : 1;
		uint32_t resv_0 : 2;
		uint32_t rd_op_sel : 2;
		uint32_t wr_op_sel : 2;
		uint32_t wr_opcode : 8;
		uint32_t rd_opcode : 8;
		uint32_t resv_1 : 8;
	} bits;
	uint32_t value;
};

union hi_reg_bootinfo {
	struct {
		uint32_t flash_type : 2;
		uint32_t boot_region : 1;
		uint32_t boot_index :  2;
		uint32_t resv1 : 11;
		uint32_t boot_mode : 2;
		uint32_t resv2 : 14;
	} bits;
	uint32_t value;
};

union hi_fmc_global_cfg {
	struct {
		uint32_t resv_0 : 2;
		uint32_t randomizer_en : 1;
		uint32_t rd_delay : 3;
		uint32_t wp_en : 1;
		uint32_t cs_ctrl : 1;
		uint32_t rb_sel : 1;
		uint32_t edo_mode : 1;
		uint32_t resv_1 : 1;
		uint32_t ddr_mode : 1;
		uint32_t sample_point : 4;
		uint32_t read_retry_en : 1;
		uint32_t read_retry_option_num : 2;
		uint32_t resv_2 : 1;
		uint32_t ddr_mode_byp : 1;
		uint32_t resv_3 : 11;
	} bits;

	uint32_t value;
};

enum hi_flash_type {
	HI_FLASH_TYPE_SPI_NOR_E = 0x0,
	HI_FLASH_TYPE_NAND_E = 0x1,
	HI_FLASH_TYPE_SPI_NAND_E = 0x2,
	HI_FLASH_TYPE_EMMC = 0x3,
	HI_FLASH_TYPE_COUNT_E,
};

#define HI_FLASH_SEL_SPI_NOR   0x0
#define HI_FLASH_SEL_NAND      0x2
#define HI_FLASH_SEL_SPI_NAND  0x1
#define HI_FLASH_SEL_EMMC      0x3

#define HI_ECC_TYPE_0_BIT   0x0
#define HI_ECC_TYPE_4_BIT   0x1
#define HI_ECC_TYPE_8_BIT   0x2
#define HI_ECC_TYPE_12_BIT  0x3
#define HI_ECC_TYPE_14_BIT  0x4
#define HI_ECC_TYPE_20_BIT  0x5
#define HI_ECC_TYPE_32_BIT  0x6

/* dma_err | err_alarm | err_inval */
#define HI_FMC_ECCERR_INTMASK (0x7 << 3)

uint32_t hi_fmc_read(uint32_t offset);
void hi_fmc_write(uint32_t offset, uint32_t val);
enum hi_flash_type hi_flash_get_type(void);
void hi_fmc_mode_normal(void);
void hi_fmc_set_cs(uint32_t fm_cs);
int32_t hi_fmc_status_check(uint32_t *reg);
int32_t hi_fmc_write_reg_en(void);
void  hi_fmc_opmode_set(uint32_t opmode);
uint32_t hi_fmc_get_block_size(void);
uint32_t hi_fmc_get_page_size(void);
uint32_t hi_fmc_get_ecctype(void);
void hi_fmc_ecctype_set(uint32_t ecc_value);
int32_t hi_fmc_wp_en_set(uint32_t en);
int32_t hi_fmc_wp_en_check(void);
uint32_t hi_fmc_int_status_get(uint32_t int_mask);
void hi_fmc_int_en_set(uint32_t int_mask, uint32_t enable);
void hi_fmc_int_clr_set(uint32_t int_mask);
void hi_fmc_reg_dump(void);
uint32_t hi_get_fmc_cs(void);
void hi_fmc_set_randomizer(int32_t enable);

#endif /* __HI_FMC_H__ */
