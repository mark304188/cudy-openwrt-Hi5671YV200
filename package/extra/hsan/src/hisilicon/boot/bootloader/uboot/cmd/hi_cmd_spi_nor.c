/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2020. All rights reserved.
 * Description: spi nor flash cmd
 * Author: hsan
 * Create: 2013-2-19
 * History: 2020-1-12 hsan code restyle
 */

#include <common.h>
#include <command.h>
#include <spi_flash.h>
#include <dm.h>
#include <dm/device-internal.h>
#include <hi_spi_nor.h>
#include <hi_types.h>
#include <hi_comdef.h>

#define HI_DEFAULT_DUMP_1K 0x400
static struct udevice *currdev = NULL;

#define HI_SPI_NOR_READ_ARGC 3
#define HI_SPI_NOR_READ_ARGV_ADDR 1
#define HI_SPI_NOR_READ_ARGV_OFFSET 2
#define HI_SPI_NOR_READ_ARGV_LEN 3

static int32_t hi_cmd_spi_nor_read(int32_t argc, char * const argv[])
{
	uintptr_t addr;
	uint32_t offset;
	uint32_t len;
	int32_t ret;

	if (argc < HI_SPI_NOR_READ_ARGC)
		return CMD_RET_USAGE;

	ret = uclass_get_device(UCLASS_SPI_FLASH, 0, &currdev);
	if (ret) {
		printf("Can't get the sfc device: %s\n", "sfc0");
		return CMD_RET_FAILURE;
	}
	struct dm_spi_flash_ops *ops = sf_get_ops(currdev);

	addr = (uintptr_t)simple_strtoul(argv[HI_SPI_NOR_READ_ARGV_ADDR], NULL, 0x10);
	offset = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_READ_ARGV_OFFSET], NULL, 0x10);
	len = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_READ_ARGV_LEN], NULL, 0x10);

	if (ops->read)
	ret = ops->read(currdev, offset, len, (char *)(uintptr_t)addr);
	return ret;
}

#define HI_SPI_NOR_ERASE_ARGC 2
#define HI_SPI_NOR_ERASE_ARGV_OFFSET 1
#define HI_SPI_NOR_ERASE_ARGV_LEN 2

static int32_t hi_cmd_spi_nor_erase(int32_t argc, char * const argv[])
{
	uint32_t offset;
	uint32_t len;
	int32_t ret;

	if (argc < HI_SPI_NOR_ERASE_ARGC)
		return CMD_RET_USAGE;

	ret = uclass_get_device(UCLASS_SPI_FLASH, 0, &currdev);
	if (ret) {
		printf("Can't get the sfc device: %s\n", "sfc0");
		return CMD_RET_FAILURE;
	}

	struct dm_spi_flash_ops *ops = sf_get_ops(currdev);

	offset = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_ERASE_ARGV_OFFSET], NULL, 0X10);
	len = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_ERASE_ARGV_LEN], NULL, 0X10);

	if (ops->erase)
		ret = ops->erase(currdev, offset, len);

	return ret;
}

#define HI_SPI_NOR_WRITE_ARGC 3
#define HI_SPI_NOR_WRITE_ARGV_ADDR 1
#define HI_SPI_NOR_WRITE_ARGV_OFFSET 2
#define HI_SPI_NOR_WRITE_ARGV_LEN 3

static int32_t hi_cmd_spi_nor_write(int32_t argc, char * const argv[])
{
	uintptr_t addr;
	uint32_t offset;
	uint32_t len;
	int32_t ret;

	if (argc < HI_SPI_NOR_WRITE_ARGC)
		return CMD_RET_USAGE;

	ret = uclass_get_device(UCLASS_SPI_FLASH, 0, &currdev);
	if (ret) {
		printf("Can't get the sfc device: %s\n", "sfc0");
		return CMD_RET_FAILURE;
	}

	struct dm_spi_flash_ops *ops = sf_get_ops(currdev);

	addr = (uintptr_t)simple_strtoul(argv[HI_SPI_NOR_WRITE_ARGV_ADDR], NULL, 0x10);
	offset = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_WRITE_ARGV_OFFSET], NULL, 0x10);
	len = (uint32_t)simple_strtoul(argv[HI_SPI_NOR_WRITE_ARGV_LEN], NULL, 0x10);

	if (ops->write)
	ret = ops->write(currdev, offset, len, (char *)(uintptr_t)addr);
	return ret;
}

#define HI_SPI_CMD_ARGC_MAX 5
#define HI_SPI_CMD_ARGC_MIN 2
#define HI_SPI_CMD_ARGV_ACTION 1

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static int32_t hi_cmd_spi_nor(struct cmd_tbl *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#else
static int32_t hi_cmd_spi_nor(cmd_tbl_t *cmdtp, int32_t flag, int32_t argc, char * const argv[])
#endif
{
	const char *cmd;
	int32_t ret;
	int32_t argument_count = argc;
	char *const *argument_vector = argv;

	if (argument_count < HI_SPI_CMD_ARGC_MIN)
		goto usage;

	cmd = argument_vector[HI_SPI_CMD_ARGV_ACTION];
	--argument_count;
	++argument_vector;

	if (strcmp(cmd, "read") == 0)
		ret = hi_cmd_spi_nor_read(argument_count, argument_vector);
	else if (strcmp(cmd, "write") == 0)
		ret = hi_cmd_spi_nor_write(argument_count, argument_vector);
	else if (strcmp(cmd, "erase") == 0)
		ret = hi_cmd_spi_nor_erase(argument_count, argument_vector);
	else
		ret = CMD_RET_FAILURE;

	if (ret != -1)
		return ret;

usage:
	return CMD_RET_USAGE;
}

#define SF_TEST_HELP "\nsf test offset len		" \
		"- run a very basic destructive test"

U_BOOT_CMD(
	sfc, HI_SPI_CMD_ARGC_MAX, 1, hi_cmd_spi_nor,
	"sfc sub-system",
	"read - addr off|partition size\n"
	"sfc write - addr off|partition size\n"
	"    read/write 'size' bytes starting at offset 'off'\n"
	"    to/from memory address 'addr'.\n"
	"sfc erase offset|partition [+]len - erase 'size' bytes from\n"
	"    offset 'off' (entire device if not specified)\n"
	SF_TEST_HELP
);
