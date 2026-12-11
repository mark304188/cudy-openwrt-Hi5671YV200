/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: spiflash initialization entry and external interface definition
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <errno.h>
#include <fdtdec.h>
#include <spi_flash.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm.h>
#include <dm/device-internal.h>
#endif
#include <hi_types.h>
#include <hi_errno.h>
#include <hi_spi_nor.h>
#include <hi_fmc.h>
#include <securec.h>
#include "hi_spi_nor_drv.h"
#include "hi_spi_nor_mtd.h"

/* flash vendor ID definition */
#define HI_FLASH_MFR_TOSHIBA    0x98
#define HI_FLASH_MFR_SAMSUNG    0xec
#define HI_FLASH_MFR_FUJITSU    0x04
#define HI_FLASH_MFR_NATIONAL   0x8f
#define HI_FLASH_MFR_RENESAS    0x07
#define HI_FLASH_MFR_STMICRO    0x20
#define HI_FLASH_MFR_HYNIX      0xad
#define HI_FLASH_MFR_MICRON     0x2c
#define HI_FLASH_MFR_AMD        0x01
#define HI_FLASH_MFR_EON        0xc8
#define HI_FLASH_MFR_MXIC       0xc2
#define HI_FLASH_SPANSION       0x03
#define HI_FLASH_ATMEL          0x1f
#define HI_FLASH_SST            0xbf
#define HI_FLASH_WINBOND        0xef
#define HI_FLASH_EON            0x1c

struct hi_flash_manuf_info {
	uint32_t id;
	char *name;
};

static struct hi_flash_manuf_info g_flash_manuf_ids[] = {
	{ HI_FLASH_MFR_TOSHIBA,   "Toshiba"       },
	{ HI_FLASH_MFR_SAMSUNG,   "Samsung"       },
	{ HI_FLASH_MFR_FUJITSU,   "Fujitsu"       },
	{ HI_FLASH_MFR_NATIONAL,  "National"      },
	{ HI_FLASH_MFR_RENESAS,   "Renesas"       },
	{ HI_FLASH_MFR_STMICRO,   "ST Micro"      },
	{ HI_FLASH_MFR_HYNIX,     "Hynix"         },
	{ HI_FLASH_MFR_MICRON,    "Micron"        },
	{ HI_FLASH_MFR_AMD,       "AMD/SPANSION"  },
	{ HI_FLASH_MFR_EON,       "EON/ESMT/MIRA" },
	{ HI_FLASH_MFR_MXIC,      "MXIC"          },
	{ HI_FLASH_SPANSION,      "SPANSION"      },
	{ HI_FLASH_ATMEL,         "ATMEL"         },
	{ HI_FLASH_SST,           "SST"           },
	{ HI_FLASH_WINBOND,       "Winbond"       },
	{ HI_FLASH_EON,           "Eon"           },
	{ 0x0,                    "Unknown"       }
};

static struct hi_sfc_ids_s *g_spi_nor_dev = NULL;

static void hi_spi_nor_get_flashinfo(struct hi_sfc_ids_s *spi_nor_dev, struct hi_sfc_chip *chip)
{
	int32_t ret;

	ret = memcpy_s(&chip->spec.wr_ops, sizeof(chip->spec.wr_ops), (void *)&spi_nor_dev->wr_ops,
		sizeof(chip->spec.wr_ops));
	if (ret != EOK)
			return;

	ret = memcpy_s(&chip->spec.rd_ops, sizeof(chip->spec.rd_ops), (void *)&spi_nor_dev->rd_ops,
		sizeof(chip->spec.rd_ops));
	if (ret != EOK)
		return;

	ret = memcpy_s(&chip->spec.uid_ops, sizeof(chip->spec.uid_ops), (void *)&spi_nor_dev->uid_ops,
		sizeof(chip->spec.uid_ops));
	if (ret != EOK)
		return;

	chip->spec.chip_size  = spi_nor_dev->chip_size;
	chip->spec.erase_size = spi_nor_dev->erase_size;
	chip->spec.page_size  = spi_nor_dev->page_size;
	chip->spec.erase_cmd  = spi_nor_dev->erase_cmd;
	chip->total_size      = spi_nor_dev->chip_size;
	pr_info("Chip Size : %x ", chip->spec.chip_size);
	pr_info("Erase Size : %x ", chip->spec.erase_size);
	pr_info("Page Size : %x \n", chip->spec.page_size);
	pr_info("Rcmd[0x%02x] ", chip->spec.rd_ops.cmd);
	pr_info("Wcmd[0x%02x] ", chip->spec.wr_ops.cmd);
	pr_info("Ecmd[0x%02x]\n", chip->spec.erase_cmd);

	return;
}

