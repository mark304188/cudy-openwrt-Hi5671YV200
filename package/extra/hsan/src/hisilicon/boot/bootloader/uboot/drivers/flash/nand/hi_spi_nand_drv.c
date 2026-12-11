/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: spi nand core driver -- spi nandc driver
 * Author: hsan
 * Create: 2013-4-20
 * History: 2019-1-29 hsan code restyle
 */
#include <common.h>
#include <dm.h>
#include <asm/io.h>
#include <nand.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_dma.h>
#include <securec.h>
#include <hi_nand_drv.h>
#include <linux/delay.h>
#include <linux/mtd/mtd.h>
#include <linux/mtd/rawnand.h>
#include <linux/mtd/partitions.h>
#include <linux/mtd/nand_ecc.h>

#define HI_SPI_OOB_DEFAULT_OFFSET 2
#define HI_SPI_OOB_DEFAULT_LEN 30
#define HI_SPI_WRITE_COUNT 2000
#define HI_SPI_WRITE_DELAY_US 10
#define HI_FMC_INT_MASK 0x38

#ifdef CONFIG_SYS_NAND_DRIVER_ECC_LAYOUT
static struct nand_ecclayout hi_fmc_nand_oob = {
	.oobfree = {
		{.offset = HI_SPI_OOB_DEFAULT_OFFSET,
		 .length = HI_SPI_OOB_DEFAULT_LEN} }
};
#endif

static uint8_t scan_ff_pattern[] = { 0xff, };

static struct nand_bbt_descr spinand_largepage_memorybased = {
	.options = 0,
	.offs = 0,
	.len = 1,
	.pattern = scan_ff_pattern,
};

static struct hi_nand_host *g_spi_nand_host = NULL;
struct hi_nand_chip g_hispinand_chip;
static unsigned int g_spi_nand_flash_cs = 0;

static uint32_t hi_spi_nand_drv_check_status(uint8_t chk_bit, const struct nand_chip *nand_chip)
{
	uint8_t reg_status;
	uint32_t ecc_type = hi_fmc_get_ecctype();
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	hi_fmc_ecctype_set(HI_ECC_TYPE_0_BIT);

	hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_NAND_CMD_READ_FEATURE);
	/* Configure the lower 4 bytes of the operating address of the flash device */
	hi_fmc_write(HI_FMC_REG_ADDRL, LOW_FOUR_BYTE);

	op_cfg.value = 0x0;
	op_cfg.bits.addr_num = 0x1;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	/* Configure the length of data that needs to be processed in one operation */
	hi_fmc_write(HI_FMC_REG_DATA_NUM, 1);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.addr_en = EN_DAAR;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP)) {
		printf("FMC: Check device status fail \n");
		hi_fmc_ecctype_set(ecc_type);
		return HI_RET_FAIL;
	}

	reg_status = readb(nand_chip->IO_ADDR_R);
	if (chk_bit & HI_SPI_NAND_STATUS_ERASE_FAIL & reg_status) {
		hi_fmc_ecctype_set(ecc_type);
		return HI_RET_FAIL;
	}

	if (chk_bit & HI_SPI_NAND_STATUS_WRITE_FAIL & reg_status) {
		hi_fmc_ecctype_set(ecc_type);
		return HI_RET_FAIL;
	}

	if (chk_bit & HI_SPI_NAND_STATUS_BUSY & reg_status) {
		hi_fmc_ecctype_set(ecc_type);
		return HI_RET_FAIL;
	}

	hi_fmc_ecctype_set(ecc_type);

	return HI_RET_SUCC;
}

int32_t hi_spi_nand_drv_write_feature(uint8_t addr, uint8_t cmd, uint8_t data)
{
	uint32_t ecc_type = hi_fmc_get_ecctype();
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	hi_fmc_ecctype_set(HI_ECC_TYPE_0_BIT);
	hi_fmc_wp_en_set(HI_FALSE);

	*(uint8_t *)CONFIG_SYS_NAND_BASE = data;

	hi_fmc_write(HI_FMC_REG_CMD, cmd);
	hi_fmc_write(HI_FMC_REG_ADDRL, addr);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.addr_num = 0x1;
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	/* Configure the length of data that needs to be processed in one operation */
	hi_fmc_write(HI_FMC_REG_DATA_NUM, 1);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.addr_en = EN_DAAR;
	op.bits.write_data_en = EN_WRITE_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP)) {
		printf("FMC: Write feature fail \n");
		hi_fmc_ecctype_set(ecc_type);
		hi_fmc_wp_en_set(HI_TRUE);

		return -EIO;
	}

	hi_fmc_ecctype_set(ecc_type);
	hi_fmc_wp_en_set(HI_TRUE);

	return HI_RET_SUCC;
}

