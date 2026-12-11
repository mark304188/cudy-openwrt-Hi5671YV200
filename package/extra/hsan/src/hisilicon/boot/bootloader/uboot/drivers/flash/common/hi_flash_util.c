/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: flash util driver
 * Author: hisilicon
 * Create: 2021-06-10
 * History: 2021-06-10
 */

#include <common.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <mtd.h>
#include <mmc.h>
#include <nand.h>
#include <hi_nand.h>
#include <hi_mmc_partition.h>
#include <hi_flash_util.h>
#include <linux/mtd/mtd.h>

#define MMC_BLOCK_SIZE 512

static bool mtd_is_aligned_with_min_io_size(const struct mtd_info *mtd, u64 size)
{
	return do_div(size, mtd->writesize) == 0;
}

static bool mtd_is_aligned_with_block_size(const struct mtd_info *mtd, uint64_t size)
{
	return do_div(size, mtd->erasesize) == 0;
}

#ifdef CONFIG_MMC
static bool mmc_is_aligned_with_min_io_size(u64 size)
{
	return !do_div(size, MMC_BLOCK_SIZE);
}
#endif

struct mtd_info *hi_get_mtd_using_name(const char *name)
{
	struct mtd_info *mtd = NULL;

	if (name == NULL)
		return NULL;

	mtd_probe_devices();
	mtd = get_mtd_device_nm(name);
	if (IS_ERR_OR_NULL(mtd))
		pr_err("MTD device %s not found, ret %ld\n", name, PTR_ERR(mtd));

	return mtd;
}

static int32_t hi_check_skip_len(struct mtd_info *mtd, uint64_t offset, size_t length, size_t *used)
{
	size_t len_excl_bad = 0;
	int32_t ret = 0;
	uint64_t ofs = offset;

	if ((mtd == NULL) || (used == NULL))
		return -1;

	while (len_excl_bad < length) {
		size_t block_len, block_off;
		loff_t block_start;

		*used = len_excl_bad;

		if (ofs >= mtd->size)
			return -1;

		block_start = (loff_t)(ofs & ~(mtd->erasesize - 0x1));
		block_off = ofs & (mtd->erasesize - 1);
		block_len = mtd->erasesize - block_off;

		if (nand_block_isbad(mtd, block_start) == 0 && block_len != 0)
			len_excl_bad += block_len;
		else
			ret = 1;

		ofs += block_len;
	}
	return ret;
}


static void hi_fill_oob_ops(struct mtd_oob_ops *io_op, uint8_t *buffer)
{
	if ((io_op == NULL) || (buffer == NULL))
		return;

	io_op->mode = MTD_OPS_AUTO_OOB;
	io_op->ooblen = 0x0;
	io_op->datbuf = buffer;
	io_op->oobbuf = NULL;

	return;
}

static int32_t hi_flash_mtd_util_rw(struct mtd_info *mtd, uint8_t *buffer, uint64_t offset, size_t length,
	enum hi_flash_op_e op_type)
{
	int32_t ret = HI_RET_SUCC;
	int32_t block_start;
	uint64_t off, remaining;
	bool has_pages = false;
	struct mtd_oob_ops io_op = {0};
	size_t len = length;

	if (mtd->type == MTD_NANDFLASH)
		has_pages = true;

	if (!mtd_is_aligned_with_min_io_size(mtd, len)) {
		len = round_up(len, mtd->writesize);
		pr_info("Size not on a page boundary (0x%x), rounding to 0x%x\n", mtd->writesize, len);
	}

	remaining = len;
	off = offset;
	hi_fill_oob_ops(&io_op, buffer);
	io_op.len = has_pages ? mtd->writesize : len;

	while (mtd_block_isbad(mtd, (loff_t)off))
		off += mtd->erasesize;

	while (remaining) {
		if (mtd_block_isbad(mtd, (loff_t)off)) {
			off += mtd->erasesize;
			continue;
		}

		if (op_type == HI_FLASH_WRITE_E)
			ret = mtd_write_oob(mtd, (loff_t)off, &io_op);
		else if (op_type == HI_FLASH_READ_E)
			ret = mtd_read_oob(mtd, (loff_t)off, &io_op);
		if (ret) {
			pr_err("Failure at offset 0x%llx\n", off);
			break;
		}
		if (io_op.retlen == 0)
			break;
		off += io_op.retlen;
		remaining -= io_op.retlen;
		io_op.datbuf += io_op.retlen;
		io_op.oobbuf += io_op.oobretlen;
	}

	if ((ret != 0) && (op_type == HI_FLASH_WRITE_E)) {
		ret = mtd_write_oob(mtd, (loff_t)off, &io_op);
		if ((ret != 0) && (mtd->type == MTD_NANDFLASH)) {
			block_start = (int32_t)(off & ~(mtd->erasesize - 0x1));
			mtd_block_markbad(mtd, block_start);
		}
	}

