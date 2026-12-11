/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: spi flash ids and init config
 * Author: hsan
 * Create: 2013-8-1
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <hi_types.h>
#include <hi_bit.h>
#include <hi_comdef.h>
#include <hi_spi_nor.h>
#include <hi_fmc.h>

#define HI_NOR_FLASH_LATENCY_CODE_MASK 0xC0
#define HI_NOR_FLASH_BP_MASK 0xE3
#define HI_THREE_ID_LEN 0x3
#define HI_FOUR_ID_LEN 0x4

static void hi_spi_nor_mx25l12835f_config(void)
{
	uint32_t value;

	hi_spi_nor_drv_read_reg(&value, HI_SPI_CMD_RDSR, 1);

	hi_set_bit(value, 6); /* 6 Shift left 6bit */

	hi_spi_nor_drv_write_reg(value, HI_SPI_CMD_WRSR, 1);

	/* 3 bytes addr mode */
	value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_clr_bit(value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, value);
}

static void hi_spi_nor_mt25ql128_config(void)
{
	uint32_t value;

	/* 3 bytes addr mode */
	value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_clr_bit(value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, value);
}

static void hi_spi_nor_w25q64fv_config(void)
{
	uint32_t value;

	hi_spi_nor_drv_read_reg(&value, HI_SPI_CMD_RDCF, 1);

	/* set QE bit and clear CMP  */
	hi_set_bit(value, 1);
	hi_clr_bit(value, 6); /* 6 Shift left 6bit */
	hi_spi_nor_drv_write_reg(value, HI_SPI_CMD_WRSR2, 1);

	/* clear BP bit */
	hi_spi_nor_drv_write_reg(0x0, HI_SPI_CMD_WRSR, 1);

	/* 3 bytes addr mode */
	value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_clr_bit(value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, value);
}

static void hi_spi_nor_en25qx128a_config(void)
{
	uint32_t value;

	hi_spi_nor_drv_read_reg(&value, HI_SPI_CMD_RDCF, 1);

	/* set QE bit and clear CMP  */
	hi_set_bit(value, 1);
	hi_clr_bit(value, 6); /* 6 Shift left 6bit */
	hi_spi_nor_drv_write_reg(value, HI_SPI_CMD_WRSR2, 1);

	/* clear BP bit */
	hi_spi_nor_drv_write_reg(0x0, HI_SPI_CMD_WRSR, 1);

	/* 3 bytes addr mode */
	value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_clr_bit(value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, value);
}

static void hi_spi_nor_s25fl512s_config(void)
{
	uint32_t status;
	uint32_t config;
	uint32_t reg_value;

	hi_spi_nor_drv_read_reg(&status, HI_SPI_CMD_RDSR, 1);

	hi_spi_nor_drv_read_reg(&config, HI_SPI_CMD_RDCF, 1);

	config |= HI_NOR_FLASH_LATENCY_CODE_MASK;
	hi_set_bit(config, 1);
	status &= HI_NOR_FLASH_BP_MASK;
	status |= config << 8; /* 8 Shift left 8bit */

	hi_spi_nor_drv_write_reg(status, HI_SPI_CMD_WRSR, 2); /* 2 reg write lenth */

	hi_spi_nor_drv_read_reg(&status, HI_SPI_CMD_RDSR, 1);

	hi_spi_nor_drv_read_reg(&config, HI_SPI_CMD_RDCF, 1);

	/* 4 bytes addr mode */
	reg_value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_set_bit(reg_value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, reg_value);
}

static void hi_spi_nor_s25fl256s_config(void)
{
	uint32_t status;
	uint32_t config;
	uint32_t reg_value;

	hi_spi_nor_drv_read_reg(&status, HI_SPI_CMD_RDSR, 1);

	hi_spi_nor_drv_read_reg(&config, HI_SPI_CMD_RDCF, 1);

	config |= HI_NOR_FLASH_LATENCY_CODE_MASK;
	hi_set_bit(config, 1);
	status &= HI_NOR_FLASH_BP_MASK;
	status |= config << 8; /* 8 Shift left 8bit */

	hi_spi_nor_drv_write_reg(status, HI_SPI_CMD_WRSR, 2); /* 2 reg write lenth */

	/* 4 bytes addr mode */
	reg_value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_set_bit(reg_value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, reg_value);
}