void hi_sfc_boot_set_spec(uint8_t *buffer, uint32_t *spec_len)
{
	size_t len;
	int32_t ret;

	struct hi_sfc_chip chip;

	hi_spi_nor_get_flashinfo(g_spi_nor_dev, &chip);

	ret = memcpy_s(buffer, sizeof(chip.spec), (void *)&(chip.spec), sizeof(chip.spec));
	if (ret != EOK)
		return;

	len = sizeof(chip.spec);
	*spec_len = (uint32_t)len;
}

static void hi_flash_print_manuf_name(char maf_id)
{
	struct hi_flash_manuf_info *flash_manuf = NULL;

	for (flash_manuf = g_flash_manuf_ids; flash_manuf->id; flash_manuf++) {
		if (maf_id == flash_manuf->id) {
			pr_err("Dev Manuf  : %s\n", flash_manuf->name);
			return;
		}
	}

	pr_err("Dev Manuf  : UNKNOW\n");

	return;
}

/* Erase pages of flash */
static int32_t hi_spi_nor_erase(struct udevice *dev, uint32_t offset, size_t len)
{
	struct erase_info erase;
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct hi_sfc_host *host = dev->priv_;
#else
	struct hi_sfc_host *host = dev->priv;
#endif
	struct hi_sfc_chip *chip = host->chip;
	int32_t ret;
	size_t length = len;

	if (length % chip->mtd.erasesize)
		length = (((length / chip->mtd.erasesize) + 1) * chip->mtd.erasesize);

	memset_s(&erase, sizeof(erase), 0, sizeof(erase));

	erase.addr = offset;
	erase.len  = length;

	hi_fmc_wp_en_set(HI_FALSE);
	ret = hi_spi_nor_mtd_erase(&chip->mtd, &erase);
	hi_fmc_wp_en_set(HI_TRUE);

	return ret;
}

static int32_t hi_spi_nor_read(struct udevice *dev, uint32_t offset, size_t len, void *buf)
{
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct hi_sfc_host *host = dev->priv_;
#else
	struct hi_sfc_host *host = dev->priv;
#endif
	struct hi_sfc_chip *chip = host->chip;

	size_t retlen;
	return hi_spi_nor_mtd_read(&chip->mtd, offset, len, &retlen, buf);
}

static int32_t hi_spi_nor_write(struct udevice *dev, uint32_t offset, size_t len, const void *buf)
{
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct hi_sfc_host *host = dev->priv_;
#else
	struct hi_sfc_host *host = dev->priv;
#endif
	struct hi_sfc_chip *chip = host->chip;
	size_t retlen;
	int32_t ret;

	hi_fmc_wp_en_set(HI_FALSE);
	ret = hi_spi_nor_mtd_write(&chip->mtd, offset, len, &retlen, buf);
	hi_fmc_wp_en_set(HI_TRUE);

	return ret;
}