int32_t hi_spi_nand_drv_read_feature(uint8_t addr, uint8_t cmd, uint8_t *data)
{
	uint32_t ecc_type = hi_fmc_get_ecctype();
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	hi_fmc_ecctype_set(HI_ECC_TYPE_0_BIT);

	hi_fmc_write(HI_FMC_REG_CMD, cmd);
	hi_fmc_write(HI_FMC_REG_ADDRL, addr);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.addr_num = 0x1;
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);
	/* Configure the length of data that needs to be processed in one operation */
	hi_fmc_write(HI_FMC_REG_DATA_NUM, 1);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.addr_en = EN_DAAR;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP)) {
		hi_fmc_ecctype_set(ecc_type);
		return -EIO;
	}

	*data = *(uint8_t *)CONFIG_SYS_NAND_BASE;
	hi_fmc_ecctype_set(ecc_type);

	return HI_RET_SUCC;
}

static void hi_spi_nand_read_oob_set_reg(void)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op_ctrl op_ctrl;

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = g_hispinand_chip.spec.spi_nand_rw_cfg.read_if_type & 0x7; /* limit to 3 bits */
	op_cfg.bits.addr_num = g_hispinand_chip.spec.read_addr_cycle & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = g_hispinand_chip.spec.spi_nand_rw_cfg.read_dummy_num & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op_ctrl.value = 0x0;
	op_ctrl.bits.dma_op_ready = READY_DMA_OP;
	op_ctrl.bits.rw_op = USE_DMA_READ;
	op_ctrl.bits.rd_op_sel = READ_ONLY_OOB;
	op_ctrl.bits.rd_opcode = g_hispinand_chip.spec.spi_nand_rw_cfg.read_cmd;
	hi_fmc_write(HI_FMC_REG_OP_CTRL, op_ctrl.value);

	return;
}

static void hi_spi_nand_read_set_reg(void)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op_ctrl op_ctrl;

	/* 13h and 0fh are automatically sent by the FMC logic */
	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = g_hispinand_chip.spec.spi_nand_rw_cfg.read_if_type & 0x7; /* limit to 3 bits */
	op_cfg.bits.addr_num = g_hispinand_chip.spec.read_addr_cycle & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = g_hispinand_chip.spec.spi_nand_rw_cfg.read_dummy_num & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op_ctrl.value = 0x0;
	op_ctrl.bits.dma_op_ready = READY_DMA_OP;
	op_ctrl.bits.rw_op = USE_DMA_READ;
	op_ctrl.bits.rd_op_sel = READ_TOTAL_PAGE;
	op_ctrl.bits.rd_opcode = g_hispinand_chip.spec.spi_nand_rw_cfg.read_cmd;
	hi_fmc_write(HI_FMC_REG_OP_CTRL, op_ctrl.value);

	return;
}

