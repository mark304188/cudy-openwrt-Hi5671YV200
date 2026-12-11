/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2025-2025. All rights reserved.
 * Description: ddr training cmd file
 * Author: hsan
 * Create: 2025-03-29
 * History:
 */

#include <common.h>
#include <command.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_register.h>
#include "hi_ddr_training.h"

#define DDR_TRAINING_CMD_REPEATABLE			1
#define DDR_TRAINING_CMD_MAX_ARGC			1

typedef struct {
	uint8_t bit_pos;
	const char *name;
} ddr_training_info;

static const ddr_training_info info[] = {
	{0x4, "write leveling training"},
	{0x5, "gate training"},
	{0x6, "phy read data latch training"},
	{0x7, "second write leveling training"},
	{0x8, "read data eye training"},
	{0x9, "write data eye training"}
};

void hi_print_ddr_training(void)
{
	uint32_t val;
	uint8_t i;

	hi_reg_read(HI_DDR_TRAINING_BASE, val);
	for (i = 0; i < sizeof(info)/sizeof(info[0]); i++) {
		printf("%-32s, result : %s\n", info[i].name, (val & (1U << info[i].bit_pos)) ? "failed" : "pass");
	}
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
int32_t hi_do_print_ddr_training(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
int32_t hi_do_print_ddr_training(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	if (argc > DDR_TRAINING_CMD_MAX_ARGC)
		return CMD_RET_USAGE;

	hi_print_ddr_training();
	return CMD_RET_SUCCESS;
}

U_BOOT_CMD(
	print_ddr_training, DDR_TRAINING_CMD_MAX_ARGC, DDR_TRAINING_CMD_REPEATABLE, hi_do_print_ddr_training,
	"ddr sub system",
	"--- print ddr training results\n"
);
