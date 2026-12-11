/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: Common header file of the driver interface for spi nor flash
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#ifndef __HI_SPI_NOR_H__
#define __HI_SPI_NOR_H__

#include <hi_types.h>
#include <linux/mtd/mtd.h>

#ifndef CONFIG_MTD_HISI_SFC_CHIPNUM
#define CONFIG_MTD_HISI_SFC_CHIPNUM 1
#endif

#define HI_SFC_MAX_CHIP_CS          1

#define HI_SPI_ID_MAX_LEN           8

/* hisi spi flash commands */
#define HI_SPI_CMD_WREN             0x06 /* Write Enable */
#define HI_SPI_CMD_WSTATUS          0x01 /* Write status */

#define HI_SPI_CMD_SE_4K            0x20 /* 4KB  sector Erase */
#define HI_SPI_CMD_SE_32K           0x52 /* 32KB sector Erase */
#define HI_SPI_CMD_SE               0xD8 /* 64KB Sector Erase */
#define HI_SPI_CMD_4SE              0xDC /* followed by a 4-byte address */
#define HI_SPI_CMD_BE               0xC7 /* chip erase */

#define HI_SPI_CMD_RDSR             0x05 /* Read Status Register */
#define HI_SPI_CMD_WRSR             0x01 /* Write Status Register */
#define HI_SPI_CMD_RDCF_MXIC        0x15 /* Read mxic config Register */
#define HI_SPI_CMD_RDCF             0x35 /* Read Config Register */
#define HI_SPI_CMD_RDSR2            0x35 /* Read Status Register-2 */
#define HI_SPI_CMD_WRSR2            0x31 /* Write Status Register-2 */
#define HI_SPI_CMD_RDID             0x9F /* Read Identification */

#define HI_SPI_CMD_4BYTE_ENTER      0xB7 /* Enter 4byte address mode */
#define HI_SPI_CMD_4BYTE_EXIT       0xE9 /* Exit 4byte address mode */

#define HI_SPI_CMD_PP               0x02 /* Page Programming */
#define HI_SPI_CMD_4PP              0x12 /* Page Programming followed by a 4-byte address */
#define HI_SPI_CMD_WRITE_DUAL       0xA2 /* fast program dual input */
#define HI_SPI_CMD_WRITE_QUAD       0x32 /* fast program quad input */
#define HI_SPI_CMD_4WRITE_QUAD      0x34 /* fast program quad input followed by a 4-byte address */

#define HI_SPI_CMD_READ             0x03 /* Read Data bytes */
#define HI_SPI_CMD_4READ            0x13 /* Read Data bytes followed by a 4-byte address */
#define HI_SPI_CMD_FAST_READ        0x0B /* Read Data Bytes at Higher Speed */
#define HI_SPI_CMD_FAST_4READ       0x0C /* Read Data Bytes at Higher Speed followed by a 4-byte address */
#define HI_SPI_CMD_READ_DUAL        0x3B /* fast read dual output */
#define HI_SPI_CMD_4READ_DUAL       0x3C /* fast read dual output followed by a 4-byte address */
#define HI_SPI_CMD_READ_QUAD        0x6B /* fast read quad output */
#define HI_SPI_CMD_4READ_QUAD       0x6C /* fast read quad output followed by a 4-byte address */

#define HI_SPI_CMD_IO_READ_QUAD     0xEB /* Quad I/O Read */
#define HI_SPI_CMD_IO_4READ_QUAD    0xEC /* Quad I/O Read followed by a 4-byte address */

enum hi_sfc_if_e {
	HI_SFC_IF_STD_E             = 0x0,
	HI_SFC_IF_DUALIN_DUALOUT_E  = 0x1,
	HI_SFC_IF_DUAL_IO_E         = 0x2,
	HI_SFC_IF_QUADIN_DUALOUT_E  = 0x3,
	HI_SFC_IF_QUAD_IO_E         = 0x4,
};

enum hi_sfc_clk_e {
	HI_SFC_CLK_125M_E = 0x0,
	HI_SFC_CLK_100M_E = 0x1,
	HI_SFC_CLK_83_3M_E = 0x2,
	HI_SFC_CLK_62_5M_E = 0x3,
};

struct hi_sfc_ops {
	enum hi_sfc_if_e mem_if_type;
	uint8_t dummy_bytes;
	uint8_t cmd;
};

struct hi_sfc_uid_ops {
	uint32_t cmd;
	uint32_t dummy_num;
	uint32_t addr;
	uint32_t length;
	uint32_t rsv[4];
};

struct hi_sfc_spec {
	uint32_t chip_size;
	uint32_t erase_size;
	uint32_t page_size;
	struct hi_sfc_ops wr_ops;
	struct hi_sfc_ops rd_ops;
	struct hi_sfc_uid_ops uid_ops;
	uint8_t erase_cmd;
};

struct hi_sfc_chip {
	struct mtd_info mtd;
	struct hi_sfc_spec spec;
	uint32_t total_size;
	void *priv;
};

struct hi_sfc_ids_s {
	char *name;
	uint8_t uac_id[HI_SPI_ID_MAX_LEN];
	uint32_t id_len;
	uint32_t chip_size;
	uint32_t erase_size;
	uint32_t page_size;
	struct hi_sfc_ops wr_ops;
	struct hi_sfc_ops rd_ops;
	struct hi_sfc_uid_ops uid_ops;
	uint8_t erase_cmd;
	enum hi_sfc_clk_e if_clk;
	void(*config)(void);
};

void hi_sfc_boot_set_spec(uint8_t *buffer, uint32_t *spec_len);
struct hi_sfc_ids_s *hi_spi_nor_tbl_get_flash_type(uint8_t *id, uint32_t len);
uint32_t hi_spi_nor_drv_read_reg(uint32_t *value, uint8_t cmd, uint32_t len);
uint32_t hi_spi_nor_drv_write_reg(uint32_t value, uint8_t cmd, uint32_t len);
void hi_spi_nor_drv_cmd_send(uint8_t cmd);
int32_t hi_spi_nor_drv_register(void);
void hi_spi_nor_drv_read_id(uint8_t *buf, uint8_t id_len);

#endif /* __HI_SPI_NOR_H__ */
