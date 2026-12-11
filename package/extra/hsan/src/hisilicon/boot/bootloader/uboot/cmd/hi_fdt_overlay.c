/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: fdt overlay file
 * Author: hsan
 * Create: 2023-02-27
 * History:
 */

#include <common.h>
#include <hi_fdt_overlay.h>
#include <gpio.h>
#include <fdt_support.h>
#include <env.h>
#include <dt_table.h>
#include <securec.h>
#include <hi_types.h>
#include <dt_table.h>
#include <hi_comdef.h>
#include <hi_register.h>
#include <linux/libfdt.h>

#define DTB_MAX_SIZE SZ_128K
#define DTBO_MAX_COUNT 64
#define DTBO_VENDOR_LEN 16
#define HI_PAD_DIO_ADDR_BASE 0x14940000 /* The address of emei luof xiling are the same */
#define HI_POCFG_BIT_OFFSET 6

#ifdef CONFIG_OF_LIBFDT_OVERLAY

struct overlay_match_table {
	const char *chip;
	char vendor[DTBO_VENDOR_LEN];
	bool (*match_boardid)(uint32_t id);
};

static uint32_t overlay_get_vaule_from_gpio(uint32_t *gpio, uint32_t len)
{
	uint32_t i, value;

	value = 0;
	for (i = 0; i < len; i++) {
		gpio_request(gpio[i], "");
		value |= ((uint32_t)gpio_get_value(gpio[i]) << i);
	}

	return value;
}


static uint32_t hi_gpio_get_pocfg(uint32_t gpio)
{
	uint32_t val;

	hi_reg_read(HI_PAD_DIO_ADDR_BASE + gpio * 4, val); /* The address step of each I/O is 4 */

	return !!(val & BIT(HI_POCFG_BIT_OFFSET));
}

/* overlay_get_vaule_from_pocfg can be used in emei\luofu\xiling platforms */
static uint32_t overlay_get_vaule_from_pocfg(uint32_t *gpio, uint32_t len)
{
	uint32_t i, value;

	value = 0;
	for (i = 0; i < len; i++)
		value |= ((uint32_t)hi_gpio_get_pocfg(gpio[i]) << i);

	return value;
}

__weak uint32_t hi_read_board_id(void)
{
	return 0;
}

