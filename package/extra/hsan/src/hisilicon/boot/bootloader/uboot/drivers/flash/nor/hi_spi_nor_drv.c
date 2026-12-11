/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: spi nor flash driver
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <watchdog.h>
#include <hi_spi_nor.h>
#include <hi_register.h>
#include <hi_fmc.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_dma.h>
#include <securec.h>
#include "hi_spi_nor_drv.h"

#define HI_FMC_ADDRTYPE_OFFSET 10

static unsigned int g_spi_nor_flash_cs = 0;

uint32_t hi_spi_nor_drv_read_reg(uint32_t *value, uint8_t cmd, uint32_t len)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;
	int32_t ret;

	hi_fmc_write(HI_FMC_REG_CMD, cmd);

	op_cfg.value = hi_fmc_read(HI_FMC_REG_OP_CFG);
	op_cfg.bits.mem_if_type = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	hi_fmc_write(HI_FMC_REG_DATA_NUM, len);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return HI_RET_FAIL;

	ret = memcpy_s(value, sizeof(uint32_t), (void *)CONFIG_SYS_FLASH_BASE, len);
	if (ret != EOK)
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}

uint32_t hi_spi_nor_drv_write_reg(uint32_t value, uint8_t cmd, uint32_t len)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;
	uint8_t *status = (uint8_t *)CONFIG_SYS_FLASH_BASE;

	hi_fmc_wp_en_set(HI_FALSE);
	hi_fmc_write_reg_en();

	hi_fmc_write(HI_FMC_REG_CMD, cmd);
	hi_reg_write(CONFIG_SYS_FLASH_BASE, value);

	op_cfg.value = hi_fmc_read(HI_FMC_REG_OP_CFG);
	op_cfg.bits.mem_if_type = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	hi_fmc_write(HI_FMC_REG_DATA_NUM, len);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.write_data_en = EN_WRITE_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return HI_RET_FAIL;

	while (1) {
		hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_CMD_RDSR);
		hi_fmc_write(HI_FMC_REG_DATA_NUM, 0x1);
		op.value = 0x0;
		op.bits.reg_op_start = START_REG_OP;
		op.bits.read_data_en = EN_READ_DATA;
		op.bits.cmd1_en = EN_CMD1;
		hi_fmc_write(HI_FMC_REG_OP, op.value);

		if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
			return HI_RET_FAIL;
		if (((*status) & 0x1) == 0)
			break;
	}

	hi_fmc_wp_en_set(HI_TRUE);
	return HI_RET_SUCC;
}

void hi_spi_nor_drv_cmd_send(uint8_t cmd)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	hi_fmc_write(HI_FMC_REG_CMD, cmd);

	op_cfg.value = hi_fmc_read(HI_FMC_REG_OP_CFG);
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		pr_err("FMC: send cmd:0x%x fail\n", cmd);
}

void hi_spi_nor_drv_read_id(uint8_t *buf, uint8_t id_len)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;
	int32_t ret;
	uint8_t id_length = id_len;

	if (id_length > HI_SPI_ID_MAX_LEN)
		id_length = HI_SPI_ID_MAX_LEN;

	hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_CMD_RDID);
	hi_fmc_write(HI_FMC_REG_DATA_NUM, id_length);

	op_cfg.value = hi_fmc_read(HI_FMC_REG_OP_CFG);
	op_cfg.bits.mem_if_type = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return;

	ret = memcpy_s(buf, HI_SPI_ID_MAX_LEN, (void *)CONFIG_SYS_FLASH_BASE, id_length);
	if (ret != EOK)
		return;

	return;
}

static uint32_t hi_spi_nor_drv_get_addrtype(void)
{
	uint32_t reg_value;

	reg_value = hi_fmc_read(HI_FMC_REG_CFG);
	reg_value = (reg_value & (0x1 << HI_FMC_ADDRTYPE_OFFSET)) >> HI_FMC_ADDRTYPE_OFFSET;
	if (reg_value)
		return HI_SPI_NOR_ADDR_CYCLE_4_E;
	else
		return HI_SPI_NOR_ADDR_CYCLE_3_E;
}

int32_t hi_spi_nor_drv_dma_read(struct hi_sfc_host *host, uint8_t *buf, uint32_t src_addr,
	uint32_t len)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op_ctrl op_ctrl;

	if ((src_addr + len) > host->chip->spec.chip_size) {
		pr_err("sfc drv dma read overrun!,chip size 0x%x\n", host->chip->spec.chip_size);
		return HI_RET_FAIL;
	}

	buf = (uint8_t *)(uintptr_t)hi_dma_map_single(NULL, (void *)(uintptr_t)buf, host->mtd->writesize,
		HI_DMA_FROM_DEVICE);

	hi_fmc_write(HI_FMC_REG_ADDRL, src_addr);
	hi_fmc_write(HI_FMC_REG_ADDRH, 0);
	hi_fmc_write(HI_FMC_REG_DMA_SADDR_D0, (uint32_t)(uintptr_t)buf);
	hi_fmc_write(HI_FMC_REG_DMA_LEN, len);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = host->chip->spec.rd_ops.mem_if_type;
	op_cfg.bits.addr_num = hi_spi_nor_drv_get_addrtype() & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = host->chip->spec.rd_ops.dummy_bytes & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op_ctrl.value = 0x0;
	op_ctrl.bits.dma_op_ready = READY_DMA_OP;
	op_ctrl.bits.rw_op = USE_DMA_READ;
	op_ctrl.bits.rd_opcode = host->chip->spec.rd_ops.cmd;
	hi_fmc_write(HI_FMC_REG_OP_CTRL, op_ctrl.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP_CTRL))
		return HI_RET_FAIL;

	hi_dma_unmap_single(NULL, (dma_addr_t)(uintptr_t)buf, host->mtd->writesize, HI_DMA_FROM_DEVICE);

	return HI_RET_SUCC;
}

