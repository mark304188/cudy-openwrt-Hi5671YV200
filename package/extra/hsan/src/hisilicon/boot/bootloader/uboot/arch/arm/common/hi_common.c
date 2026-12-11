/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: DMA coherent driver
 * Author: hsan
 * Create: 2024-01-03
 * History:
 */
#include <common.h>
#include <init.h>
#include <asm/setup.h>
#include <linux/libfdt.h>

#define SERIAL_IP_PL011 0x11
#define SERIAL_IP_DW8250 0x8250
#define SERIAL_IP_INVALID 0xFFFF

DECLARE_GLOBAL_DATA_PTR;

void get_board_serial(struct tag_serialnr *serialnr)
{
	const void *fdt = gd->fdt_blob;
	const char *path = NULL;
	int32_t node;
	struct fdt_resource res;
	int32_t ret;

	path = fdt_get_alias(fdt, "console");
	if (path == NULL) {
		printf("alias console not found\n");
		return;
	}
	printf("alias console=%s\n", path);
	node = fdt_path_offset(fdt, path);
	if (node < 0) {
		printf("console node not found\n");
		return;
	}

	if (!fdt_node_check_compatible(fdt, node, "arm,pl011")) {
		serialnr->high = SERIAL_IP_PL011;
	} else if (!fdt_node_check_compatible(fdt, node, "snps,dw-apb-uart")) {
		serialnr->high = SERIAL_IP_DW8250;
	} else {
		serialnr->high = SERIAL_IP_INVALID;
		printf("serial ip not compatible\n");
	}

	ret = fdt_get_resource(fdt, node, "reg", 0, &res);
	if (ret) {
		printf("serial reg not found\n");
		return;
	}
	serialnr->low = (uint32_t)res.start;
	printf("serialnr->high=0x%x, serialnr->low=0x%x, atag_addr=0x%lx\n",
		serialnr->high, serialnr->low, gd->bd->bi_boot_params);
}