static void hi_spi_nand_write_set_reg(void)
{
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op_ctrl op_ctrl;

	/* 10h and 0fh are automatically sent by the FMC logic */
	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.mem_if_type = g_hispinand_chip.spec.spi_nand_rw_cfg.write_if_type & 0x7; /* limit to 3 bits */
	op_cfg.bits.addr_num = g_hispinand_chip.spec.write_addr_cycle & 0x7; /* limit to 3 bits */
	op_cfg.bits.dummy_num = g_hispinand_chip.spec.spi_nand_rw_cfg.write_dummy_num & 0xf; /* limit to 4 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op_ctrl.value = hi_fmc_read(HI_FMC_REG_OP_CTRL);
	op_ctrl.bits.dma_op_ready = READY_DMA_OP;
	op_ctrl.bits.rw_op = USE_DMA_WRITE;
	op_ctrl.bits.wr_opcode = g_hispinand_chip.spec.spi_nand_rw_cfg.write_cmd;
	__asm__ __volatile__("dsb sy");
	hi_fmc_write(HI_FMC_REG_OP_CTRL, op_ctrl.value);

	return;
}

static int32_t hi_spi_nand_drv_dma_transfer(struct hi_nand_host *host, uint32_t addr, enum hi_nand_op_e op_type)
{
	enum hi_dma_data_direction dir =
		(op_type == HI_NAND_WRITE_E) ? HI_DMA_TO_DEVICE : HI_DMA_FROM_DEVICE;

	host->dma = hi_dma_map_single(NULL, host->buffer, host->mtd->writesize, dir);
	host->dma_oob = hi_dma_map_single(NULL, host->oob_buffer, host->mtd->oobsize, dir);

	/* 16 shift bit,The result of dividing the added addr parameter in the upper frame by the pagesize */
	hi_fmc_write(HI_FMC_REG_ADDRH, addr >> 16); /* 16 shift bit */
	hi_fmc_write(HI_FMC_REG_ADDRL, addr << 16); /* 16 shift bit */
	hi_fmc_write(HI_FMC_REG_DMA_SADDR_D0, (uint32_t)host->dma);

	switch (op_type) {
	case HI_NAND_READ_OOB_E:
		hi_spi_nand_read_oob_set_reg();
		break;
	case HI_NAND_READ_E:
		hi_spi_nand_read_set_reg();
		break;
	case HI_NAND_WRITE_E:
		/* Configure write enable */
		hi_fmc_write_reg_en();
		hi_spi_nand_write_set_reg();
		break;
	case HI_NAND_WRITE_OOB_E:
		break;
	default:
		break;
	}
	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP_CTRL)) {
		printf("FMC: Write fail \n");
		return -EBUSY;
	}

	hi_dma_unmap_single(NULL, host->dma, host->mtd->writesize, dir);
	hi_dma_unmap_single(NULL, host->dma_oob, host->mtd->oobsize, dir);

	return HI_RET_SUCC;
}

static void hi_spi_nand_select_chip(struct mtd_info *mtd, int32_t chip)
{
	struct nand_chip *nand_chip = mtd_to_nand(mtd);
	struct hi_nand_host *host = nand_get_controller_data(nand_chip);

	if (chip < 0)
		return;

	if (chip > CONFIG_HIFMC_MAX_CHIP) {
		printf("err chip_sel %d\n", chip);
		return;
	}

	host->chip_sel = (uint32_t)chip;
}

static uint32_t hi_spi_nand_drv_reset(struct nand_chip *nand_chip)
{
	uint32_t delay;
	union hi_fmc_fmc_op_cfg op_cfg;
	union hi_fmc_fmc_op op;

	hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_NAND_CMD_RESET);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.cmd1_en = EN_CMD1;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP)) {
		printf("FMC: reset spi nand flash fail\n");
		return HI_RET_FAIL;
	}
	for (delay = 0; delay < HI_SPI_WRITE_COUNT; delay++) {
		/* The chip has been removed from the write protection when erasing */
		if (hi_spi_nand_drv_check_status(HI_SPI_NAND_STATUS_BUSY, nand_chip) == 0)
			return HI_RET_SUCC;
		udelay(HI_SPI_WRITE_DELAY_US);
	}
	return HI_RET_SUCC;
}

static int32_t hi_spi_nand_drv_read_id(void)
{
	int32_t ret;
	uint32_t ecc_type;
	union hi_fmc_fmc_op op;
	union hi_fmc_fmc_op_cfg op_cfg;

	ecc_type = hi_fmc_get_ecctype();
	hi_fmc_ecctype_set(HI_ECC_TYPE_0_BIT);

	hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_NAND_CMD_READ_ID);
	/* The length of data to be processed in one operation is 0x5 */
	hi_fmc_write(HI_FMC_REG_DATA_NUM, READ_ID_LEN);

	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.dummy_num = HI_SPI_NAND_STD_READ_DUMMY_NUM;
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.read_data_en = EN_READ_DATA;
	op.bits.cmd1_en = EN_CMD1;
	op.bits.dummy_en = EN_DUMMY;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	ret = hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP);
	hi_fmc_ecctype_set(ecc_type);
	return ret;
}

