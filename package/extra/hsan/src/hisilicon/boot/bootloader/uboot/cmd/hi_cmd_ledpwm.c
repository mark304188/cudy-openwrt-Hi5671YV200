/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: ledpwm cmd
 * Author: hsan
 * Create: 2024-12-13
 * History: 2024-12-13
 */
 #include <common.h>
#include <hi_comdef.h>
#include <command.h>
#include <hi_ledpwm.h>
#include <securec.h>

#define READ_MODE_ARGC 3
#define WRITE_MODE_ARGC 4
#define MAX_ARGC 5
#define DECIMAL_BASE 10

static char *get_mode_name(enum ledpwm_mode ledpwm_mode)
{
	char *mode_name = NULL;
	switch (ledpwm_mode) {
	case LOOP_MODE:
		mode_name = LOOP_MODE_NAME;
		break;
	case HOLD_LOW_MODE:
		mode_name = HOLD_LOW_MODE_NAME;
		break;
	case HOLD_HIGH_MODE:
		mode_name = HOLD_HIGH_MODE_NAME;
		break;
	default:
		mode_name = UNKNOWN_NAME;
		break;
	}
	return mode_name;
}

static char *get_polarity_name(enum ledpwm_polarity ledpwm_polarity)
{
	char *polarity_name = NULL;
	switch (ledpwm_polarity) {
	case LEDPWM_POLARITY_NORMAL:
		polarity_name = NORMAL_POLARITY_NAME;
		break;
	case LEDPWM_POLARITY_INVERSED:
		polarity_name = INVERSED_POLARITY_NAME;
		break;
	default:
		polarity_name = UNKNOWN_NAME;
		break;
	}
	return polarity_name;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_enable(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_enable(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	struct ledpwm_device *ledpwm_device;
	uint32_t chip_id, channel_id, value;

	if (argc != WRITE_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, DECIMAL_BASE);
	channel_id = simple_strtoul(argv[0x2], NULL, DECIMAL_BASE);
	value = simple_strtoul(argv[0x3], NULL, DECIMAL_BASE);

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	return value == LEDPWM_ENABLE ? ledpwm_enable(ledpwm_device) : ledpwm_disable(ledpwm_device);
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_mode(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_mode(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	struct ledpwm_device *ledpwm_device;
	struct ledpwm_state ledpwm_state;
	uint32_t chip_id, channel_id;
	char *value = NULL;
	enum ledpwm_mode mode;

	if (argc != WRITE_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, DECIMAL_BASE);
	channel_id = simple_strtoul(argv[0x2], NULL, DECIMAL_BASE);
	value = argv[0x3];
	if (strcmp(value, LOOP_MODE_NAME) == 0)
		mode = LOOP_MODE;
	else if (strcmp(value, HOLD_LOW_MODE_NAME) == 0)
		mode = HOLD_LOW_MODE;
	else if (strcmp(value, HOLD_HIGH_MODE_NAME) == 0)
		mode = HOLD_HIGH_MODE;
	else
		return CMD_RET_USAGE;

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	ledpwm_state = ledpwm_get_state(ledpwm_device);
	ledpwm_state.mode = mode;
	return ledpwm_apply_state(ledpwm_device, &ledpwm_state);
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_polarity(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_polarity(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	struct ledpwm_device *ledpwm_device;
	int32_t chip_id, channel_id;
	enum ledpwm_polarity polarity;
	char *value = NULL;

	if (argc != WRITE_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, DECIMAL_BASE);
	channel_id = simple_strtoul(argv[0x2], NULL, DECIMAL_BASE);
	value = argv[0x3];
	if (strcmp(value, NORMAL_POLARITY_NAME) == 0)
		polarity = LEDPWM_POLARITY_NORMAL;
	else if (strcmp(value, INVERSED_POLARITY_NAME) == 0)
		polarity = LEDPWM_POLARITY_INVERSED;
	else
		return CMD_RET_USAGE;

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	return ledpwm_set_polarity(ledpwm_device, polarity);
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_stepsize(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_stepsize(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	struct ledpwm_device *ledpwm_device;
	struct ledpwm_state ledpwm_state;
	int32_t chip_id, channel_id, value;

	if (argc != WRITE_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, DECIMAL_BASE);
	channel_id = simple_strtoul(argv[0x2], NULL, DECIMAL_BASE);
	value = simple_strtoul(argv[0x3], NULL, DECIMAL_BASE);
	if (value < 1 || value > MAX_STEPSIZE) {
		pr_err("Invalid stepsize value.\n");
		return CMD_RET_USAGE;
	}

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	ledpwm_state = ledpwm_get_state(ledpwm_device);
	ledpwm_state.stepsize = value;
	return ledpwm_apply_state(ledpwm_device, &ledpwm_state);
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_steptable(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_steptable(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	struct ledpwm_device *ledpwm_device;
	struct ledpwm_state ledpwm_state;
	int32_t chip_id, channel_id, i, ret;
	char *value = NULL;
	char *start = NULL;
	uint8_t steptable[STEPTABLE_LEN];

	if (argc != WRITE_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, 0);
	channel_id = simple_strtoul(argv[0x2], NULL, 0);
	start = value = argv[0x3];

	for (i = 0; i < STEPTABLE_LEN; i++) {
		while (*start == ',')
			start++;
		steptable[i] = (uint8_t)simple_strtoul(start, (char **)&start, 0);
	}

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	ledpwm_state = ledpwm_get_state(ledpwm_device);
	ret = memcpy_s(ledpwm_state.steptable, STEPTABLE_LEN, steptable, STEPTABLE_LEN);
	if (ret != 0)
		return ret;
	return ledpwm_apply_state(ledpwm_device, &ledpwm_state);
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_ledpwm_show(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_ledpwm_show(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	uint32_t i;
	struct ledpwm_state ledpwm_state;
	struct ledpwm_device *ledpwm_device;
	uint32_t chip_id, channel_id;
	const char *mode = NULL;
	const char *polarity = NULL;

	if (argc != READ_MODE_ARGC)
		return CMD_RET_USAGE;

	chip_id = simple_strtoul(argv[0x1], NULL, DECIMAL_BASE);
	channel_id = simple_strtoul(argv[0x2], NULL, DECIMAL_BASE);

	ledpwm_device = ledpwm_get_device(chip_id, channel_id);
	ledpwm_state = ledpwm_get_state(ledpwm_device);
	mode = get_mode_name(ledpwm_state.mode);
	polarity = get_polarity_name(ledpwm_state.polarity);

	pr_info("State of ledpwm chip_%u, channel_%u: \n", chip_id, channel_id);
	pr_info("enable: %u\n", ledpwm_state.enabled);
	pr_info("mode: %s\n", mode);
	pr_info("polarity: %s\n", polarity);
	pr_info("stepsize: %u\n", ledpwm_state.stepsize);
	pr_info("steptable:");

	for (i = 0; i < STEPTABLE_LEN - 1; i++)
		pr_info("%u,", ledpwm_state.steptable[i]);
	pr_info("%u\n", ledpwm_state.steptable[i]);

	return CMD_RET_SUCCESS;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static struct cmd_tbl cmd_ledpwm[] = {
#else
static cmd_tbl_t cmd_ledpwm[] = {
#endif
	U_BOOT_CMD_MKENT(enable, WRITE_MODE_ARGC, 0, hi_do_ledpwm_enable, "", ""),
	U_BOOT_CMD_MKENT(mode, WRITE_MODE_ARGC, 0, hi_do_ledpwm_mode, "", ""),
	U_BOOT_CMD_MKENT(polarity, WRITE_MODE_ARGC, 0, hi_do_ledpwm_polarity, "", ""),
	U_BOOT_CMD_MKENT(stepsize, WRITE_MODE_ARGC, 0, hi_do_ledpwm_stepsize, "", ""),
	U_BOOT_CMD_MKENT(steptable, WRITE_MODE_ARGC, 0, hi_do_ledpwm_steptable, "", ""),
	U_BOOT_CMD_MKENT(show, READ_MODE_ARGC, 0, hi_do_ledpwm_show, "", ""),
};

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int hi_do_ledpwm_ops(struct cmd_tbl *cmdtp, int flag, int argc, char * const argv[])
#else
static int hi_do_ledpwm_ops(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
#endif
{
	int argument_count = argc;
	char * const *argument_vector = argv;
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct cmd_tbl *cp;
#else
	cmd_tbl_t *cp;
#endif
	cp = find_cmd_tbl(argv[1], cmd_ledpwm, ARRAY_SIZE(cmd_ledpwm));

	argument_count--;
	argument_vector++;

	if (cp == NULL || argument_count > cp->maxargs)
		return CMD_RET_USAGE;
	if (flag == CMD_FLAG_REPEAT && !cmd_is_repeatable(cp))
		return CMD_RET_SUCCESS;

	return cp->cmd(cmdtp, flag, argument_count, argument_vector);
}

U_BOOT_CMD(
	hi_ledpwm, MAX_ARGC, 1, hi_do_ledpwm_ops,
	"hi_ledpwm sub system",
	"hi_ledpwm enable <chip_id> <channel_id> <enable>\n"
	"    - <enable> can be '0' or '1'\n"
	"hi_ledpwm mode <chip_id> <channel_id> <mode>\n"
	"    - <mode> can be 'loop', 'hold_low' or 'hold_high'\n"
	"hi_ledpwm polarity <chip_id> <channel_id> <polarity>\n"
	"    - <polarity> can be 'normal' or 'inverse' \n"
	"hi_ledpwm stepsize <chip_id> <channel_id> <stepsize>\n"
	"    - <stepsize> can be number between 1 ~ 63 \n"
	"hi_ledpwm steptable <chip_id> <channel_id> <steptable>\n"
	"    - <steptable> should be a string contains 64 numbers (between 1 ~ 255) separated by comma(,)\n"
	"hi_ledpwm show <chip_id> <channel_id>\n"
);