static int32_t hi_spi_nor_chip_init(struct hi_sfc_chip *chip)
{
	uint8_t id_buf[HI_SPI_ID_MAX_LEN] = {0};
	hi_spi_nor_drv_read_id(id_buf, HI_SPI_ID_MAX_LEN);

	hi_flash_print_manuf_name(id_buf[0]);
	pr_info("SPI ID : 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X 0x%02X\n", id_buf[0],
		id_buf[0x1], id_buf[0x2], id_buf[0x3], id_buf[0x4], id_buf[0x5],
		id_buf[0x6], id_buf[0x7]);

	g_spi_nor_dev = hi_spi_nor_tbl_get_flash_type(id_buf, HI_SPI_ID_MAX_LEN);
	if (g_spi_nor_dev == NULL)
		return HI_RET_FAIL;

	hi_spi_nor_get_flashinfo(g_spi_nor_dev, chip);
	pr_info("Chip Name : %s\n", g_spi_nor_dev->name);
	if (g_spi_nor_dev->config != NULL)
		g_spi_nor_dev->config();

	return HI_RET_SUCC;
}

static int32_t hi_spi_nor_probe(struct udevice *dev)
{
	int32_t ret;
	uint32_t host_size = (uint32_t)(sizeof(struct hi_sfc_chip) + sizeof(struct hi_sfc_host));
	struct hi_sfc_host *host = NULL;

	host = kmalloc(host_size, GFP_KERNEL);
	if (host == NULL) {
		return -HI_RET_MALLOC_FAIL;
	}
	struct hi_sfc_chip *chip =  (struct hi_sfc_chip *)(void *)&host[1];
	struct mtd_info *mtd = &chip->mtd;
	host->chip = chip;
	host->mtd = &chip->mtd;
	host->dev = dev;
	chip->priv = host;
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	dev->priv_ = host;
#else
	dev->priv = host;
#endif

	hi_spi_nor_drv_init();
	ret = hi_spi_nor_chip_init(chip);
	if (ret) {
		pr_err("ERROR! do not support this spi device,please add your dev spec to ids first!\n");
		kfree(host);
		return HI_RET_SUCC;
	}

	ret = hi_spi_nor_mtd_contact(mtd);
	if (ret) {
		return ret;
	}

	return HI_RET_SUCC;
}

static int32_t hi_spi_nor_remove(struct udevice *dev)
{
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct hi_sfc_host *host = dev->priv_;
#else
	struct hi_sfc_host *host = dev->priv;
#endif
	struct mtd_info *mtd = host->mtd;
	hi_spi_nor_mtd_unregister(mtd);
	kfree(host);
	return HI_RET_SUCC;
}

static const struct dm_spi_flash_ops hi_sfc_ops = {
	.read = hi_spi_nor_read,
	.write = hi_spi_nor_write,
	.erase = hi_spi_nor_erase,
};

int32_t hi_spi_nor_drv_register(void)
{
	int32_t ret;
	struct udevice *dev = NULL;
	struct udevice *fmc_dev = NULL;

	ret = uclass_get_device(UCLASS_MTD, 0, &fmc_dev); /* get mtd dev then ofdata */
	if ((ret != HI_RET_SUCC) || (fmc_dev == NULL)) {
		pr_err("ret:%d\n", ret);
		return -ENODEV;
	}
	/* this func will call auto alloc, drv.ofdata_to_platdata then probe */
	ret = uclass_get_device(UCLASS_SPI_FLASH, 0, &dev);
	if ((ret != HI_RET_SUCC) || (dev == NULL)) {
		pr_err("err sfc null\n");
		return -ENODEV;
	}

	return HI_RET_SUCC;
}

static const struct udevice_id hi_sfc_ids[] = {
	{ .compatible = "hsan,sfc", },
	{ }
};

U_BOOT_DRIVER(hi_sfc) = {
	.name		= "hi_sfc",
	.id		= UCLASS_SPI_FLASH,
	.of_match	= hi_sfc_ids,
	.probe		= hi_spi_nor_probe,
	.remove		= hi_spi_nor_remove,
	.ops		= &hi_sfc_ops,
};

UCLASS_DRIVER(hi_sfc) = {
	.id   = UCLASS_SPI_FLASH,
	.name = "hi_sfc",
};
