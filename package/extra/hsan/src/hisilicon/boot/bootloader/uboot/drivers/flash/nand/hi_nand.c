/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: NAND initialization and interface definition
 * Author: hsan
 * Create: 2013-4-20
 * History: 2019-1-29 hsan code restyle
 */

#include <nand.h>
#include <common.h>
#include <watchdog.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_nand.h>
#include <hi_nand_drv.h>
#include <hi_fmc.h>
#include <securec.h>
#include <linux/mtd/rawnand.h>

#define HI_PAGE_SIZE_MAP_CNT 4
#define HI_BLOCK_SIZE_MAP_CNT 4
#define HI_ECC_TYPE_MAP_CNT 7
#define HI_BAD_BLOCK_FLAG 0xbd

static struct hi_page_size_map g_page_size_map[HI_PAGE_SIZE_MAP_CNT] = {
	{ SZ_2K, 0x0 },
	{ SZ_4K, 0x1 },
	{ SZ_8K, 0x2 },
	{ SZ_16K, 0x3 }
};

static struct hi_block_size_map g_block_size_map[HI_BLOCK_SIZE_MAP_CNT] = {
	{ SZ_64, 0x0 },
	{ SZ_128, 0x1 },
	{ SZ_256, 0x2 },
	{ SZ_512, 0x3 }
};

static struct hi_ecc_type_map g_ecc_type_map[HI_ECC_TYPE_MAP_CNT] = {
	{ 0, 0x0 },
	{ 8, 0x1 },
	{ 16, 0x2 },
	{ 24, 0x3 },
	{ 28, 0x4 },
	{ 40, 0x5 },
	{ 64, 0x6 }
};

void hi_nand_boot_set_spec(uint8_t *buffer, uint32_t *spec_len, enum hi_flash_type flash_type)
{
	size_t len;
	int32_t ret;
	struct hi_nand_chip *chip = NULL;
	if (flash_type == HI_FLASH_TYPE_NAND_E)
		chip = hi_nand_get_flashinfo();
	else if (flash_type == HI_FLASH_TYPE_SPI_NAND_E)
		chip = hi_spi_nand_get_flashinfo();

	if ((buffer == NULL) || (spec_len == NULL) || (chip == NULL)) {
		pr_err("err spec null\n");
		return;
	}

	ret = memcpy_s(buffer, sizeof(chip->spec), (void *)&chip->spec, sizeof(chip->spec));
	if (ret != EOK)
		return;

	len = sizeof(chip->spec);

	ret = memcpy_s(buffer + len, chip->spec.bbt_len, (void *)(chip->bbt), chip->spec.bbt_len);
	if (ret != EOK)
		return;

	len += chip->spec.bbt_len;
	ret = memcpy_s(buffer + len, FLASH_CHIP_NAME_MAX_LEN,
		chip->name, FLASH_CHIP_NAME_MAX_LEN);
	if (ret != EOK)
		return;

	len += FLASH_CHIP_NAME_MAX_LEN;
	*spec_len = (uint32_t)len;
}

int32_t board_nand_init(struct nand_chip *nand)
{
	enum hi_flash_type flash_type = hi_flash_get_type();
	if (flash_type == HI_FLASH_TYPE_NAND_E) {
		if (hi_nand_init(nand))
			return -ENOMEM;
	} else if (flash_type == HI_FLASH_TYPE_SPI_NAND_E) {
		if (hi_spi_nand_init(nand))
			return -ENOMEM;
	} else {
		return -ENOMEM;
	}
	return HI_RET_SUCC;
}

static void hi_match_page_size(struct nand_chip *nand, int32_t *page_size)
{
	int32_t index;
	struct mtd_info *mtd;

	if ((nand == NULL) || (page_size == NULL))
		return;

	mtd = nand_to_mtd(nand);
	if (mtd == NULL)
		return;

	for (index = 0; index < HI_PAGE_SIZE_MAP_CNT; index++) {
		if (mtd->writesize == g_page_size_map[index].page_size) {
			*page_size = g_page_size_map[index].value;
			break;
		}
	}

	return;
}