static uint8_t hi_spi_nand_read_byte(struct mtd_info *mtd)
{
	struct nand_chip *chip = mtd_to_nand(mtd);
	struct hi_nand_host *host = nand_get_controller_data(chip);

	if (host->command == NAND_CMD_STATUS)
		return (uint8_t)(hi_fmc_read(HI_FMC_REG_FLASH_INFO) & 0xFF);

	host->offset++;
	if (host->command == NAND_CMD_READID)
		return readb(chip->IO_ADDR_R + host->offset - 1);

	return readb(host->buffer + host->column + host->offset - 1);
}

static void hi_spi_nand_read_buf(struct mtd_info *mtd, uint8_t *buf, int32_t len)
{
	struct nand_chip *chip = mtd_to_nand(mtd);
	struct hi_nand_host *host = nand_get_controller_data(chip);
	uint8_t *buf_base = NULL;
	int32_t ret;

	if (host->command == NAND_CMD_READOOB)
		buf_base = (uint8_t *)(uintptr_t)host->dma_oob;
	else
		buf_base = (uint8_t *)(uintptr_t)host->dma;

	ret = memcpy_s(buf, SZ_512M, buf_base + host->offset, (size_t)len);
	if (ret != EOK)
		return;

	host->offset += (uint32_t)len;
}

static void hi_spi_nand_write_buf(struct mtd_info *mtd, const uint8_t *buf, int len)
{
	struct nand_chip *chip = mtd_to_nand(mtd);
	struct hi_nand_host *host = nand_get_controller_data(chip);
	int32_t ret;

	if (host->command == NAND_CMD_SEQIN) {
		ret = memcpy_s((uint8_t *)(uintptr_t)host->dma + host->offset, SZ_512M, buf, (size_t)len);
		if (ret != EOK)
			return;
		if (memset_s((uint8_t *)(uintptr_t)host->dma_oob, HI_NAND_MAX_OOB_SIZE, HI_FLASH_ERASED_VAL, mtd->oobsize))
			return;

		host->offset += (uint32_t)len;
	} else if (host->command == NAND_CMD_RNDIN) {
		hi_spi_nand_drv_dma_transfer(host, host->page_addr, HI_NAND_READ_E);

		ret = memcpy_s((uint8_t *)(uintptr_t)host->dma_oob, SZ_64, buf, (size_t)len);
		if (ret != EOK)
			return;
	}
}

static int32_t hi_spi_nand_drv_erase(uint32_t dst_addr, struct nand_chip *chip)
{
	uint32_t delay;
	union hi_fmc_fmc_op op;
	union hi_fmc_fmc_op_cfg op_cfg;

	/* Configure write enable */
	hi_fmc_write_reg_en();

	/* Configure Block Erase Command */
	hi_fmc_write(HI_FMC_REG_CMD, HI_SPI_NAND_CMD_ERASE);

	/* op_data_num:HI_FMC_REG_DATA_NUM(13:0),The length of data to be processed in one operation */
	hi_fmc_write(HI_FMC_REG_DATA_NUM, 0x1);
	hi_fmc_write(HI_FMC_REG_ADDRL, dst_addr);
	hi_fmc_write(HI_FMC_REG_ADDRH, 0);

	/*
	 * addr_num:HI_FMC_REG_OP_CFG(6:4),Address bytes sent to flash
	 * fm_cs :HI_FMC_REG_OP_CFG(11),Chip Select
	 */
	op_cfg.value = 0x0;
	op_cfg.bits.fm_cs = g_spi_nand_flash_cs & 0x3; /* limit to 2 bits */
	op_cfg.bits.addr_num = HI_NAND_ADDR_CYCLE_3_E;
	hi_fmc_write(HI_FMC_REG_OP_CFG, op_cfg.value);

	op.value = 0x0;
	op.bits.reg_op_start = START_REG_OP;
	op.bits.cmd1_en = EN_CMD1;
	op.bits.addr_en = EN_DAAR;
	hi_fmc_write(HI_FMC_REG_OP, op.value);

	if (hi_fmc_status_check((uint32_t *)HI_FMC_REG_OP)) {
		printf("FMC: device erase fail\n");
		return -EIO;
	}

	for (delay = 0; delay < HI_SPI_WRITE_COUNT; delay++) {
		/* The chip has been removed from the write protection when erasing */
		if (hi_spi_nand_drv_check_status(HI_SPI_NAND_STATUS_ERASE_FAIL |
			HI_SPI_NAND_STATUS_BUSY | HI_SPI_NAND_STATUS_WRITE_ENABLE, chip) == 0)
			return HI_RET_SUCC;
		udelay(HI_SPI_WRITE_DELAY_US);
	}
	printf("FMC: device erase time out\n");
	return -EIO;
}