	return ret;
}

int32_t hi_flash_mtd_util_write(struct mtd_info *mtd, uint8_t *buffer, uint64_t offset, size_t length)
{
	int32_t need_skip;
	size_t used_for_write = 0;
	size_t len = length;

	if ((mtd == NULL) || (buffer == NULL) || (len == 0))
		return -EINVAL;

	if ((offset & (mtd->writesize - 0x1)) != 0) {
		pr_err("Attempt to write non block-aligned data\n");
		return -EINVAL;
	}

	need_skip = hi_check_skip_len(mtd, offset, len, &used_for_write);
	if (need_skip < 0) {
		if (len > mtd->size) {
			pr_err("Attempt to write outside the flash area\n");
			return -EINVAL;
		} else {
			pr_err("Attempt to write whole mtd flash area\n");
			len = used_for_write;
		}
	}

	if (used_for_write > mtd->size) {
		pr_err("Size of write exceeds partition or device limit \n");
		return -EFBIG;
	}

	return hi_flash_mtd_util_rw(mtd, buffer, offset, len, HI_FLASH_WRITE_E);
}

int32_t hi_flash_mtd_util_read(struct mtd_info *mtd, uint8_t *buffer, uint64_t offset, size_t length)
{
	int32_t need_skip;
	size_t used_for_read = 0;
	size_t len = length;

	if ((mtd == NULL) || (buffer == NULL) || (len == 0))
		return -EINVAL;

	if ((offset & (mtd->writesize - 0x1)) != 0) {
		pr_err("Attempt to read non block-aligned data\n");
		return -EINVAL;
	}

	need_skip = hi_check_skip_len(mtd, offset, len, &used_for_read);
	if (need_skip < 0) {
		if (len > mtd->size) {
			pr_err("Attempt to read outside the flash area\n");
			return -EINVAL;
		} else {
			pr_err("Attempt to read whole mtd flash area\n");
			len = used_for_read;
		}
	}

	if (used_for_read > mtd->size) {
		pr_err("Size of read exceeds partition or device limit \n");
		return -EFBIG;
	}

	return hi_flash_mtd_util_rw(mtd, buffer, offset, len, HI_FLASH_READ_E);
}

int32_t hi_flash_mtd_util_erase(struct mtd_info *mtd, uint64_t offset, size_t length)
{
	int32_t ret = HI_RET_SUCC;
	int32_t need_skip;
	size_t used_for_erase = 0;
	struct erase_info erase_op = {0};
	erase_op.mtd = mtd;
	erase_op.addr = offset;
	erase_op.len = length;
	erase_op.scrub = 0x0;

	if (mtd->erasesize == 0)
		return -EINVAL;

	if ((offset & (mtd->erasesize - 0x1)) != 0)
		return -EINVAL;

	if (!mtd_is_aligned_with_block_size(mtd, offset)) {
		pr_err("Offset not aligned with a block (0x%x)\n", mtd->erasesize);
		return -EINVAL;
	}

	if (!mtd_is_aligned_with_block_size(mtd, length)) {
		pr_err("Size not a multiple of a block (0x%x)\n", mtd->erasesize);
		return -EINVAL;
	}

	need_skip = hi_check_skip_len(mtd, offset, length, &used_for_erase);
	if (need_skip < 0) {
		if (length > mtd->size) {
			pr_err("Attempt to erase outside the flash area\n");
			return -EINVAL;
		} else {
			pr_err("Attempt to erase whole mtd flash area\n");
		}
	}

	if (used_for_erase > mtd->size) {
		pr_err("Size of write exceeds partition or device limit \n");
		return -EFBIG;
	}

	while (erase_op.len != 0) {
		ret = mtd_erase(mtd, &erase_op);
		if (ret != -EIO)
			break;
		if (erase_op.fail_addr - erase_op.addr == 0 && mtd->erasesize == 0)
			break;
		erase_op.len -= erase_op.fail_addr - erase_op.addr;
		erase_op.len -= mtd->erasesize;
		erase_op.addr = erase_op.fail_addr + mtd->erasesize;
	}

	return ((ret != 0 && ret != -EIO) ? (-EINVAL) : 0);
}

#ifdef CONFIG_MMC
static int32_t hi_flash_mmc_util_rw(struct hi_mmc_partition *mmc_part, struct mmc *mmc, struct hi_buffer_attr *buff,
	enum hi_flash_op_e op_type)
{
	uint32_t block_shift;
	uint64_t startblock;
	uint64_t endblock;
	uint64_t blkcnt;
	uint32_t n;