static bool xiling_hsan_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {0x31, 0x32, 0x16, 0x17};

	return overlay_get_vaule_from_pocfg(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool xiling_vendor2_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {0x1c, 0x1d, 0x1e, 0x1f};

	return overlay_get_vaule_from_pocfg(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool emei_hsan_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {0x1c, 0x1d, 0x1e, 0x1f};

	return overlay_get_vaule_from_pocfg(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool emei_vendor1_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {0x1c, 0x1d, 0x1e, 0x1f};

	return overlay_get_vaule_from_pocfg(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool luofu_hsan_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {0xa, 0xb, 0x12, 0x13};

	return overlay_get_vaule_from_pocfg(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool tiangong0_hsan_match_boardid(uint32_t id)
{
	uint32_t gpio[] = {30, 31, 33, 44};
	return overlay_get_vaule_from_gpio(gpio, sizeof(gpio) / sizeof(gpio[0])) == id;
}

static bool tiangong1_hsan_match_boardid(uint32_t id)
{
	if (hi_read_board_id() == 0)
		return false;

	return hi_read_board_id() == id;
}

static bool tiangong2_hsan_match_boardid(uint32_t id)
{
	if (hi_read_board_id() == 0)
		return false;

	return hi_read_board_id() == id;
}

static struct overlay_match_table dtbo_match_table[] = {
	{"xiling", "hsan", xiling_hsan_match_boardid},
	{"xiling", "vendor2", xiling_vendor2_match_boardid},
	{"emei", "hsan", emei_hsan_match_boardid},
	{"emei", "vendor2", emei_hsan_match_boardid},
	{"emei", "vendor1", emei_vendor1_match_boardid},
	{"luofu", "hsan", luofu_hsan_match_boardid},
	{"tiangong0", "hsan", tiangong0_hsan_match_boardid},
	{"tiangong0", "vendor5", tiangong0_hsan_match_boardid},
	{"tiangong0", "vendor3", tiangong0_hsan_match_boardid},
	{"tiangong1", "hsan", tiangong1_hsan_match_boardid},
	{"tiangong2", "hsan", tiangong2_hsan_match_boardid},
};

static bool overlay_match(const char *chip, const char *vendor, uint32_t board_id)
{
	uint32_t i;
	uint32_t env_board_id = (uint32_t)env_get_ulong("boardid", 0, 0xffffffff);

	for (i = 0; i < sizeof(dtbo_match_table) / sizeof(dtbo_match_table[0]); i++)
		if (strstr(chip, dtbo_match_table[i].chip) &&
			strcmp(vendor, dtbo_match_table[i].vendor) == 0) {
			if (board_id == env_board_id)
				return true;
			if (env_board_id == 0xffffffff)
				return dtbo_match_table[i].match_boardid(board_id);
		}

	return false;
}

static bool overlay_match_entry(struct fdt_header *blob)
{
	uint32_t board_id;
	const char *vendor = NULL;
	const char *chip = NULL;

	if ((vendor = fdt_getprop(blob, 0, "vendor_id", NULL)) && env_get("vendorid") != NULL &&
		(strcmp(vendor, env_get("vendorid")) != 0))
		return false;

	board_id = fdtdec_get_uint(blob, 0, "board_id", 0);
	chip = fdt_getprop(blob, 0, "compatible", NULL);
	if (overlay_match(chip, vendor, board_id)) {
		pr_info("Match dtbo succ, chip = %s, boardid = %u, vendorid = %s\n",
			chip, board_id, vendor);
		return true;
	}

	if (overlay_match(chip, "hsan", board_id)) {
		pr_info("By default, the matching mode of hsan is used\n");
		pr_info("Match dtbo succ, chip = %s, boardid = %u, vendorid = %s\n",
			chip, board_id, vendor);
		return true;
	}

	return false;
}

static int32_t overlay_apply(uintptr_t fdt, struct dt_table_header *header)
{
	int32_t i, ret = -1;
	struct dt_table_entry *entry;
	struct fdt_header *blob;
	void *overlay_temp, *fdt_tmp;

	if ((overlay_temp = malloc(DTB_MAX_SIZE)) == NULL)
		return -1;

	if ((fdt_tmp = malloc(DTB_MAX_SIZE)) == NULL) {
		free(overlay_temp);
		return -1;
	}

	entry = (void *)header + sizeof(*header);
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	for (i = 0; i < fdt32_to_cpu(header->dt_entry_count); i++) {
		blob = (void *)header + fdt32_to_cpu(entry->dt_offset);
#else
	for (i = 0; i < fdt32_ld(&header->dt_entry_count); i++) {
		blob = (void *)header + fdt32_ld(&entry->dt_offset);
#endif
		if (fdt_check_header(blob) != 0 || fdt_totalsize(blob) > DTB_MAX_SIZE) {
			pr_err("Invalid dtbo\n");
			free(overlay_temp);
			free(fdt_tmp);
			return -1;
		}
		fdt_open_into(blob, overlay_temp, DTB_MAX_SIZE);
		if (overlay_match_entry(overlay_temp)) {
			fdt_open_into((void *)fdt, fdt_tmp, DTB_MAX_SIZE);
			ret = fdt_overlay_apply(fdt_tmp, overlay_temp);
			break;
		}
		entry++;
	}

	if (ret == 0) {
		fdt_pack((void *)fdt_tmp);
		if (memcpy_s((void *)fdt, DTB_MAX_SIZE, fdt_tmp, fdt_totalsize(fdt_tmp)))
			pr_err("Copy match dtb fail, use the default\n");
	} else {
		pr_info("Overlay fail, ret %d\n", ret);
	}
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	if (i == fdt32_to_cpu(header->dt_entry_count))
#else
	if (i == fdt32_ld(&header->dt_entry_count))
#endif
		pr_err("Match dtbo fail, use the default dtb\n");
	free(fdt_tmp);
	free(overlay_temp);
	return ret;
}

static int32_t overlay_check_header(struct dt_table_header *header)
{
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	if (fdt32_to_cpu(header->magic) != DT_TABLE_MAGIC)
		return -1;

	if (fdt32_to_cpu(header->total_size) > DTB_MAX_SIZE * DTBO_MAX_COUNT)
		return -1;

	if (fdt32_to_cpu(header->dt_entry_count) > DTBO_MAX_COUNT)
		return -1;

	if (fdt32_to_cpu(header->header_size) != sizeof(struct dt_table_header))
		return -1;

	if (fdt32_to_cpu(header->dt_entry_size) != sizeof(struct dt_table_entry))
		return -1;

	if (fdt32_to_cpu(header->dt_entries_offset) != sizeof(struct dt_table_header))
		return -1;
#else
	if (fdt32_ld(&header->magic) != DT_TABLE_MAGIC)
		return -1;

	if (fdt32_ld(&header->total_size) > DTB_MAX_SIZE * DTBO_MAX_COUNT)
		return -1;

	if (fdt32_ld(&header->dt_entry_count) > DTBO_MAX_COUNT)
		return -1;

	if (fdt32_ld(&header->header_size) != sizeof(struct dt_table_header))
		return -1;

	if (fdt32_ld(&header->dt_entry_size) != sizeof(struct dt_table_entry))
		return -1;

	if (fdt32_ld(&header->dt_entries_offset) != sizeof(struct dt_table_header))
		return -1;
#endif
	return 0;
}

int32_t hi_boot_apply_overlay(uintptr_t fdt, uintptr_t fdto)
{
	if (overlay_check_header((void *)fdto)) {
		pr_err("No valid overlay\n");
		return -1;
	}

	if (overlay_apply(fdt, (void *)fdto))
		return -1;

	return 0;
}
#else
int32_t hi_boot_apply_overlay(uintptr_t fdt, uintptr_t fdto)
{
	return 0;
}
#endif