int32_t hi_spi_nor_drv_dma_write(struct hi_sfc_host *host, uint8_t *buf, uint32_t dst_addr,
	uint32_t len)
{
	int32_t ret;
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op_ctrl op_ctrl;

	ret = hi_fmc_write_reg_en();
	if (ret)
		pr_err("fmc_write_reg_en error\n");

	if ((dst_addr + len) > host->chip->spec.chip_size) {
		pr_err("sfc drv dma write bytes overrun!, chip size 0x%x\n", host->chip->spec.chip_size);
		return HI_RET_FAIL;
	}

	buf = (uint8_t *)(uintptr_t)hi_dma_map_single(NULL, (void *)(uintptr_t)buf, host->mtd->writesize,
		HI_DMA_TO_DEVICE);

	hi_fmc_write(HI_FMC_REG_ADDRL, dst_addr);
	hi_fmc_write(HI_FMC_REG_ADDRH, 0);

	hi_fmc_write(HI_FMC_REG_DMA_SADDR_D0, (uint32_t)(uintptr_t)buf);
	hi_fmc_write(HI_FMC_REG_DMA_LEN, len);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = host->chip->spec.wr_ops.mem_if_type;
	op_cfg.bits.addr_num = hi_spi_nor_drv_get_addrtype() & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = host->chip->spec.wr_ops.dummy_bytes & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op_ctrl.value = 0x0;
	op_ctrl.bits.dma_op_ready = READY_DMA_OP;
	op_ctrl.bits.rw_op = USE_DMA_WRITE;
	op_ctrl.bits.wr_opcode = host->chip->spec.wr_ops.cmd;
	hi_fmc_write(HI_FMC_REG_OP_CTRL, op_ctrl.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP_CTRL))
		return HI_RET_FAIL;

	hi_dma_unmap_single(NULL, (dma_addr_t)(uintptr_t)buf, host->mtd->writesize, HI_DMA_TO_DEVICE);
	return HI_RET_SUCC;
}

#ifndef HI_SFC_DMA_RW
static int32_t hi_spi_nor_drv_op_read(struct hi_sfc_host *host, uint8_t *buf, uint32_t src_addr,
	uint32_t len)
{
	int32_t ret;
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	if ((src_addr + len) > host->chip->spec.chip_size) {
		pr_err("sfc drv op read bytes overrun!,chip size 0x%x\n", host->chip->spec.chip_size);
		return HI_RET_FAIL;
	}

	hi_fmc_write(HI_FMC_REG_ADDRL, src_addr);
	hi_fmc_write(HI_FMC_REG_ADDRH, 0);
	hi_fmc_write(HI_FMC_REG_DATA_NUM, len);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = host->chip->spec.rd_ops.mem_if_type & 0x7; /* limit to 3 bits */
	op_cfg.bits.addr_num = hi_spi_nor_drv_get_addrtype() & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = host->chip->spec.rd_ops.dummy_bytes & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);
	hi_reg_write(HI_FMC_REG_CMD, host->chip->spec.rd_ops.cmd);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.addr_en = EN_DAAR;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return HI_RET_FAIL;

	ret = memcpy_s(buf, SZ_16K, (void *)CONFIG_SYS_FLASH_BASE, len);
	if (ret != EOK)
			return HI_RET_FAIL;

	return HI_RET_SUCC;
}
#endif

#ifndef HI_SFC_DMA_RW
static int32_t hi_spi_nor_drv_op_write(struct hi_sfc_host *host, uint8_t *buf, uint32_t dst_addr,
	uint32_t len)
{
	int32_t ret;
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	if ((dst_addr + len) > host->chip->spec.chip_size) {
		pr_err("sfc drv op write bytes overrun! chip size %x\n", host->chip->spec.chip_size);
		return HI_RET_FAIL;
	}

	hi_fmc_write_reg_en();
	hi_fmc_write(HI_FMC_REG_ADDRL, dst_addr);
	hi_fmc_write(HI_FMC_REG_ADDRH, 0);

	ret = memcpy_s((void *)CONFIG_SYS_FLASH_BASE, SZ_16K, buf, len);
	if (ret != EOK)
		return HI_RET_FAIL;

	hi_fmc_write(HI_FMC_REG_DATA_NUM, len);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = host->chip->spec.wr_ops.mem_if_type;
	op_cfg.bits.addr_num = hi_spi_nor_drv_get_addrtype() & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = host->chip->spec.wr_ops.dummy_bytes & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);
	hi_fmc_write(HI_FMC_REG_CMD, host->chip->spec.wr_ops.cmd);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.addr_en = EN_DAAR;
	op.bits.write_data_en = EN_WRITE_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}
