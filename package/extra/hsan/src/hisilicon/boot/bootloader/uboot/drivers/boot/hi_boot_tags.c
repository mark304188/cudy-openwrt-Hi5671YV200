/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: setup boot tags to kernel
 * Author: hsan
 * Create: 2020-8-3
 * History: 2020-8-3
 */

#include <common.h>
#include <asm/setup.h>
#include <hi_fmc.h>
#include <hi_nand.h>
#include <hi_spi_nor.h>
#include <hi_types.h>
#include <hi_comdef.h>

#define HI_BOOTM_ATAG_FLASH  0x5441000A
#define HI_FLASH_INFO_OFFSET 2

struct hi_bootm_tag_flashinfo {
	int8_t flashinfo[1];
};

static int32_t hi_boot_read_flash_info(uint8_t *buffer, uint32_t *all_len)
{
	uint32_t speclen = 0;
	enum hi_flash_type flash_type = hi_flash_get_type();

	/* Number of mtd partitions stored in byte 0 */
	buffer[0] = 0;

	/* Transmitting Spec Information */
	if (flash_type == HI_FLASH_TYPE_NAND_E || flash_type == HI_FLASH_TYPE_SPI_NAND_E)
		/* Copy the NAND specifications and BBT. */
		hi_nand_boot_set_spec(buffer + HI_FLASH_INFO_OFFSET, &speclen, flash_type);
	else if (flash_type == HI_FLASH_TYPE_SPI_NOR_E)
		hi_sfc_boot_set_spec(buffer + HI_FLASH_INFO_OFFSET, &speclen);

	buffer[speclen + HI_FLASH_INFO_OFFSET] = '\0';
	*all_len = speclen + HI_FLASH_INFO_OFFSET;

	return 0;
}

/* Copy the parameters to be passed to the kernel to flash_tag. */
static struct tag *hi_bootm_setup_flash_tag(struct tag *params)
{
	uint32_t len  = 0;
	uint8_t *buf = (uint8_t *)&params->u;

	/* Reads the mtd partition information and sends it to the kernel. */
	if (hi_boot_read_flash_info(buf, &len))
		return params;

	params->hdr.tag  = HI_BOOTM_ATAG_FLASH;

	/* 2 Shift right 2bit */
	params->hdr.size = (((uint32_t)sizeof(struct tag_header) + len) >> 2) + 1;

	params = tag_next(params);

	return params;
}

void setup_board_tags(struct tag **in_params)
{
	struct tag *params = *in_params;

	params = hi_bootm_setup_flash_tag(params);
	if (params == NULL) {
		printf("HSAN: search tag of flash_info failed\n");
		return;
	}

	*in_params = params;
}