static void hi_spi_nor_s25fl128l_config(void)
{
	uint32_t status;
	uint32_t config;
	uint32_t reg_value;

	hi_spi_nor_drv_read_reg(&status, HI_SPI_CMD_RDSR, 1);

	hi_spi_nor_drv_read_reg(&config, HI_SPI_CMD_RDCF, 1);

	hi_set_bit(config, 1);
	status &= HI_NOR_FLASH_BP_MASK;
	status |= config << 8; /* 8 Shift left 8bit */

	hi_spi_nor_drv_write_reg(status, HI_SPI_CMD_WRSR, 2); /* 2 reg write lenth */

	reg_value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_clr_bit(reg_value, 10); /* 10 Set the 10th bit to 0 */
	hi_fmc_write(HI_FMC_REG_CFG, reg_value);
}

static void hi_spi_nor_4byte_config(void)
{
	uint32_t value;

	hi_spi_nor_drv_cmd_send(HI_SPI_CMD_4BYTE_ENTER);
	value = hi_fmc_read(HI_FMC_REG_CFG);
	hi_set_bit(value, 0xA);
	hi_fmc_write(HI_FMC_REG_CFG, value);
}

static void hi_spi_nor_w25q256jv_config(void)
{
	hi_spi_nor_4byte_config();
}

static void hi_spi_nor_mt25ql128ab_config(void)
{
	hi_spi_nor_4byte_config();
}

static void hi_spi_nor_gd25b256d_config(void)
{
	hi_spi_nor_4byte_config();
}

static void hi_spi_nor_mx25l25673g_config(void)
{
	hi_spi_nor_4byte_config();
}

