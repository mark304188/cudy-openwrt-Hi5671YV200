/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2016-2020. All rights reserved.
 * Description: bootfip Command File
 * Author: hsan
 * Create: 2016-6-1
 * History: 2019-1-29 hsan code restyle
 */
#include <common.h>
#include <command.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include "hi_load_fip.h"

#define BOOTFIP_REPEATABLE 2
#define BOOTFIP_ARGC 2
#define BOOTFIP_ARG_ADDR 1
#define BOOTFIP_ARG_FLAG 2

static char hi_bootfip_help_text[] =
	"<addr> <bootm_flag>\n"
	"bootfip 0x85000000    -- secboot will read the fip image to 0x85000000 from flash\n"
	"bootfip 0x85000000 1  -- secboot will read the fip image to 0x85000000 from flash\n"
	"bootfip 0x85000000 0  -- the fip image already exists at 0x85000000, and no secboot\n"
	"\n";

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
int32_t hi_do_bootfip(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
int32_t hi_do_bootfip(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	uintptr_t fip_addr;
	int32_t bootm_flag = HI_TRUE;

	if (argc < BOOTFIP_ARGC)
		fip_addr = CONFIG_SYS_LOAD_ADDR;
	else
		fip_addr = simple_strtoul(argv[BOOTFIP_ARG_ADDR], NULL, 0x10);

	if (argc > BOOTFIP_ARGC)
		bootm_flag = (int32_t)simple_strtoul(argv[BOOTFIP_ARG_FLAG], NULL, 0x10);

	if (fip_addr == 0)
		return CMD_RET_USAGE;

	return hi_bootm_fip(fip_addr, bootm_flag);
}

U_BOOT_CMD(
	bootfip, CONFIG_SYS_MAXARGS, BOOTFIP_REPEATABLE, hi_do_bootfip,
	"boot fip from memory", hi_bootfip_help_text
);
