/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: spi nor flash driver for mtd interface, suport file system
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <watchdog.h>
#include <hi_spi_nor.h>
#include <securec.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_register.h>
#include "hi_spi_nor_drv.h"
#include "hi_spi_nor_mtd.h"

#define SF_MTD_NAME_MAX_NUM  8
static bool sf_mtd_registered;
static char sf_mtd_name[SF_MTD_NAME_MAX_NUM];

static int32_t spi_flash_mtd_number(void)
{
	return 0;
}

int32_t hi_spi_nor_mtd_erase(struct mtd_info *mtd, struct erase_info *erase_info)
{
	uint32_t offset = (uint32_t)erase_info->addr;
	uint32_t len = (uint32_t)erase_info->len;
	uint32_t erase_len = mtd->erasesize;
	struct hi_sfc_chip *chip = container_of(mtd, struct hi_sfc_chip, mtd);
	struct hi_sfc_host *host = chip->priv;

	if (erase_len == 0)
		return HI_RET_FAIL;

	if (erase_info->addr + erase_info->len > mtd->size) {
		pr_err("erase area out of range of mtd.\n");
		return HI_RET_FAIL;
	}

	if ((uint32_t)erase_info->addr & (mtd->erasesize - 1)) {
		pr_err("erase start address is not alignment.\n");
		return HI_RET_FAIL;
	}

	if ((uint32_t)erase_info->len & (mtd->erasesize - 1)) {
		pr_err("erase length is not alignment.\n");
		return HI_RET_FAIL;
	}

	while (len) {
		WATCHDOG_RESET();
		if (hi_spi_nor_drv_erase_sector(host, offset, erase_len)) {
			erase_info->state = MTD_ERASE_FAILED;
			return HI_RET_FAIL;
		}

		pr_info("\rErasing at 0x%08x complete", offset);

		offset += erase_len;
		len    -= erase_len;
	}

	pr_info("\n");

	erase_info->state = MTD_ERASE_DONE;

	return HI_RET_SUCC;
}

int32_t hi_spi_nor_mtd_write(struct mtd_info *mtd, loff_t dst_addr, size_t len,
	size_t *retlen, const unsigned char *buf)
{
	size_t write_len = len;
	uint32_t offset = (uint32_t)dst_addr;
	struct hi_sfc_chip *chip = container_of(mtd, struct hi_sfc_chip, mtd);
	struct hi_sfc_host *host = chip->priv;

	if ((offset + write_len) > mtd->size) {
		pr_err("write data out of range.\n");
		return HI_RET_FAIL;
	}

	*retlen = 0;
	if (write_len == 0) {
		pr_err("write length is 0.\n");
		return HI_RET_SUCC;
	}

	if ((offset + write_len) > chip->spec.chip_size)
		pr_err("ERROR: out of range!\r\n");
	else
		hi_spi_nor_drv_write(host, buf, offset, (uint32_t)write_len);

	*retlen = len;
	return HI_RET_SUCC;
}

int32_t hi_spi_nor_mtd_read(struct mtd_info *mtd, loff_t src_addr, size_t len, size_t *retlen, unsigned char *buf)
{
	uint32_t offset = (uint32_t)src_addr;
	uint32_t read_len = (uint32_t)len;
	struct hi_sfc_chip *chip = container_of(mtd, struct hi_sfc_chip, mtd);
	struct hi_sfc_host *host = chip->priv;

	if ((offset + read_len) > (uint32_t)(mtd->size)) {
		pr_err("read area out of mtd size(0x%llx).\n", mtd->size);
		return HI_RET_FAIL;
	}

	*retlen = 0;
	if (read_len == 0) {
		pr_err("read length is 0.\n");
		return HI_RET_SUCC;
	}

	if ((offset + read_len) > chip->spec.chip_size)
		pr_err("read area out of flash size(0x%x).\n", chip->spec.chip_size);
	else
		hi_spi_nor_drv_read(host, buf, offset, read_len);

	*retlen = (size_t)len;
	return HI_RET_SUCC;
}

int32_t hi_spi_nor_mtd_contact(struct mtd_info *mtd)
{
	int32_t ret;
	struct hi_sfc_chip *chip = container_of(mtd, struct hi_sfc_chip, mtd);
	int32_t num = spi_flash_mtd_number();

	if (sf_mtd_registered) {
		ret = del_mtd_device(mtd);
		if (ret)
			return ret;

		sf_mtd_registered = false;
	}

	sf_mtd_registered = false;
	memset_s(mtd, sizeof(struct mtd_info), 0, sizeof(struct mtd_info));

	ret = sprintf_s(sf_mtd_name, SF_MTD_NAME_MAX_NUM, "nor%d", num);
	if (ret == -1) {
		return HI_RET_FAIL;
	}
	mtd->name = sf_mtd_name;
	mtd->type = MTD_NORFLASH;
	mtd->flags = MTD_CAP_NORFLASH;
	mtd->writesize = chip->spec.page_size;
	mtd->erasesize = chip->spec.erase_size;
	mtd->numeraseregions = 0;
	mtd->size = chip->total_size;

	mtd->_erase = hi_spi_nor_mtd_erase;
	mtd->_write = hi_spi_nor_mtd_write;
	mtd->_read = hi_spi_nor_mtd_read;

	ret = add_mtd_device(mtd);
	if (ret == 0)
		sf_mtd_registered = true;

	return ret;
}

void hi_spi_nor_mtd_unregister(struct mtd_info *mtd)
{
	int32_t ret;

	if (!sf_mtd_registered)
		return;

	ret = del_mtd_device(mtd);
	if (ret == 0) {
		sf_mtd_registered = false;
		return;
	}
}