/* spi dev table */
static struct hi_sfc_ids_s g_spi_ids[] = {
	/* chip name | chip id | id len | chip size | erase size | if type | dummy byte | write cmd | read cmd */
	/* read uid cmd | Spansion */
	{
		"MT25QL128",
		{ 0x20, 0xBA, 0x18 },
		HI_THREE_ID_LEN,
		0x1000000, /* chip_size 16MB */
		0x10000,   /* erase_size 64KB */
		0x100,     /* page_size 256 Bytes */

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_WRITE_QUAD },
		{ HI_SFC_IF_QUAD_IO_E, 5, HI_SPI_CMD_IO_READ_QUAD }, /* QUAD I/O */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */
		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_mt25ql128_config
	},

	{
		"MX25L12835F",
		{ 0xc2, 0x20, 0x18 },
		HI_THREE_ID_LEN,
		0x1000000,
		0x10000,
		0x100,

		{ HI_SFC_IF_QUAD_IO_E, 0, 0x38 }, /* 4 x I/O Page Program (4PP) Sequence */
		{ HI_SFC_IF_QUAD_IO_E, 3, HI_SPI_CMD_IO_READ_QUAD }, /* QUAD I/O */
		{ 0 },  /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_mx25l12835f_config
	},
	{
		"MX25L25635F",
		{ 0xc2, 0x25, 0x39 },
		HI_THREE_ID_LEN,
		0x2000000,
		0x10000,
		0x100,

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_WRITE_QUAD },
		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_READ_QUAD }, /* QUAD OUTPUT */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_mx25l12835f_config
	},
	{
		"W25Q128JV",
		{ 0xef, 0x40, 0x18 },
		HI_THREE_ID_LEN,
		0x1000000,
		0x10000,
		0x100,

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_WRITE_QUAD },
		{ HI_SFC_IF_QUAD_IO_E, 3, HI_SPI_CMD_IO_READ_QUAD }, /* QUAD I/O */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_w25q64fv_config
	},

	{
		"MT25QL128AB",
		{ 0x20, 0xba, 0x19, 0x10},
		HI_THREE_ID_LEN,
		0x2000000, /* chip size */
		0x10000,   /* erase size */
		0x100,     /* page size */

		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_PP },
		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_READ },
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_mt25ql128ab_config
	},

	{
		"W25Q256JV",
		{ 0xef, 0x40, 0x19 },
		HI_THREE_ID_LEN,
		0x2000000, /* chip size */
		0x10000,   /* erase size */
		0x100,     /* page size */

		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_PP },
		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_READ },
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_w25q256jv_config
	},

	{
		"GD25B256D",
		{ 0xc8, 0x40, 0x19 },
		HI_THREE_ID_LEN,
		0x2000000, /* chip size */
		0x10000,   /* erase size */
		0x100,     /* page size */

		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_PP },
		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_READ },
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_gd25b256d_config
	},
	{
		"MX25L25673G",
		{ 0xc2, 0x20, 0x19 },
		HI_THREE_ID_LEN,
		0x2000000, /* chip size */
		0x10000,   /* erase size */
		0x100,     /* page size */

		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_PP },
		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_READ },
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_mx25l25673g_config
	},

	{
		"S25FL512S",
		{ 0x01, 0x02, 0x20, 0x4d },
		HI_FOUR_ID_LEN,
		0x4000000,
		0x40000,
		0x200, /* page size */

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_4WRITE_QUAD },
		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_4READ_QUAD }, /* QUAD OUTPUT */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_4SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_s25fl512s_config
	},

	{
		"S25FL256S",
		{ 0x01, 0x02, 0x19, 0x4d },
		HI_FOUR_ID_LEN,
		0x2000000,
		0x10000,
		0x200,

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_4WRITE_QUAD },
		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_4READ_QUAD }, /* QUAD OUTPUT */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_4SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_s25fl256s_config,
	},

	{
		"S25FL128L",
		{ 0x01, 0x60, 0x18 },
		HI_THREE_ID_LEN,
		0x1000000,
		0x10000,
		0x100,

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_WRITE_QUAD },
		{ HI_SFC_IF_QUAD_IO_E, 5, HI_SPI_CMD_IO_READ_QUAD }, /* QUAD I/O */
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */

		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_s25fl128l_config,
	},
	{
		"EN25QX128A",
		{ 0x1C, 0x71, 0x18 },
		HI_THREE_ID_LEN,
		0x1000000,
		0x8000,
		0x100,

		{ HI_SFC_IF_QUADIN_DUALOUT_E, 0, HI_SPI_CMD_WRITE_QUAD },
		{ HI_SFC_IF_QUAD_IO_E, 3, HI_SPI_CMD_IO_READ_QUAD }, /* QUAD I/O */
		{ 0x5a, 1, 0x80, 12, {0}},

		HI_SPI_CMD_SE_32K,
		HI_SFC_CLK_100M_E,
		hi_spi_nor_en25qx128a_config
	},
	{
		NULL,
		{0},
		0,
		0x1000000,
		0x10000,
		0x100,

		{ HI_SFC_IF_STD_E, 0, HI_SPI_CMD_PP },
		{ HI_SFC_IF_STD_E, 1, HI_SPI_CMD_FAST_READ },
		{ 0 }, /* If the length is 0, the function is not supported or not adapted. */
		HI_SPI_CMD_SE,
		HI_SFC_CLK_100M_E,
		NULL
	}
};

struct hi_sfc_ids_s *hi_spi_nor_tbl_get_flash_type(uint8_t *id, uint32_t len)
{
	struct hi_sfc_ids_s *spi_dev = NULL;

	if (id == NULL)
		return NULL;

	for (spi_dev = g_spi_ids; spi_dev->id_len; spi_dev++) {
		if (len < spi_dev->id_len) {
			printf("ERROR! wrong id_len %u\n", spi_dev->id_len);
			continue;
		}
		if (memcmp(id, spi_dev->uac_id, spi_dev->id_len))
			continue;

		return spi_dev;
	}

	return NULL;
}