static int32_t hi_spi_nand_drv_read(struct hi_nand_host *host, uint32_t page_addr)
{
	int32_t ret;
	uint8_t status_val;

	hi_fmc_int_clr_set(HI_FMC_INT_MASK);
	hi_fmc_int_en_set(HI_FMC_INT_MASK, HI_TRUE);
	ret = hi_spi_nand_drv_dma_transfer(host, page_addr, HI_NAND_READ_E);
	if (ret)
		return HI_RET_FAIL;

	ret = (int32_t)hi_fmc_int_status_get(HI_FMC_INT_MASK);
	hi_fmc_int_en_set(HI_FMC_INT_MASK, HI_FALSE);
	hi_fmc_int_clr_set(HI_FMC_INT_MASK);

	if (ret) {
		ret = hi_spi_nand_drv_read_feature(0xC0, HI_SPI_NAND_CMD_READ_FEATURE, &status_val); /* status command 0xC0 */
		if (ret != HI_RET_SUCC) {
			printf("[err] read flash status failed, ECC error in page_addr: 0x%08X\n", page_addr * host->mtd->writesize);
			return -EIO;
		}

		printf("[err] ECC error in page_addr: 0x%08X, flash_status %x\n", page_addr * host->mtd->writesize, status_val);
		return -EIO;
	}

	return 0;
}

static int32_t hi_spi_nand_drv_read_oob(struct hi_nand_host *host, uint32_t page_addr)
{
	return hi_spi_nand_drv_dma_transfer(host, page_addr, HI_NAND_READ_OOB_E);
}

static int32_t hi_spi_nand_drv_write(struct hi_nand_host *host, uint32_t page_addr)
{
	return hi_spi_nand_drv_dma_transfer(host, page_addr, HI_NAND_WRITE_E);
}

static void hi_spi_nand_cmd_function(struct mtd_info *mtd, uint32_t command, int32_t column, int32_t page_addr)
{
	int32_t ret = 0;
	struct nand_chip *chip = mtd_to_nand(mtd);
	struct hi_nand_host *host = nand_get_controller_data(chip);

	host->command = command;
	host->column = (uint32_t)column;
	host->offset = 0x0;

	switch (command) {
	case NAND_CMD_ERASE1:
		hi_fmc_wp_en_set(HI_FALSE);
		ret = hi_spi_nand_drv_erase((uint32_t)page_addr, chip);
		hi_fmc_wp_en_set(HI_TRUE);
		break;
	case NAND_CMD_PAGEPROG:
		hi_fmc_wp_en_set(HI_FALSE);
		ret = hi_spi_nand_drv_write(host, host->page_addr);
		hi_fmc_wp_en_set(HI_TRUE);
		break;
	case NAND_CMD_SEQIN:
		/* NAND_CMD_SEQIN --> data --> NAND_CMD_PAGEPROG */
		host->page_addr = (uint32_t)page_addr;
		break;
	case NAND_CMD_READ0:
		ret = hi_spi_nand_drv_read(host, (uint32_t)page_addr);
		break;
	case NAND_CMD_READOOB:
		ret = hi_spi_nand_drv_read_oob(host, (uint32_t)page_addr);
		break;
	case NAND_CMD_READID:
		ret = hi_spi_nand_drv_read_id();
		break;
	case NAND_CMD_RESET:
		ret = (int32_t)hi_spi_nand_drv_reset(chip);
		break;
	case NAND_CMD_STATUS:
		break;
	case NAND_CMD_ERASE2:
		break;
	case NAND_CMD_RNDIN:
		/* NAND_CMD_RNDIN --> data --> NAND_CMD_PAGEPROG */
		host->page_addr = (uint32_t)page_addr;
		break;
	default:
		break;
	}

	if (ret)
		printf("err command:0x%x, ret:%d\n", command, ret);
}