static void hi_match_block_size(struct nand_chip *nand, int32_t *block_size)
{
	int32_t index;
	int32_t real_block_size;
	struct mtd_info *mtd;

	if ((nand == NULL) || (block_size == NULL))
		return;

	mtd = nand_to_mtd(nand);
	if (mtd == NULL)
		return;

	if (mtd->writesize == 0)
		return;

	real_block_size = (int32_t)(mtd->erasesize / mtd->writesize);
	for (index = 0; index < HI_BLOCK_SIZE_MAP_CNT; index++) {
		if (real_block_size == (int32_t)g_block_size_map[index].block_size) {
			*block_size = g_block_size_map[index].value;
			break;
		}
	}

	return;
}

static void hi_match_ecc_type(const struct nand_chip *nand, int32_t *ecc_type)
{
	int32_t index;

	if ((nand == NULL) || (ecc_type == NULL))
		return;

	for (index = 0; index < HI_ECC_TYPE_MAP_CNT; index++) {
		if (nand->ecc_strength_ds == g_ecc_type_map[index].ecc_type) {
			*ecc_type = g_ecc_type_map[index].value;
			break;
		}
	}

	return;
}

static int32_t hi_find_ecc_bits(int32_t ecc_type)
{
	int32_t index;

	for (index = 0; index < HI_ECC_TYPE_MAP_CNT; index++) {
		if (ecc_type == g_ecc_type_map[index].value)
			return g_ecc_type_map[index].ecc_type;
	}

	pr_err("Invalid ecc_type:%d\n", ecc_type);
	return -EINVAL;
}

static int32_t hi_nand_write_oob_std(struct mtd_info *mtd, struct nand_chip *chip,
	int32_t page)
{
	uint32_t status;

	if (mtd->oobsize == 0 || chip->oob_poi == 0)
		return -EINVAL;

	chip->cmdfunc(mtd, NAND_CMD_RNDIN, (int32_t)mtd->writesize, page);
	chip->write_buf(mtd, chip->oob_poi, (int32_t)mtd->oobsize);
	chip->cmdfunc(mtd, NAND_CMD_PAGEPROG, -1, -1);

	status = (uint32_t)chip->waitfunc(mtd, chip);
	if (status & NAND_STATUS_FAIL)
		return -EIO;

	return 0;
}

static int32_t hi_nand_block_checkbad(struct mtd_info *mtd, loff_t ofs, int32_t allowbbt)
{
	struct nand_chip *chip = mtd_to_nand(mtd);

	if ((chip->options & NAND_SKIP_BBTSCAN) == 0 && (chip->options & NAND_BBT_SCANNED) == 0) {
		chip->options |= NAND_BBT_SCANNED;
		chip->scan_bbt(mtd);
	}

	if (!chip->bbt)
		return chip->block_bad(mtd, ofs);

	return nand_isbad_bbt(mtd, ofs, allowbbt);
}

static int32_t hi_nand_erase(struct mtd_info *mtd, struct erase_info *instr)
{
	uint32_t page, status, pages_per_block;
	struct nand_chip *chip = mtd_to_nand(mtd);
	loff_t len;

	if (chip->phys_erase_shift == 0)
		return -EINVAL;

	page = (uint32_t)(instr->addr >> (uint32_t)chip->page_shift);
	pages_per_block = 1 << (uint32_t)(chip->phys_erase_shift - chip->page_shift);
	len = (loff_t)(instr->len);
	instr->state = MTD_ERASING;

	while (len) {
		WATCHDOG_RESET();

		if (instr->scrub == 0 && hi_nand_block_checkbad(mtd, (loff_t)(((uint64_t) page) <<
					(uint32_t)chip->page_shift), 0) != 0) {
			printf("attempt to erase a bad block at page 0x%08x\n", page);
			instr->state = MTD_ERASE_PENDING;
			goto erase_exit;
		}

		status = (uint32_t)chip->erase(mtd, (int32_t)(page & (uint32_t)chip->pagemask));
		if (status & NAND_STATUS_FAIL) {
			printf("%s: failed erase, page 0x%08x\n", __func__, page);
			instr->state = MTD_ERASE_FAILED;
			goto erase_exit;
		}
		if ((1ULL << (uint32_t)chip->phys_erase_shift) == 0)
			break;
		len -= (1ULL << (uint32_t)chip->phys_erase_shift);
		page += pages_per_block;
	}
	instr->state = MTD_ERASE_DONE;
	return 0;

erase_exit:
	instr->fail_addr = (uint64_t)page << (uint32_t)chip->page_shift;
	if (instr->state ==  MTD_ERASE_FAILED) {
		status = (uint32_t)chip->erase(mtd, (int32_t)(page & (uint32_t)chip->pagemask));
		if (status & NAND_STATUS_FAIL)
			mtd_block_markbad(mtd, (loff_t)instr->fail_addr);
	}
	return -EIO;
}

