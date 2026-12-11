/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: Basic Flash Interfaces file
 * Author: hsan
 * Create: 2013-8-01
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <securec.h>
#include <hi_types.h>
#include <hi_spi_nor.h>
#include <hi_fmc.h>

#define HI_MTD_PARTS_LEN 512

#if defined(CONFIG_SYS_MTDPARTS_RUNTIME)
void board_mtdparts_default(const char **mtdids, const char **mtdparts)
{
	uint32_t len;
	int32_t mtd_node, partition_node, prop_len;
	struct fdt_resource fres;
	const char *label = NULL;
	static const char *ids = CONFIG_MTDIDS_DEFAULT;
	static char parts[HI_MTD_PARTS_LEN + 1];

	(void)memset_s(parts, sizeof(parts), 0, sizeof(parts));
	(void)strcpy_s(parts, sizeof(parts), "hi_nfc:");

	mtd_node = fdt_node_offset_by_compatible(gd->fdt_blob, 0, "fixed-partitions");
	if (mtd_node < 0)
		goto out;

	fdt_for_each_subnode(partition_node, gd->fdt_blob, mtd_node) {
		label = fdt_getprop(gd->fdt_blob, partition_node, "label", &prop_len);
		if (label == NULL)
			continue;
		if (fdt_get_resource(gd->fdt_blob, partition_node, "reg", 0, &fres) < 0)
			continue;
		len = (uint32_t)strlen(parts);
		/* %u is for compatibility with 32-bit and 64-bit */
		if (sprintf_s(parts + len, HI_MTD_PARTS_LEN - len, "%u(%s),",
			(uint32_t)(fres.end - fres.start + 1), label) < 0) {
			break;
		}
	}

	len = (uint32_t)strlen(parts) - 1;
	if (parts[len] == ',')
		parts[len] = 0;

out:
	*mtdids = ids;
	*mtdparts = parts;
}
#endif

enum hi_flash_type hi_flash_get_type(void)
{
	enum hi_flash_type type;
	union hi_fmc_reg_cfg reg;
	uint32_t fmc_addr;
	ofnode node;

#ifdef CONFIG_MMC
	uint32_t val;
	ofnode iomux_node;
	uintptr_t iomux_base;
	uint32_t nf_boot_pin[0x2];

	iomux_node = ofnode_by_compatible(ofnode_null(), "hsan, iomux");
	iomux_base = ofnode_get_addr_index(iomux_node, 1);
	ofnode_read_u32_array(iomux_node, "nf_boot_pin", nf_boot_pin, 0x2);
	hi_reg_read(iomux_base + nf_boot_pin[0], val);
	if ((val & nf_boot_pin[1]) == nf_boot_pin[1]) {
		type = HI_FLASH_TYPE_EMMC;
		return type;
	}
#endif

	node = ofnode_by_compatible(ofnode_null(), "hsan,fmc");
	if (!ofnode_valid(node))
		return -ENODEV;

	fmc_addr = (uint32_t)ofnode_get_addr(node);
	hi_reg_read(fmc_addr + HI_FMC_REG_CFG, reg.value);
	switch (reg.bits.flash_sel) {
	case HI_FLASH_SEL_SPI_NOR:
		type = HI_FLASH_TYPE_SPI_NOR_E;
		break;
	case HI_FLASH_SEL_SPI_NAND:
		type = HI_FLASH_TYPE_SPI_NAND_E;
		break;
	case HI_FLASH_SEL_NAND:
		type = HI_FLASH_TYPE_NAND_E;
		break;
	default:
		type = HI_FLASH_TYPE_SPI_NAND_E;
		break;
	}
	return type;
}