static int32_t hi_spi_nand_drv_dma_init(struct hi_nand_host *host)
{
	host->buffer = hi_dma_alloc_coherent(NULL, HI_NAND_MAX_PAGE_SIZE + HI_NAND_MAX_OOB_SIZE, &host->dma, GFP_KERNEL);
	if (host->buffer == NULL) {
		printf("err alloc buf\n");
		return -ENOMEM;
	}
	memset_s(host->buffer, HI_NAND_MAX_PAGE_SIZE + HI_NAND_MAX_OOB_SIZE, 0xff,
		HI_NAND_MAX_PAGE_SIZE + HI_NAND_MAX_OOB_SIZE);

	host->buffer_extern = host->buffer + HI_NFC_MAX_DMA_BUF_LEN;
	host->oob_buffer = host->buffer + HI_NAND_MAX_PAGE_SIZE;
	host->dma_extern = host->dma + HI_NFC_MAX_DMA_BUF_LEN;
	host->dma_oob = host->dma + HI_NAND_MAX_PAGE_SIZE;

	hi_fmc_write(HI_FMC_REG_DMA_SADDR_D0, (uint32_t)host->dma);
	hi_fmc_write(HI_FMC_REG_DMA_SADDR_D1, (uint32_t)host->dma_extern);
	hi_fmc_write(HI_FMC_REG_DMA_SADDR_OOB, (uint32_t)host->dma_oob);

	return HI_RET_SUCC;
}

static int32_t hi_spi_nand_set_inner_ecc(void)
{
	uint8_t feature_val;
	int32_t ret;

	ret = hi_spi_nand_drv_read_feature(0xB0, HI_SPI_NAND_CMD_READ_FEATURE, &feature_val); /* feature command 0xB0 */
	if (ret != HI_RET_SUCC)
		return -EIO;

	if (g_hispinand_chip.spec.options & HI_NAND_INNER_ECC_EN)
		feature_val |= 1 << 4; /* bit4 is 1, open internal ecc */
	else
		feature_val &= ~(1 << 4); /* bit4 is 0, close the internal ecc */
	feature_val |= g_hispinand_chip.spec.config_feature_reg;
	ret = hi_spi_nand_drv_write_feature(0xB0, HI_SPI_NAND_CMD_WRITE_FEATURE, feature_val); /* feature command 0xB0 */
	return ret;
}

static int32_t hi_spi_nand_disable_block_protect(void)
{
	int32_t ret;

	/* Some FLASH need to set the Config_Protect_en when BLOCK_PROTECT is disabled */
	if (g_hispinand_chip.spec.protect_feature_reg != 0) {
		ret = hi_spi_nand_drv_write_feature(0xA0, HI_SPI_NAND_CMD_WRITE_FEATURE,
						g_hispinand_chip.spec.protect_feature_reg);
		if (ret != 0)
			return -EIO;
	}

	ret = hi_spi_nand_drv_write_feature(0xA0, HI_SPI_NAND_CMD_WRITE_FEATURE, 0);
	if (ret != 0)
		return -EIO;

	return 0;
}


static int32_t hi_spi_nand_chip_init(struct hi_nand_host *host)
{
	int32_t ret;

	ret = hi_spi_nand_set_inner_ecc();
	if (ret != 0)
		return -EIO;

	ret = hi_spi_nand_disable_block_protect();
	if (ret != 0)
		return -EIO;

	return 0;
}