static int hi_nand_block_markbad(struct mtd_info *mtd, loff_t ofs)
{
	int32_t ret;
	struct nand_chip *chip = mtd_to_nand(mtd);
	struct mtd_oob_ops ops;
	uint8_t buf = HI_BAD_BLOCK_FLAG;

	(void)memset_s(&ops, sizeof(ops), 0, sizeof(ops));
	ops.oobbuf = &buf;
	ops.ooboffs = (uint32_t)chip->badblockpos;
	ops.len = ops.ooblen = sizeof(buf);
	ops.mode = MTD_OPS_RAW;

	ret = mtd_write_oob(mtd, ofs, &ops);

	return ret;
}

static void hi_nand_cfg_check(int32_t block_size, int32_t page_size, int32_t ecc_type)
{
	uint32_t hw_block_size = hi_fmc_get_block_size();
	uint32_t hw_page_size = hi_fmc_get_page_size();
	uint32_t hw_ecc_type = hi_fmc_get_ecctype();

	if (hw_block_size != block_size)
		pr_err("block size error! current used blocktype:%d, table blocktype:%d\n", hw_block_size, block_size);
	if (hw_page_size != page_size)
		pr_err("page size error! current used pagetype:%d, table pagetype:%d\n", hw_page_size, page_size);
	pr_info("current used ecc %dbits/512, table ecc %dbits/512\n",
		hi_find_ecc_bits(hw_ecc_type) / 0x2, hi_find_ecc_bits(ecc_type) / 0x2);
	if (hw_ecc_type < ecc_type) {
		pr_err("||===========================ERROR==================================||\n");
		pr_err("||Current used ecc don't meet the flash requirement, Please check it||\n");
		pr_err("||Current used ecc don't meet the flash requirement, Please check it||\n");
		pr_err("||Current used ecc don't meet the flash requirement, Please check it||\n");
		pr_err("||You're at risk for flash reliability                              ||\n");
		pr_err("||==================================================================||\n");
	}
}

void board_nand_select_device(struct nand_chip *nand, int chip)
{
	int32_t block_size = 0;
	int32_t page_size = 0;
	int32_t ecc_type = 0;
	struct hi_nand_host *hi_host = NULL;
	struct hi_nand_chip *hi_chip = NULL;
	union hi_fmc_reg_cfg cfg_reg;
	struct nand_ecc_ctrl *ecc = NULL;
	struct mtd_info *mtd = NULL;

	if (nand == NULL)
		return;

	hi_host = nand_get_controller_data(nand);
	hi_chip = hi_host->chip;
	ecc = &nand->ecc;
	mtd = nand_to_mtd(nand);

	hi_match_page_size(nand, &page_size);
	hi_match_block_size(nand, &block_size);
	hi_match_ecc_type(nand, &ecc_type);
	hi_nand_cfg_check(block_size, page_size, ecc_type);

	cfg_reg.value = hi_fmc_read(HI_FMC_REG_CFG);
	cfg_reg.bits.flash_sel = (uint8_t)hi_chip->nand_flash_type & 0x3; /* limit to 2 bits */
	hi_fmc_write(HI_FMC_REG_CFG, cfg_reg.value);

	nand->block_markbad = hi_nand_block_markbad;
	ecc->write_oob_raw = hi_nand_write_oob_std;
	mtd->_erase = hi_nand_erase;
	mtd->type = MTD_NANDFLASH;

	if (hi_host->init)
		hi_host->init(hi_host);
}
