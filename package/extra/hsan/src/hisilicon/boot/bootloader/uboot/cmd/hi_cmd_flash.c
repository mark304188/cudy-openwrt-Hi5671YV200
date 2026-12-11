/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: flash cmd
 * Author: hsan
 * Create: 2021-6-23
 * History: 2021-6-23
 */

#include <common.h>
#include <command.h>
#include <console.h>
#include <malloc.h>
#include <mapmem.h>
#include <mtd.h>
#include <hi_comdef.h>
#include <hi_flash_util.h>

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_flash_write(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_flash_write(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	uint8_t *buf = NULL;
	int32_t ret;
	uint64_t start_off, len;
	uint32_t user_addr;
	char *part_name = NULL;

	if (argc < 0x5)
		return CMD_RET_USAGE;

	part_name = argv[0x1];
	if (part_name == NULL)
		return CMD_RET_FAILURE;

	user_addr = (uint32_t)simple_strtoul(argv[0x2], NULL, 16); /* 16 means hexadecimal */
	start_off = simple_strtoul(argv[0x3], NULL, 16); /* 16 means hexadecimal */
	len = simple_strtoul(argv[0x4], NULL, 16); /* 16 means hexadecimal */

	buf = map_sysmem(user_addr, 0);
	if (buf == NULL)
		return CMD_RET_FAILURE;

	pr_info("%s %llu byte(s) at offset 0x%08llx\n", "Writing", len, start_off);

	ret = hi_flash_util_write(part_name, buf, start_off, len);
	return (ret != CMD_RET_SUCCESS) ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_flash_read(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_flash_read(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	uint8_t *buf = NULL;
	int32_t ret;
	uint64_t start_off, len;
	uint32_t user_addr;
	char *part_name = NULL;

	if (argc < 0x5)
		return CMD_RET_USAGE;

	part_name = argv[0x1];
	if (part_name == NULL)
		return CMD_RET_FAILURE;

	user_addr = (uint32_t)simple_strtoul(argv[0x2], NULL, 16); /* 16 means hexadecimal */
	start_off = simple_strtoul(argv[0x3], NULL, 16); /* 16 means hexadecimal */
	len = simple_strtoul(argv[0x4], NULL, 16); /* 16 means hexadecimal */

	buf = map_sysmem(user_addr, 0);
	if (buf == NULL)
		return CMD_RET_FAILURE;

	pr_info("%s %llu byte(s) at offset 0x%08llx\n", "Reading", len, start_off);

	ret = hi_flash_util_read(part_name, buf, start_off, len);
	return (ret != CMD_RET_SUCCESS) ? CMD_RET_FAILURE : CMD_RET_SUCCESS;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_do_flash_erase(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_do_flash_erase(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	int32_t ret;
	uint64_t off, len;
	char *part_name = NULL;

	if (argc < 0x4)
		return CMD_RET_USAGE;

	part_name = argv[0x1];
	if (part_name == NULL)
		return CMD_RET_FAILURE;

	off = simple_strtoul(argv[0x2], NULL, 16); /* 16 means hexadecimal */
	len = simple_strtoul(argv[0x3], NULL, 16); /* 16 means hexadecimal */

	pr_info("Erasing %s, 0x%08llx ... 0x%08llx \n", part_name, off, off + len - 1);

	ret = hi_flash_util_erase(part_name, off, len);
	if (ret != CMD_RET_SUCCESS && ret != -EIO)
		ret = CMD_RET_FAILURE;
	else
		ret = CMD_RET_SUCCESS;
	return ret;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static struct cmd_tbl cmd_flash[] = {
#else
static cmd_tbl_t cmd_flash[] = {
#endif
	U_BOOT_CMD_MKENT(read, 5, 1, hi_do_flash_read, "", ""),
	U_BOOT_CMD_MKENT(write, 5, 0, hi_do_flash_write, "", ""),
	U_BOOT_CMD_MKENT(erase, 4, 0, hi_do_flash_erase, "", ""),
};

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int hi_do_flash_ops(struct cmd_tbl *cmdtp, int flag, int argc, char * const argv[])
#else
static int hi_do_flash_ops(cmd_tbl_t *cmdtp, int flag, int argc, char * const argv[])
#endif
{
	int argument_count = argc;
	char * const *argument_vector = argv;
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	struct cmd_tbl *cp;
#else
	cmd_tbl_t *cp;
#endif
	cp = find_cmd_tbl(argv[1], cmd_flash, ARRAY_SIZE(cmd_flash));

	argument_count--;
	argument_vector++;

	if (cp == NULL || argument_count > cp->maxargs)
		return CMD_RET_USAGE;
	if (flag == CMD_FLAG_REPEAT && !cmd_is_repeatable(cp))
		return CMD_RET_SUCCESS;

	return cp->cmd(cmdtp, flag, argument_count, argument_vector);
}

U_BOOT_CMD (
	hi_flash, 0x1d, 1, hi_do_flash_ops,
	"hi_flash sub system",
	"hi_flash erase <name> [<off> [<size>]]\n"
	"hi_flash write <name> <addr> [<off> [<size>]]\n"
	"hi_flash read <name> <addr> [<off> [<size>]]\n"
);