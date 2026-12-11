/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: private header file of spi flash write protect.
 * Author: Hisilicon
 * Create: 2021-05-07
 * History: 2021-05-08
 */

#ifndef __HI_WP_PRIVATE_H__
#define __HI_WP_PRIVATE_H__

#include <hi_types.h>
#include "hi_spi_flash_protect.h"

#define X (-1) /* don't care */
#define NA (-0xF) /* don't exist */
#define HI_SPI_FLASH_ID_MAX_LEN (8)

#define HI_WP_REG_POS_0 0x0
#define HI_WP_REG_POS_1 0x1
#define HI_WP_REG_POS_2 0x2
#define HI_WP_REG_POS_3 0x3
#define HI_WP_REG_POS_4 0x4
#define HI_WP_REG_POS_5 0x5
#define HI_WP_REG_POS_6 0x6
#define HI_WP_REG_POS_7 0x7

#define HI_WP_REG_BP_BITNUM_3 0x3
#define HI_WP_REG_BP_BITNUM_4 0x4

struct hi_wp_modifier_bits {
	uint32_t sec; /* if 1, bp bits describe sectors */
	uint32_t tb; /* value of top/bottom select bit */
};

struct hi_wp_range {
	uint32_t start; /* starting address */
	uint32_t len; /* len */
};

struct hi_wp_range_descriptor {
	struct hi_wp_modifier_bits m;
	uint32_t bp; /* block protect bitfield */
	struct hi_wp_range range;
};

struct wp_register_layout {
	uint32_t bp0_pos; /* position of BP0 */
	uint32_t bp_bits; /* number of block protect bits */
	uint32_t tb_pos; /* position of sec */
	uint32_t sec_pos; /* position of tb */
	uint32_t srp0_pos; /* position of status register protect enable bit */
	uint32_t srp1_pos; /* position of status register protect enable bit */
	uint32_t wp_e_pos; /* position of status register protect enable bit */
};

struct wp_register_value {
	uint32_t bp; /* value of BP */
	uint32_t tb; /* value of tb */
	uint32_t sec; /* value of sec */
	uint32_t srp0; /* value of status register protect enable bit */
	uint32_t srp1; /* value of status register protect enable bit */
	uint32_t wp_e; /* value of status register protect enable bit */
};

struct hi_spi_nand_cfg {
	uint8_t status_reg_addr;
	uint8_t config_reg_addr;
	uint8_t read_reg_cmd;
	uint8_t write_reg_cmd;
};

struct hi_spi_nor_cfg {
	uint8_t read_status_reg_cmd; /* reg 1 */
	uint8_t write_status_reg_cmd;
	uint8_t read_config_reg_cmd; /* reg 2 */
	uint8_t write_config_reg_cmd;
};

struct hi_spi_flash_wp_ids {
	uint8_t uac_id[HI_SPI_FLASH_ID_MAX_LEN];
	uint32_t id_len;
	struct hi_spi_nand_cfg hi_spi_nand_cfg;
	struct hi_spi_nor_cfg hi_spi_nor_cfg;
	struct hi_spi_flash_wp *wp;
	uint32_t(*config)(void);
	void(*read_status)(struct wp_register_value *regval);
	void(*write_bp)(const struct wp_register_value *regval);
	void(*write_srp)(const struct wp_register_value *regval);
};

#endif /* __HI_WP_PRIVATE_H__ */