	if (!mmc_is_aligned_with_min_io_size(buff->length)) {
		buff->length = round_up(buff->length, MMC_BLOCK_SIZE);
		pr_info("Size not on a page boundary (0x%x), rounding to 0x%x\n", MMC_BLOCK_SIZE, buff->length);
	}

	block_shift = ffs(MMC_BLOCK_SIZE) - 1;
	startblock = (mmc_part->offset + buff->offset) >> block_shift;
	endblock = (mmc_part->offset + buff->offset + buff->length - 1) >> block_shift;
	blkcnt = endblock - startblock + 1;

	if (op_type == HI_FLASH_WRITE_E)
		n = blk_dwrite((struct blk_desc *)mmc_get_blk_desc(mmc), startblock, blkcnt, buff->buffer);
	else if (op_type == HI_FLASH_READ_E)
		n = blk_dread((struct blk_desc *)mmc_get_blk_desc(mmc), startblock, blkcnt, buff->buffer);
	pr_info("%d blocks %s: %s\n", n, (op_type == HI_FLASH_WRITE_E) ? "write" : "read", (n == blkcnt) ?
		"OK" : "ERROR");
	return (n == blkcnt) ? HI_RET_SUCC : HI_RET_FAIL;
}

static int32_t hi_flash_mmc_util_e(struct hi_mmc_partition *mmc_part, struct mmc *mmc, uint64_t offset, size_t length)
{
	uint32_t block_shift;
	uint64_t startblock;
	uint64_t endblock;
	uint64_t blkcnt;
	uint32_t n;

	if (!mmc_is_aligned_with_min_io_size(length)) {
		length = round_up(length, MMC_BLOCK_SIZE);
		pr_info("Size not on a page boundary (0x%x), rounding to 0x%x\n", MMC_BLOCK_SIZE, length);
	}

	block_shift = ffs(MMC_BLOCK_SIZE) - 1;
	startblock = (mmc_part->offset + offset) >> block_shift;
	endblock = (mmc_part->offset + offset + length - 1) >> block_shift;
	blkcnt = endblock - startblock + 1;

	n = blk_derase((struct blk_desc *)mmc_get_blk_desc(mmc), startblock, blkcnt);
	pr_info("%d blocks erased: %s\n", n, (n == blkcnt) ? "OK" : "ERROR");
	return (n == blkcnt) ? HI_RET_SUCC : HI_RET_FAIL;
}
#else
static int32_t hi_flash_mmc_util_rw(struct hi_mmc_partition *mmc_part, struct mmc *mmc, struct hi_buffer_attr *buff,
	enum hi_flash_op_e op_type)
{
	return HI_RET_SUCC;
}

static int32_t hi_flash_mmc_util_e(struct hi_mmc_partition *mmc_part, struct mmc *mmc, uint64_t offset, size_t length)
{
	return HI_RET_SUCC;
}
#endif

int32_t hi_flash_mmc_util_write(const char *part_name, struct mmc *mmc, uint8_t *buffer, uint64_t offset, size_t length)
{
	int32_t need_skip;
	struct hi_mmc_partition *mmc_part = NULL;
	struct hi_buffer_attr buff = {0};

	mmc_part = hi_mmc_get_partition(part_name);
	if (mmc_part == NULL)
		return -EINVAL;

	if ((offset & (MMC_BLOCK_SIZE - 0x1)) != 0) {
		pr_err("Attempt to write non block-aligned data\n");
		return -EINVAL;
	}

	need_skip = (int32_t)(mmc_part->size + mmc_part->offset - (length + offset + mmc_part->offset));
	if (need_skip < 0) {
		pr_err("Attempt to write outside the flash area\n");
		return -EINVAL;
	}

#ifdef CONFIG_MMC
	if (mmc_getwp(mmc) == 1) {
		pr_err("Error: card is write protected!\n");
		return HI_RET_FAIL;
	}
#endif

	buff.buffer = buffer;
	buff.length = length;
	buff.offset = offset;
	return hi_flash_mmc_util_rw(mmc_part, mmc, &buff, HI_FLASH_WRITE_E);
}

int32_t hi_flash_mmc_util_read(const char *part_name, struct mmc *mmc, uint8_t *buffer, uint64_t offset, size_t length)
{
	int32_t need_skip;
	struct hi_mmc_partition *mmc_part = NULL;
	struct hi_buffer_attr buff = {0};

	mmc_part = hi_mmc_get_partition(part_name);
	if (mmc_part == NULL)
		return -EINVAL;

	if ((offset & (MMC_BLOCK_SIZE - 0x1)) != 0) {
		pr_err("Attempt to read non block-aligned data\n");
		return -EINVAL;
	}

	need_skip = (int32_t)(mmc_part->size + mmc_part->offset - (length + offset + mmc_part->offset));
	if (need_skip < 0) {
		pr_err("Attempt to read outside the flash area\n");
		return -EINVAL;
	}

	buff.buffer = buffer;
	buff.length = length;
	buff.offset = offset;
	return hi_flash_mmc_util_rw(mmc_part, mmc, &buff, HI_FLASH_READ_E);
}