static int32_t hi_spi_nand_drv_init(struct hi_nand_host *host, struct nand_chip *chip)
{
	int32_t ret;

	/* Set FMC Operation Mode Register */
	hi_fmc_mode_normal();
	g_spi_nand_flash_cs = hi_get_fmc_cs();

	nand_set_controller_data(chip, (void *)host);
	hi_fmc_wp_en_set(HI_TRUE);

	ret = hi_spi_nand_drv_dma_init(host);
	if (ret != HI_RET_SUCC)
		return ret;
	ret = (int32_t)hi_spi_nand_drv_reset(chip);
	if (ret != HI_RET_SUCC)
		return ret;

	chip->select_chip = hi_spi_nand_select_chip;
	chip->cmdfunc = hi_spi_nand_cmd_function;
	chip->read_byte = hi_spi_nand_read_byte;
	chip->read_buf = hi_spi_nand_read_buf;
	chip->write_buf = hi_spi_nand_write_buf;

	chip->options = NAND_BROKEN_XD;
#ifdef CONFIG_SYS_NAND_DRIVER_ECC_LAYOUT
	chip->ecc.layout = &hi_fmc_nand_oob;
#else
	chip->ecc.layout = NULL;
#endif
	chip->ecc.mode = NAND_ECC_NONE; // ToDo
	chip->bbt_options |= 0; // ToDo
	chip->badblock_pattern = &spinand_largepage_memorybased;

	return HI_RET_SUCC;
}

struct hi_nand_chip *hi_spi_nand_get_flashinfo(void)
{
	struct mtd_info *mtd;
	struct nand_chip *chip;

	mtd = g_spi_nand_host->mtd;
	if (mtd == NULL) {
		pr_err("mtd null\n");
		return NULL;
	}

	chip = mtd_to_nand(mtd);
	if (chip == NULL) {
		pr_err("chip null\n");
		return NULL;
	}

	g_hispinand_chip.spec.options = chip->options;
	g_hispinand_chip.spec.chip_size = (uint32_t)chip->chipsize;
	g_hispinand_chip.spec.page_size = mtd->writesize;
	g_hispinand_chip.spec.oob_size = mtd->oobsize;
	g_hispinand_chip.spec.block_size = mtd->erasesize;

	g_hispinand_chip.spec.page_shift = (uint32_t)chip->page_shift;
	g_hispinand_chip.spec.bbt_erase_shift = g_hispinand_chip.spec.erase_shift = (uint32_t)chip->bbt_erase_shift;
	/* Note: spi_nand_rw_cfg has been inited by find_full_id_nand() */
	g_hispinand_chip.spec.ecc_type = hi_fmc_get_ecctype();
	g_hispinand_chip.bbt = chip->bbt;
	 /* 4 means 2bit per block */
	g_hispinand_chip.spec.bbt_len = (uint32_t)((chip->chipsize >> (uint32_t)chip->bbt_erase_shift) / 4);

	pr_info("SPI Nand Spec  : Chip[%uB] ", g_hispinand_chip.spec.chip_size);
	pr_info("Block[%uB] ", g_hispinand_chip.spec.block_size);
	pr_info("Page[%uB] ", g_hispinand_chip.spec.page_size);
	pr_info("OOB[%uB] ", g_hispinand_chip.spec.oob_size);
	pr_info("ECC[%ubit] ", g_hispinand_chip.spec.ecc_type * 0x4);
	pr_info("\n");
	pr_info("Chip Name  : %s\n\n", g_hispinand_chip.name);

	return &g_hispinand_chip;
}

int32_t hi_spi_nand_init(struct nand_chip *nand)
{
	struct mtd_info *mtd = nand_to_mtd(nand);
	struct udevice *fmc_dev = NULL;
	int ret;

	ret = uclass_get_device(UCLASS_MTD, 0, &fmc_dev); /* get mtd dev then ofdata */
	if ((ret != HI_RET_SUCC) || (fmc_dev == NULL)) {
		printf("ret:%d\n", ret);
		return -ENODEV;
	}

	g_spi_nand_host = kmalloc(sizeof(*g_spi_nand_host), GFP_KERNEL);
	if (g_spi_nand_host == NULL) {
		printf("failed to alloc g_spi_nand_host\n");
		return -ENOMEM;
	}
	memset_s((char *)g_spi_nand_host, sizeof(*g_spi_nand_host), 0, sizeof(*g_spi_nand_host));
	g_spi_nand_host->chip = &g_hispinand_chip;
	g_spi_nand_host->mtd = mtd;
	g_spi_nand_host->init = hi_spi_nand_chip_init;

	if (hi_spi_nand_drv_init(g_spi_nand_host, nand)) {
		printf("failed to nand init\n");
		kfree(g_spi_nand_host);
		g_spi_nand_host = NULL;
		return -ENOMEM;
	}

	return HI_RET_SUCC;
}