#endif

static int32_t hi_spi_nor_util_read(struct hi_sfc_host *host, uint8_t *buf, uint32_t src_addr,
	uint32_t len)
{
	int32_t ret;

#ifdef HI_SFC_DMA_RW
	ret = hi_spi_nor_drv_dma_read(host, (uint8_t *)buf, src_addr, len);
#else
	ret = hi_spi_nor_drv_op_read(host, (uint8_t *)buf, src_addr, len);
#endif
	return ret;
}

static int32_t hi_spi_nor_util_write(struct hi_sfc_host *host, uint8_t *buf, uint32_t dst_addr,
	uint32_t len)
{
	int32_t ret;

#ifdef HI_SFC_DMA_RW
	ret = hi_spi_nor_drv_dma_write(host, (uint8_t *)buf, dst_addr, len);
#else
	ret = hi_spi_nor_drv_op_write(host, (uint8_t *)buf, dst_addr, len);
#endif
	return ret;
}

int32_t hi_spi_nor_drv_read(struct hi_sfc_host *host, const uint8_t *buf, uint32_t src_addr, uint32_t len)
{
	int32_t ret = HI_RET_SUCC;
	uintptr_t addr = (uintptr_t)buf;
	struct hi_sfc_chip *chip = host->chip;
	uint32_t src_address = src_addr;
	uint32_t length = len;

	if (chip->mtd.writesize == 0)
		return HI_RET_FAIL;

	while (chip->mtd.writesize <= length) {
		WATCHDOG_RESET();
		ret = hi_spi_nor_util_read(host, (uint8_t *)addr, src_address, chip->mtd.writesize);
		if (ret)
			return ret;

		src_address += chip->mtd.writesize;
		addr += chip->mtd.writesize;
		length -= chip->mtd.writesize;
	}

	if (length) {
		ret = hi_spi_nor_util_read(host, (uint8_t *)addr, src_address, length);
		if (ret)
			return ret;
	}

	return ret;
}

int32_t hi_spi_nor_drv_write(struct hi_sfc_host *host, const uint8_t *buf, uint32_t dst_addr, uint32_t len)
{
	int32_t ret = HI_RET_SUCC;
	uintptr_t addr = (uintptr_t)buf;
	struct hi_sfc_chip *chip = host->chip;
	uint32_t dst_address = dst_addr;
	uint32_t length = len;

	if (chip->mtd.writesize == 0)
		return HI_RET_FAIL;

	while (chip->mtd.writesize <= length) {
		WATCHDOG_RESET();
		ret = hi_spi_nor_util_write(host, (uint8_t *)addr, dst_address, chip->mtd.writesize);
		if (ret)
			return ret;

		dst_address += chip->mtd.writesize;
		addr += chip->mtd.writesize;
		length -= chip->mtd.writesize;
	}

	if (length) {
		ret = hi_spi_nor_util_write(host, (uint8_t *)addr, dst_address, length);
		if (ret)
			return ret;
	}

	return ret;
}

int32_t hi_spi_nor_drv_erase_sector(const struct hi_sfc_host *host, uint32_t dst_addr, uint32_t erase_len)
{
	union hi_fmc_fmc_op op;
	union hi_fmc_fmc_op_cfg op_cfg;
	uint8_t erase_cmd = host->chip->spec.erase_cmd;
	volatile uint8_t *status = (uint8_t *)CONFIG_SYS_FLASH_BASE;

	hi_fmc_write_reg_en();
	hi_fmc_write(HI_FMC_REG_CMD, erase_cmd);
	hi_fmc_write(HI_FMC_REG_ADDRL, dst_addr);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nor_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.addr_num = hi_spi_nor_drv_get_addrtype() & 0x7; /* limit to 3 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.cmd1_en = EN_CMD1;
	op.bits.addr_en = EN_DAAR;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
		return HI_RET_FAIL;

	while (1) {
		hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_CMD_RDSR);
		hi_fmc_write(HI_FMC_REG_DATA_NUM, 0x1);

		op.value = 0x0;
		op.bits.reg_op_start = START_REG_OP;
		op.bits.read_data_en = EN_READ_DATA;
		op.bits.cmd1_en = EN_CMD1;
		hi_fmc_write(HI_FMC_REG_OP, op.value);

		if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP))
			return HI_RET_FAIL;

		if (((*status) & 0x1) == 0)
			break;
	}

	return HI_RET_SUCC;
}

void hi_spi_nor_drv_init(void)
{
	/* set cs deselect time */
	hi_fmc_write(HI_FMC_REG_TIMINT_SPI_CFG, 0x6F);

	hi_fmc_mode_normal();
	g_spi_nor_flash_cs = hi_get_fmc_cs();
}