int32_t hi_flash_mmc_util_erase(const char *part_name, struct mmc *mmc, uint64_t offset, size_t length)
{
	int32_t need_skip;
	struct hi_mmc_partition *mmc_part = NULL;

	mmc_part = hi_mmc_get_partition(part_name);
	if (mmc_part == NULL)
		return -EINVAL;

	if ((offset & (MMC_BLOCK_SIZE - 0x1)) != 0) {
		pr_err("Attempt to erase non block-aligned data\n");
		return -EINVAL;
	}

	need_skip = (int32_t)(mmc_part->size + mmc_part->offset - (length + offset + mmc_part->offset));
	if (need_skip < 0) {
		pr_err("Attempt to erase outside the flash area\n");
		return -EINVAL;
	}

#ifdef CONFIG_MMC
	if (mmc_getwp(mmc) == 1) {
		pr_err("Error: card is write protected!\n");
		return HI_RET_FAIL;
	}
#endif

	return hi_flash_mmc_util_e(mmc_part, mmc, offset, length);
}

int32_t hi_flash_util_write(const char *part_name, uint8_t *buffer, uint64_t offset, size_t length)
{
	enum hi_flash_type flash_type = hi_flash_get_type();
	struct mmc *mmc = NULL;
	struct mtd_info *mtd = NULL;
	int32_t ret;

#if defined(CONFIG_CHIP_QISHAN)
	bool flag = false;
#endif

	if ((part_name == NULL) || (buffer == NULL) || (length == 0))
		return -EINVAL;

#if defined(CONFIG_CHIP_QISHAN)
	if (strncmp(part_name, "esbc", 4) == 0) /* compare "esbc" with part_name's 4 chars */
		flag = true;

#endif

	if (flash_type == HI_FLASH_TYPE_EMMC) {
		mmc = hi_init_mmc_dev(0, false);
		if (mmc == NULL)
			return -EINVAL;

		ret = hi_flash_mmc_util_write(part_name, mmc, buffer, offset, length);
	} else {
		mtd = hi_get_mtd_using_name((char *)part_name);
		if (mtd == NULL)
			return -EINVAL;

#if defined(CONFIG_CHIP_QISHAN)
		if (flag)
			hi_fmc_set_randomizer(1);
#endif

		ret = hi_flash_mtd_util_write(mtd, buffer, offset, length);

#if defined(CONFIG_CHIP_QISHAN)
		if (flag)
			hi_fmc_set_randomizer(0);
#endif
	}

	return ret;
}

int32_t hi_flash_util_read(const char *part_name, uint8_t *buffer, uint64_t offset, size_t length)
{
	enum hi_flash_type flash_type = hi_flash_get_type();
	struct mmc *mmc = NULL;
	struct mtd_info *mtd = NULL;
	int32_t ret;

	if ((part_name == NULL) || (buffer == NULL) || (length == 0))
		return -EINVAL;

	if (flash_type == HI_FLASH_TYPE_EMMC) {
		mmc = hi_init_mmc_dev(0, false);
		if (mmc == NULL)
			return -EINVAL;

		ret = hi_flash_mmc_util_read(part_name, mmc, buffer, offset, length);
	} else {
		mtd = hi_get_mtd_using_name((char *)part_name);
		if (mtd == NULL)
			return -EINVAL;

		ret = hi_flash_mtd_util_read(mtd, buffer, offset, length);
	}

	return ret;
}

int32_t hi_flash_util_erase(const char *part_name, uint64_t offset, size_t length)
{
	enum hi_flash_type flash_type = hi_flash_get_type();
	struct mmc *mmc = NULL;
	struct mtd_info *mtd = NULL;
	int32_t ret;

	if ((part_name == NULL) || (length == 0))
		return -EINVAL;

	if (flash_type == HI_FLASH_TYPE_EMMC) {
		mmc = hi_init_mmc_dev(0, false);
		if (mmc == NULL)
			return -EINVAL;

		ret = hi_flash_mmc_util_erase(part_name, mmc, offset, length);
	} else {
		mtd = hi_get_mtd_using_name((char *)part_name);
		if (mtd == NULL)
			return -EINVAL;

		ret = hi_flash_mtd_util_erase(mtd, offset, length);
	}

	return ret;
}
