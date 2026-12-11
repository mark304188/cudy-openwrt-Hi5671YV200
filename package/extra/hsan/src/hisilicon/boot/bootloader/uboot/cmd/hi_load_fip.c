/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: load fip file
 * Author: hsan
 * Create: 2021-12-11
 * History:
 */

#include <common.h>
#include <asm/setup.h>
#include <asm/io.h>
#include <asm/bootm.h>
#include <cpu_func.h>
#include <dm/root.h>
#include <tee/optee.h>
#include <u-boot/crc.h>
#include <image.h>
#include <mapmem.h>
#include <bootm.h>
#include <wdt.h>
#include <watchdog.h>
#include <hi_comdef.h>
#include <linux/libfdt.h>
#include <linux/string.h>
#include <linux/errno.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device.h>
#include <dm.h>
#include <asm/cache.h>
#endif
#include <securec.h>
#include <hi_register.h>
#include <hi_errno.h>
#include <hi_types.h>
#include <hi_arm.h>
#include <hi_arm32_help.h>
#include <hi_fdt_overlay.h>
#if !defined(UBOOT_UNSECBOOT)
#include <hi_secboot.h>
#endif
#include "hi_load_fip.h"
#if defined(CONFIG_CHIP_QISHAN)
#include "hi_board_res_cfg.h"
#endif

DECLARE_GLOBAL_DATA_PTR;

#define SECURE 0x0
#define NON_SECURE 0x1

#define EP_EE_MASK 0x2
#define EP_EE_LITTLE 0x0
#define EP_EE_BIG 0x2

/* CPSR/SPSR ²»Í¬¿ØÖÆÎ»¶¨Òå */
#define DAIF_FIQ_BIT (1 << 0)
#define DAIF_IRQ_BIT (1 << 1)
#define DAIF_ABT_BIT (1 << 2)
#define DAIF_DBG_BIT (1 << 3)
#define SPSR_DAIF_SHIFT 6
#define SPSR_DAIF_MASK  0xf

#define SPSR_AIF_SHIFT 6
#define SPSR_AIF_MASK  0x7

#define SPSR_E_SHIFT  9
#define SPSR_E_MASK   0x1
#define SPSR_E_LITTLE 0x0
#define SPSR_E_BIG    0x1

#define SPSR_T_SHIFT 5
#define SPSR_T_MASK  0x1
#define SPSR_T_ARM   0x0
#define SPSR_T_THUMB 0x1

#define MODE_SP_SHIFT 0x0
#define MODE_SP_MASK  0x1
#define MODE_SP_EL0   0x0
#define MODE_SP_ELX   0x1

#define MODE_RW_SHIFT 0x4
#define MODE_RW_MASK  0x1
#define MODE_RW_64    0x0
#define MODE_RW_32    0x1

#define MODE_EL_SHIFT 0x2
#define MODE_EL_MASK  0x3
#define MODE_EL3      0x3
#define MODE_EL2      0x2
#define MODE_EL1      0x1
#define MODE_EL0      0x0

#define MODE32_SHIFT 0
#define MODE32_MASK  0xf
#define MODE32_SVC   0x3

#define DISABLE_ALL_EXCEPTIONS \
	(DAIF_FIQ_BIT | DAIF_IRQ_BIT | DAIF_ABT_BIT | DAIF_DBG_BIT)

#define PARAM_EP_SECURITY_MASK 0x1

static inline uint32_t spsr_64(uint32_t el, uint32_t sp, uint32_t daif)
{
	return ((MODE_RW_64 << MODE_RW_SHIFT) | ((el & MODE_EL_MASK) << MODE_EL_SHIFT) |
		((sp & MODE_SP_MASK) << MODE_SP_SHIFT) | ((daif & SPSR_DAIF_MASK) << SPSR_DAIF_SHIFT));
}

static inline uint32_t spsr_mode32(uint32_t mode, uint32_t isa, uint32_t endian, uint32_t aif)
{
	return ((MODE_RW_32 << MODE_RW_SHIFT) | ((mode & MODE32_MASK) << MODE32_SHIFT) |
		((isa & SPSR_T_MASK) << SPSR_T_SHIFT) | ((endian & SPSR_E_MASK) << SPSR_E_SHIFT) |
		((aif & SPSR_AIF_MASK) << SPSR_AIF_SHIFT));
}
#define HI_UUID_TIME_LOW_LEN      4
#define HI_UUID_TIME_MID_LEN      2
#define HI_UUID_TIME_HI_AND_VERSION_LEN      2
#define HI_UUID_NODE_LEN      6

#define HI_BL31_HASH_LEN         8
#define HI_ATF_CHECK_REG_COUNT 8

#define HI_MAGIC_NUM_OPTEE 0x4554504f
#define HI_MAGIC_NUM_ATF 0xAA640001
#define HI_MAGIC_NUM_KERNEL 0x56190527

#define HI_MS_PER_SECOND 1000

#define UUID_TRUSTED_BOOT_FIRMWARE_BL2 \
	{{ 0x5f, 0xf9, 0xec, 0x0b }, { 0x4d, 0x22 }, { 0x3e, 0x4d }, 0xa5, 0x44, { 0xc3, 0x9d, 0x81, 0xc7, 0x3f, 0x0a }}
#define UUID_SCP_FIRMWARE_SCP_BL2 \
	{{ 0x97,  0x66, 0xfd, 0x3d }, { 0x89, 0xbe }, { 0xe8, 0x49 }, 0xae, 0x5d, { 0x78, 0xa1, 0x40, 0x60, 0x82, 0x13 }}
#define UUID_EL3_RUNTIME_FIRMWARE_BL31 \
	{{ 0x47,  0xd4, 0x08, 0x6d }, { 0x4c, 0xfe }, { 0x98, 0x46 }, 0x9b, 0x95, { 0x29, 0x50, 0xcb, 0xbd, 0x5a, 0x00 }}
#define UUID_SECURE_PAYLOAD_BL32 \
	{{ 0x05,  0xd0, 0xe1, 0x89 }, { 0x53, 0xdc }, { 0x13, 0x47 }, 0x8d, 0x2b, { 0x50, 0x0a, 0x4b, 0x7a, 0x3e, 0x38 }}
#define UUID_NON_TRUSTED_FIRMWARE_BL33 \
	{{ 0xd6,  0xd0, 0xee, 0xa7 }, { 0xfc, 0xea }, { 0xd5, 0x4b }, 0x97, 0x82, { 0x99, 0x34, 0xf2, 0x34, 0xb6, 0xe4 }}

#define HI_FIP_MAX_FILES 10

#if defined(CONFIG_CHIP_XILING) || \
	defined(CONFIG_CHIP_LUOFU) || defined(CONFIG_CHIP_TIANGONG2) || \
	defined(CONFIG_CHIP_EMEI) || defined(CONFIG_CHIP_TIANGONG1) || \
	defined(CONFIG_CHIP_TIANGONG0) || defined(CONFIG_CHIP_TIANHE)
#define HI_BL31_BASE      0x8E400000
#define HI_BL31_SIZE      (0x100000 - 0x1000)
#elif defined(CONFIG_CHIP_QISHAN)
#define HI_BL31_BASE       HI_ATF_OCRAM_START_ADDR
#define HI_BL31_SIZE       HI_ATF_OCRAM_SIZE
#endif

#define HI_BL31_PC_ADDR   HI_BL31_BASE
#define HI_BL31_PARA_ADDR (HI_BL31_BASE + HI_BL31_SIZE)

#define HI_BL31_PARA_OFFSET 0x400
#define HI_BL32_EP_OFFSET 0x800
#define HI_BL33_EP_OFFSET 0xc00

#define HI_FLAG_FILENAME (1 << 0)

#define HI_BOOT_PARA_TAIL_ADDR      0x100

#define HI_ATF_CHECK_REG_BASE       0x25a10000
#define HI_PERIPHCTRL11             0x68
#define HI_PERIPHCTRL12             0x6c
#define HI_HASH_REG                 0x100
#define HI_HASH_REG_OFFSET          0x4

#define HI_FIP_BOOT_TIME            30

#define HI_SOFTRESET_BOOTREG_A 0x10
#define HI_SOFTRESET_BOOTREG_B 0x11
#define HI_SOFTRESET_BOOTREG_MASK 0xFF

struct hi_uuid_s {
	uint8_t time_low[HI_UUID_TIME_LOW_LEN];
	uint8_t time_mid[HI_UUID_TIME_MID_LEN];
	uint8_t time_hi_and_version[HI_UUID_TIME_HI_AND_VERSION_LEN];
	uint8_t clock_seq_hi_and_reserved;
	uint8_t clock_seq_low;
	uint8_t node[HI_UUID_NODE_LEN];
};

struct hi_toc_entry_s {
	char *name;
	struct hi_uuid_s uuid;
	char *cmdline_name;
};

struct hi_file_info_s {
	struct hi_uuid_s name_uuid;
	const char *filename;
	uint32_t size;
	void *image_buffer;
	struct hi_toc_entry_s *entry;
};

struct hi_fip_file_list_header_s {
	uint32_t name;
	uint32_t serial_number;
	uint64_t flags;
};

struct hi_fip_file_list_entry_s {
	struct hi_uuid_s uuid;
	uint64_t offset_address;
	uint64_t size;
	uint64_t flags;
};

struct hi_aapcs64_params_s {
	uint64_t arg0;
	uint64_t arg1;
	uint64_t arg2;
	uint64_t arg3;
	uint64_t arg4;
	uint64_t arg5;
	uint64_t arg6;
	uint64_t arg7;
};

struct hi_param_header_s {
	uint8_t type;
	uint8_t version;
	uint16_t size;
	uint32_t attr;
};

struct hi_entry_point_info_s {
	struct hi_param_header_s h;
	uint64_t pc;
	uint32_t spsr;
	struct hi_aapcs64_params_s args;
};

struct hi_bl31_params_s {
	struct hi_param_header_s h;
	uint64_t bl31_image_info;
	struct hi_entry_point_info_s *bl32_ep_info;
	uint64_t bl32_image_info;
	struct hi_entry_point_info_s *bl33_ep_info;
	uint64_t bl33_image_info;
};

struct hi_optee_header_s {
	uint32_t magic;
	uint8_t version;
	uint8_t arch;
	int16_t flags;
	uint32_t size;
	uint32_t load_addr_hi;
	uint32_t load_addr_lo;
	uint32_t mem_usage;
	uint32_t paged_size;
};

struct hi_bl31_check_info_s {
	uint32_t bl31_text_length;
	uint32_t bl31_hash[HI_BL31_HASH_LEN];
};

struct hi_file_info_s g_files[HI_FIP_MAX_FILES];
uint32_t g_file_info_count = 0;
struct hi_uuid_s g_uuid_null = {0};
struct hi_uuid_s g_uuid_bl33 = UUID_NON_TRUSTED_FIRMWARE_BL33;
struct hi_uuid_s g_uuid_bl32 = UUID_SECURE_PAYLOAD_BL32;
struct hi_uuid_s g_uuid_bl31 = UUID_EL3_RUNTIME_FIRMWARE_BL31;

static struct hi_toc_entry_s g_file_entry_lookup_list[] = {
	{
		.name = "Trusted Boot Firmware BL2",
		.uuid = UUID_TRUSTED_BOOT_FIRMWARE_BL2,
		.cmdline_name = "tb-fw"
	},
	{
		.name = "EL3 Runtime Firmware BL31",
		.uuid = UUID_EL3_RUNTIME_FIRMWARE_BL31,
		.cmdline_name = "soc-fw"
	},
	{
		.name = "Secure Payload BL32 (Trusted OS)",
		.uuid = UUID_SECURE_PAYLOAD_BL32,
		.cmdline_name = "tos-fw"
	},
	{
		.name = "Non-Trusted Firmware BL33",
		.uuid = UUID_NON_TRUSTED_FIRMWARE_BL33,
		.cmdline_name = "nt-fw"
	},
	{
		.name = NULL,
		.uuid = {},
		.cmdline_name = NULL
	}
};

static struct optee_header tee_image;
static void *tee_load = NULL;
static struct tag *params = NULL;

static uintptr_t hi_get_dt_base(void)
{
	struct image_header *hdr = (struct image_header *)g_files[g_file_info_count - 1].image_buffer;

	return (uintptr_t)(image_get_ep(hdr) + image_get_data_size(hdr));
}

static inline int32_t hi_compare_uuid(const struct hi_uuid_s *uuid1, const struct hi_uuid_s *uuid2)
{
	return memcmp((void*)uuid1, (void*)uuid2, sizeof(*uuid1));
}

static struct hi_toc_entry_s *get_entry_lookup_from_uuid(const struct hi_uuid_s *uuid)
{
	uint32_t lookup_index = 0;

	while (g_file_entry_lookup_list[lookup_index].cmdline_name != NULL) {
		if (hi_compare_uuid(&g_file_entry_lookup_list[lookup_index].uuid, uuid) == 0)
			return &g_file_entry_lookup_list[lookup_index];
		lookup_index++;
	}
	return NULL;
}

static void hi_dump_file_list(int8_t *fip_buffer)
{
	uint32_t index;
	uint32_t image_offset;
	uint32_t image_size;

	pr_info("Firmware Image Package ToC:\n");
	pr_info("---------------------------\n");
	for (index = 0; index < g_file_info_count; index++) {
		if (g_files[index].entry)
			pr_info("- %s: ", g_files[index].entry->name);
		else
			pr_err("- Unknown entry: ");

		image_size = g_files[index].size;
		image_offset = (uint32_t)((uintptr_t)g_files[index].image_buffer - (uintptr_t)fip_buffer);
		pr_info("offset=0x%X, size=0x%X\n", image_offset, image_size);
		if (g_files[index].filename)
			pr_info("  file: '%s'\n", g_files[index].filename);
	}
	pr_info("---------------------------\n");
}

static int32_t hi_store_fip_info(int8_t *fip_buffer, struct hi_fip_file_list_entry_s *file_list_entry)
{
	struct hi_file_info_s *file_info_entry = NULL;
	int32_t cnt = 0;
	int32_t ret = -EINVAL;
#if defined(CONFIG_CHIP_QISHAN)
	struct hi_bl31_check_info_s *bl31_check_info = NULL;
	uint32_t i;
#endif

	while (cnt < HI_FIP_MAX_FILES) {
		if (hi_compare_uuid(&file_list_entry->uuid, &g_uuid_null) == 0) {
			pr_info("\r\nhi_uuid_compare: entry num is %d \r\n", cnt);
			ret = HI_RET_SUCC;
			break;
		}

		file_info_entry = &g_files[g_file_info_count++];
		(void)memset_s(file_info_entry, sizeof(*file_info_entry), 0, sizeof(*file_info_entry));

		ret = memcpy_s((void*)&file_info_entry->name_uuid, sizeof(file_list_entry->uuid),
			(void*)&file_list_entry->uuid, sizeof(file_list_entry->uuid));
		if (ret != EOK)
			return ret;
		else
			ret = HI_RET_SUCC;

#if defined(CONFIG_CHIP_TIANGONG2) || defined(CONFIG_CHIP_TIANGONG0) || defined(CONFIG_CHIP_TIANHE)
		file_info_entry->image_buffer = fip_buffer + file_list_entry->offset_address;
		file_info_entry->size = (uint32_t)file_list_entry->size;
#elif defined(CONFIG_CHIP_QISHAN)
		if (hi_compare_uuid(&file_info_entry->name_uuid, &g_uuid_bl31) == 0) {
			bl31_check_info = (struct hi_bl31_check_info_s *)(fip_buffer + file_list_entry->offset_address);
			file_info_entry->image_buffer = fip_buffer + file_list_entry->offset_address +
				sizeof(struct hi_bl31_check_info_s);
			file_info_entry->size = file_list_entry->size - sizeof(struct hi_bl31_check_info_s);
			hi_reg_write((HI_ATF_CHECK_REG_BASE + HI_PERIPHCTRL11), HI_BL31_BASE);
			hi_reg_write((HI_ATF_CHECK_REG_BASE + HI_PERIPHCTRL12), bl31_check_info->bl31_text_length);
			for (i = 0; i < HI_ATF_CHECK_REG_COUNT; i++) {
				hi_reg_write((HI_ATF_CHECK_REG_BASE + HI_HASH_REG + i * HI_HASH_REG_OFFSET),
					bl31_check_info->bl31_hash[i]);
			}
		} else {
			file_info_entry->image_buffer = fip_buffer + file_list_entry->offset_address;
			file_info_entry->size = file_list_entry->size;
		}
#endif
		file_info_entry->entry = get_entry_lookup_from_uuid(&file_list_entry->uuid);
		file_list_entry++;
		cnt++;
	}

	return ret;
}

static void hi_get_file_info(struct hi_file_info_s **bl31_info, \
	struct hi_file_info_s **bl32_info, struct hi_file_info_s **bl33_info)
{
	uint32_t index;

	for (index = 0; index < g_file_info_count; index++) {
		if (!g_files[index].entry) {
			pr_err("- Invalid entry: ");
			continue;
		}
		if (hi_compare_uuid(&g_files[index].name_uuid, &g_uuid_bl31) == 0)
			*bl31_info = &g_files[index];

		if (hi_compare_uuid(&g_files[index].name_uuid, &g_uuid_bl32) == 0)
			*bl32_info = &g_files[index];

		if (hi_compare_uuid(&g_files[index].name_uuid, &g_uuid_bl33) == 0)
			*bl33_info = &g_files[index];
	}

	return ;
}

static int32_t hi_parse_fip(int8_t *fip_buffer, struct hi_file_info_s **bl31_info, \
	struct hi_file_info_s **bl32_info, struct hi_file_info_s **bl33_info)
{
	struct hi_fip_file_list_header_s *file_list_header = NULL;
	struct hi_fip_file_list_entry_s *file_list_entry = NULL;
	int32_t ret = -EINVAL;

	if (fip_buffer == NULL) {
		pr_err("ERROR: Invalid fip buffer addr.\n");
		return -EINVAL;
	}

	file_list_header = (struct hi_fip_file_list_header_s *)fip_buffer;
	file_list_entry = (struct hi_fip_file_list_entry_s *)(file_list_header + 1);
	ret = hi_store_fip_info(fip_buffer, file_list_entry);
	if (ret != HI_RET_SUCC) {
		pr_err("ERROR: Given FIP does not have an end ToC entry.\n");
		return -EINVAL;
	}

	*bl31_info = NULL;
	*bl32_info = NULL;
	*bl33_info = NULL;
	hi_get_file_info(bl31_info, bl32_info, bl33_info);
	hi_dump_file_list(fip_buffer);
	return ret;
}

static int32_t hi_load_bl31(struct hi_file_info_s *bl31_info, const struct hi_file_info_s *bl32_info,
	struct hi_bl31_params_s *bl31_p)
{
	int32_t ret;

	(void)memset_s((void*)bl31_p, sizeof(*bl31_p), 0, sizeof(*bl31_p));

	if (bl31_info == NULL)
		return -EINVAL;

	bl31_p->bl32_ep_info = (struct hi_entry_point_info_s *)(uintptr_t)(HI_BL31_PARA_ADDR + HI_BL32_EP_OFFSET);
	if (bl32_info == NULL)
		bl31_p->bl32_ep_info->pc = 0;

	bl31_p->bl33_ep_info = (struct hi_entry_point_info_s *)(uintptr_t)(HI_BL31_PARA_ADDR + HI_BL33_EP_OFFSET);

	pr_info("bl31_pc: %x, bl31_img_size: %u\n", HI_BL31_PC_ADDR, bl31_info->size);
	ret = memmove_s((void *)HI_BL31_PC_ADDR, bl31_info->size, (void *)bl31_info->image_buffer, bl31_info->size);
	if (ret != EOK)
		return ret;

	return HI_RET_SUCC;
}

static int32_t hi_prepare_bl32_ep(struct hi_file_info_s *bl32_info, struct hi_entry_point_info_s *bl32_ep)
{
	struct hi_optee_header_s *header = bl32_info->image_buffer;

	if (header->magic != HI_MAGIC_NUM_OPTEE)
		return -EINVAL;

	/*
	* The args definition is different when the ATF is not supported.
	*
	* bl32_ep->pc		: BL32 execution image
	* bl32_ep->args.arg0	: OPTEE runtime arch
	* bl32_ep->args.arg1	: Pageable part address, used with CFG_WITH_PAGER is defined in optee_os
	* bl32_ep->args.arg2	: Paged image size
	* bl32_ep->args.arg3	: Device Tree data physical address.
	*
	*/

	bl32_ep->pc = ((uint64_t)header->load_addr_hi << 0x20) | header->load_addr_lo;
	if (bl32_ep->pc > (UINT32_MAX - bl32_info->size))
		return -EINVAL;

	if (header->arch == 0) {
		bl32_ep->args.arg0 = MODE_RW_32;
	} else {
		bl32_ep->args.arg0 = MODE_RW_64;
	}

	bl32_ep->args.arg3 = hi_get_dt_base();
	return HI_RET_SUCC;
}

static int32_t hi_load_bl32(struct hi_file_info_s *bl32_info, struct hi_entry_point_info_s *bl32_ep)
{
	int32_t ret;

	if (bl32_info == NULL)
		return HI_RET_SUCC;

	(void)memset_s((void*)bl32_ep, sizeof(*bl32_ep), 0, sizeof(*bl32_ep));
	ret = hi_prepare_bl32_ep(bl32_info, bl32_ep);
	if (ret)
		return ret;

	/*
	* Update "pc" value which should comes from pager image. After the
	* header image is parsed in hi_prepare_bl32_ep(), it will be unuseful, and the actual
	* execution image after BL31 is pager image.
	*/

	pr_info("bl32_pc: %llx, bl32_img_size: %u\n", bl32_ep->pc, bl32_info->size);
	ret = memmove_s((void *)(uintptr_t)bl32_ep->pc, bl32_info->size, (void *)bl32_info->image_buffer +
		sizeof(struct hi_optee_header_s), bl32_info->size);
	if (ret != EOK)
		return ret;

	return HI_RET_SUCC;
}

static int32_t hi_prepare_bl33_ep(struct hi_file_info_s *bl33_info, struct hi_entry_point_info_s *bl33_ep)
{
	struct image_header *hdr = (struct image_header *)(bl33_info->image_buffer);
	const char *fdt = (const char *)(uintptr_t)(image_get_data(hdr) + image_get_data_size(hdr));

	if (fdt_check_header(fdt)) {
		pr_err("Invalid FDT\n");
		return -1;
	}

	if (image_check_arch(hdr, IH_ARCH_ARM)) {
		bl33_ep->pc = (uint64_t)(image_get_ep(hdr));
		bl33_ep->args.arg0 = (uint64_t)(uintptr_t)fdt;
		bl33_ep->args.arg1 = (uint64_t)fdt_totalsize(fdt);
		bl33_ep->args.arg2 = image_get_data_size(hdr);
		bl33_ep->args.arg3 = (uint64_t)image_get_data(hdr);
		bl33_ep->args.arg4 = (uint64_t)(bl33_info->size - image_get_header_size());
#ifdef  CONFIG_PLAT_KERNEL_ARM64
		bl33_ep->spsr = spsr_64(MODE_EL2, MODE_SP_ELX, DISABLE_ALL_EXCEPTIONS);
#else
		bl33_ep->spsr = spsr_mode32(MODE32_SVC, SPSR_T_ARM, SPSR_E_LITTLE, DISABLE_ALL_EXCEPTIONS);
#endif
	} else {
		bl33_ep->pc = (uint64_t)image_get_data(hdr);
		bl33_ep->spsr = spsr_mode32(MODE32_SVC, 0x0, EP_EE_LITTLE, DISABLE_ALL_EXCEPTIONS);
	}

	pr_info("bl33_ep->pc=0x%llx\r\n", bl33_ep->pc);
	pr_info("bl33_ep->args.arg0=0x%llx\r\n", bl33_ep->args.arg0);
	pr_info("bl33_ep->args.arg1=0x%llx\r\n", bl33_ep->args.arg1);
	pr_info("bl33_ep->args.arg2=0x%llx\r\n", bl33_ep->args.arg2);
	pr_info("bl33_ep->args.arg3=0x%llx\r\n", bl33_ep->args.arg3);
	pr_info("bl33_ep->args.arg4=0x%llx\r\n", bl33_ep->args.arg4);
	pr_info("bl33_ep->spsr=0x%x\r\n", bl33_ep->spsr);

	return 0;
}

static int32_t hi_load_bl33(struct hi_file_info_s *bl33_info, struct hi_entry_point_info_s *bl33_ep)
{
	int32_t ret;

	if (bl33_info == NULL)
		return -EINVAL;

	(void)memset_s((void*)bl33_ep, sizeof(*bl33_ep), 0, sizeof(*bl33_ep));
	ret = hi_prepare_bl33_ep(bl33_info, bl33_ep);
	if (ret)
		return ret;

	pr_info("bl33_pc: 0x%llx, bl33_img_buf: 0x%llx, size: 0x%llx\n",
		bl33_ep->pc, bl33_ep->args.arg3, bl33_ep->args.arg4);
	ret = memmove_s((void *)(uintptr_t)bl33_ep->pc, bl33_ep->args.arg4,
		(void *)(uintptr_t)bl33_ep->args.arg3, bl33_ep->args.arg4);
	if (ret != EOK)
		return ret;

	return HI_RET_SUCC;
}

static void hi_run_atf(uintptr_t bl31_para, uintptr_t dt_base)
{
	pr_info("\nBooting fip...\n");
	local_irq_disable();
	void (*hi_fip_entry)(uintptr_t, uintptr_t);
	hi_fip_entry = (void *)HI_BL31_PC_ADDR;
	isb();
	dsb();
	hi_fip_entry(bl31_para, dt_base);

	return ;
}

static enum bootfip_type hi_check_fip(int8_t *buf, int32_t bootm_flag)
{
#if !defined(UBOOT_UNSECBOOT)
	uint32_t ret;
#endif
	struct hi_fip_file_list_header_s *header = (struct hi_fip_file_list_header_s *)buf;

	if (buf == NULL) {
		pr_err("Invalid fip buffer address\n");
		return BOOTFIP_TYPE_ERR;
	}

#if !defined(UBOOT_UNSECBOOT)
	if (bootm_flag) {
		ret = hi_secboot_main((uintptr_t)buf);
		if (ret != HI_RET_SUCC) {
			printf("secboot fail [%x]\n", ret);
			return BOOTFIP_TYPE_ERR;
		}
	}
#endif

	pr_info("name:%08x, serial_number:%08x\n", header->name, header->serial_number);

	if ((header->name == HI_MAGIC_NUM_ATF) && (header->serial_number != 0))
		return BOOTFIP_FROM_ATF;
	else if ((header->name == HI_MAGIC_NUM_OPTEE) && (header->serial_number != 0))
		return BOOTFIP_FROM_TEE;
	else if ((header->name == HI_MAGIC_NUM_KERNEL) && (header->serial_number != 0))
		return BOOTFIP_FROM_KERNEL;
	return BOOTFIP_TYPE_ERR;
}

static void hi_boot_set_atag_addr(uintptr_t fdt_addr)
{
	ofnode node;
	uint32_t atag_offset;
	uintptr_t atag_addr;
	int32_t ret;

	pr_debug("switch fdt_blob from 0x%lx to 0x%lx after dto\n", (uintptr_t)gd->fdt_blob, fdt_addr);

	gd->fdt_blob = (void *)fdt_addr;
	node = ofnode_by_compatible(ofnode_null(), "hsan,flashinfo_reserved");
	if (ofnode_valid(node)) {
		ret = ofnode_read_u32(node, "atag-offset", &atag_offset);
		if (ret != 0)
			pr_err("error: atag-offset not set\n");
		atag_addr = ofnode_get_addr(node);
		if (atag_addr == FDT_ADDR_T_NONE)
			pr_err("error: no atag-addr exists");
		gd->bd->bi_boot_params = atag_addr + atag_offset;
		pr_debug("gd->bd->bi_boot_params is 0x%lx\n", atag_addr + atag_offset);
	}
}

static int32_t hi_load_fip_from_atf(int8_t *buf, int32_t bootm_flag)
{
	int32_t ret;
	struct hi_bl31_params_s *bl31_p = (struct hi_bl31_params_s*)(HI_BL31_PARA_ADDR + HI_BL31_PARA_OFFSET);
	struct hi_entry_point_info_s *bl32_ep = (struct hi_entry_point_info_s*)(HI_BL31_PARA_ADDR + HI_BL32_EP_OFFSET);
	struct hi_entry_point_info_s *bl33_ep = (struct hi_entry_point_info_s*)(HI_BL31_PARA_ADDR + HI_BL33_EP_OFFSET);
	struct hi_file_info_s *bl31_info = NULL;
	struct hi_file_info_s *bl32_info = NULL;
	struct hi_file_info_s *bl33_info = NULL;

	ret = hi_parse_fip(buf, &bl31_info, &bl32_info, &bl33_info);
	if (ret)
		return ret;

#if defined(CONFIG_CHIP_QISHAN)
	wdt_start(gd->watchdog_dev, HI_FIP_BOOT_TIME * HI_MS_PER_SECOND, 0);
#endif

	ret = hi_load_bl31(bl31_info, bl32_info, bl31_p);
	if (ret)
		return ret;
	ret = hi_load_bl32(bl32_info, bl32_ep);
	if (ret)
		return ret;
	ret = hi_load_bl33(bl33_info, bl33_ep);
	if (ret)
		return ret;

	ret = hi_boot_apply_overlay((uintptr_t)hi_get_dt_base(), (uintptr_t)(hi_get_dt_base() +
		fdt_totalsize(hi_get_dt_base())));
	if (ret) {
		pr_err("boot apply overlay fail\r\n");
		return HI_RET_FAIL;
	}

	isb();
	dsb();

	hi_boot_set_atag_addr(hi_get_dt_base());
	do_bootm_linux(BOOTM_STATE_OS_PREP, 0, NULL, &images);
	dm_remove_devices_flags(DM_REMOVE_ACTIVE_ALL);
	cleanup_before_linux();

	pr_info("\nload fip succ return\n");
	hi_run_atf((uintptr_t)bl31_p, hi_get_dt_base());

	pr_err("Fail to warm resetting...\n");
	return ret;
}

static void boot_fip_start_lmb(bootm_headers_t *image)
{
	ulong mem_start;
	phys_size_t mem_size;

	mem_start = env_get_bootm_low();
	mem_size = env_get_bootm_size();

	lmb_init_and_reserve_range(&image->lmb, (phys_addr_t)mem_start, mem_size, NULL);
}

static int boot_fip_image_start(void)
{
	(void)memset_s((void *)&images, sizeof(images), 0, sizeof(images));
	images.verify = env_get_yesno("verify");
	boot_fip_start_lmb(&images);
	images.state = BOOTM_STATE_START;

	return 0;
}

static void set_bootreg_a(uintptr_t regaddr)
{
	uint32_t reg;
	hi_reg_read(regaddr, reg);
	reg &= ~HI_SOFTRESET_BOOTREG_MASK;
	reg |= HI_SOFTRESET_BOOTREG_A;
	hi_reg_write(regaddr, reg);
}

static void set_bootreg_b(uintptr_t regaddr)
{
	uint32_t reg;
	hi_reg_read(regaddr, reg);
	reg &= ~HI_SOFTRESET_BOOTREG_MASK;
	reg |= HI_SOFTRESET_BOOTREG_B;
	hi_reg_write(regaddr, reg);
}

static void non_bootreg(void)
{
	const char *bootflag;

	bootflag = env_get("bootflag");
	if (bootflag && (strcmp(bootflag, "a") == 0)) {
		env_set("bootflag", "b");
		env_save();
		bootflag = env_get("bootflag");
		pr_info("boot from kernela and update bootflag to %s\n", bootflag);
	} else {
		env_set("bootflag", "a");
		bootflag = env_get("bootflag");
		env_save();
		pr_info("boot from kernelb and update bootflag to %s\n", bootflag);
	}
}

static void change_bootreg(uintptr_t regaddr)
{
	const char *bootflag;
	uint32_t bootreg;

	hi_reg_read(regaddr, bootreg);
	bootflag = env_get("bootflag");
	if (bootflag == NULL) {
		return;
	}
	/* 0x00:hard reset; 0x10:soft reset boota; 0x11:soft reset bootb */
	pr_err("boot regval: %x\n", bootreg);

	/* in case of boot fail, change bootreg */
	if (strcmp(bootflag, "a") == 0) {
		set_bootreg_b(regaddr);
		hi_reg_read(regaddr, bootreg);
		pr_info("boot from kernela and update reg to %x\n", bootreg);
	} else {
		set_bootreg_a(regaddr);
		hi_reg_read(regaddr, bootreg);
		pr_info("boot from kernelb and update reg to %x\n", bootreg);
	}
}


static void update_bootreg(void)
{
	ofnode sysctrl_node;
	ofnode sysenv_node;
	uintptr_t sysenv_base;
	uint32_t bootreg_offset;

	sysctrl_node = ofnode_by_compatible(ofnode_null(), "hsan,sysctrl");
	sysenv_base = ofnode_get_addr(sysctrl_node);

	sysenv_node = ofnode_by_compatible(ofnode_null(), "hsan,sysenv");
	if (!ofnode_valid(sysenv_node)) {
		non_bootreg();
		pr_err("no sysenv_node exists, change bootflag only");
		return;
	}

	ofnode_read_u32(sysenv_node, "bootreg-offset", &bootreg_offset);
	pr_err("bootreg offset: %x\n", bootreg_offset);
	change_bootreg(sysenv_base + bootreg_offset);
}

static unsigned int hi_boot_parse_tee(struct optee_header *hdr)
{
	if (hdr->magic != OPTEE_MAGIC)
		return 0;

	tee_image = *hdr;
	tee_load = hdr;

	return sizeof(struct optee_header) + tee_image.init_size + tee_image.paged_size;
}

static void hi_bootm_load_tee(void)
{
	uintptr_t load_addr;
	unsigned int size, load_size;
	void *load_buf = NULL;
	void *image_buf = NULL;
	int32_t ret;

	if (tee_load == NULL)
		return;

	load_addr = ((uint64_t)tee_image.init_load_addr_hi <<
		32) | tee_image.init_load_addr_lo; /* 32 means high address */
	load_buf = map_sysmem(load_addr, 0);
	image_buf = tee_load;

	if (UINT32_MAX - tee_image.init_size < tee_image.paged_size) {
		pr_err("size exceed\n");
		return;
	}
	size = tee_image.init_size + tee_image.paged_size;
	load_size = ALIGN(size, ARCH_DMA_MINALIGN);

	ret = memmove_s(load_buf, SZ_16M, image_buf + sizeof(struct optee_header), size);
	if (ret != EOK)
		return;

	flush_cache(load_addr, load_size);
}

/*
 * Save boot arguments
 * entry r2, device tree address, (ARMv7 standard bootarg #2)
 * entry lr, non-secure entry address (ARMv7 bootarg #0)
 */
static void hi_bootm_run_tee(uintptr_t ree_entry, uintptr_t tee_entry, uintptr_t dt_entry)
{
#if defined(CONFIG_CHIP_XILING) || defined(CONFIG_CHIP_TIANGONG1)
	__asm__  __volatile__("mov lr, %0" : : "r"(ree_entry) : "cc");
	__asm__  __volatile__("mov r2, %0" : : "r"(dt_entry) : "cc");
	__asm__  __volatile__("mov pc, %0" : : "r"(tee_entry) : "cc");
#endif
}

static void hi_bootm_tee_entry(bootm_headers_t *image)
{
	uintptr_t load;
	volatile uintptr_t tee_entry, ree_entry, dt_entry;

	dm_remove_devices_flags(DM_REMOVE_ACTIVE_ALL);
	cleanup_before_linux();
	if (tee_load == NULL)
		return;

#if defined(CONFIG_CHIP_XILING)
	write_nsacr(read_nsacr() | ARMV7_NSACR_SMP);
	write_actlr(ARMV7_ACTLR_FW);
#endif
	isb();

	load = (((uint64_t)tee_image.init_load_addr_hi <<
		32) | tee_image.init_load_addr_lo); /* 32 means high address */
	tee_entry = (uintptr_t)map_sysmem(load, 0);
	ree_entry = (uintptr_t)image->os.load;
	dt_entry = (uintptr_t)image->ft_addr;

	hi_bootm_run_tee(ree_entry, tee_entry, dt_entry);
}

static image_header_t *image_get_fip_header(ulong img_addr, int verify)
{
	image_header_t *hdr = (image_header_t *)(uintptr_t)img_addr;

	if (image_check_magic(hdr) == 0) {
		pr_err("Bad Magic Number\n");
		return NULL;
	}

	image_print_contents(hdr);

	if (image_check_target_arch(hdr) == 0) {
		pr_err("Unsupported Architecture 0x%x\n", image_get_arch(hdr));
		return NULL;
	}
	return hdr;
}

static const void *boot_get_fip_image(uintptr_t addr, bootm_headers_t *image, ulong *os_data,
	ulong *os_len, enum bootfip_type boot_type)
{
	ulong img_addr;
	const void *buf;
	int32_t ret;
	image_header_t *hdr = NULL;

	img_addr = (ulong)addr;

	if (boot_type == BOOTFIP_FROM_TEE)
		img_addr += hi_boot_parse_tee((void *)(uintptr_t)img_addr);

	*os_data = *os_len = 0;
	buf = map_sysmem(img_addr, 0);

	hdr = image_get_fip_header(img_addr, image->verify);
	if (!hdr)
		return NULL;

	*os_data = image_get_data(hdr);
	*os_len = image_get_data_size(hdr);
	ret = memmove_s(&image->legacy_hdr_os_copy, sizeof(image_header_t), hdr, sizeof(image_header_t));
	if (ret != EOK)
		return NULL;

	/* save pointer to image header */
	image->legacy_hdr_os = hdr;
	image->legacy_hdr_valid = 1;

	return buf;
}
static int boot_find_fip(uintptr_t addr, enum bootfip_type boot_type)
{
	const void *os_hdr;

	os_hdr = boot_get_fip_image(addr, &images, &images.os.image_start,
		&images.os.image_len, boot_type);
	if (images.os.image_len == 0) {
		pr_err("ERROR: can't get kernel image!\n");
		return HI_RET_FAIL;
	}

	images.os.type = image_get_type(os_hdr);
	images.os.comp = image_get_comp(os_hdr);
	images.os.os = image_get_os(os_hdr);
	images.os.end = image_get_image_end(os_hdr);
	images.os.load = image_get_load(os_hdr);
	images.os.arch = image_get_arch(os_hdr);
	images.ep = image_get_ep(&images.legacy_hdr_os_copy);
	images.os.start = map_to_sysmem(os_hdr);
	images.rd_start = 0x0;
	images.rd_end = 0x0;

	return 0;
}

static int hi_boot_find_fdt(uintptr_t addr)
{
	ulong fdt_addr;
	char *fdt_blob = NULL;

	fdt_addr = images.os.image_start + images.os.image_len;
	fdt_blob = map_sysmem(fdt_addr, 0);
	if (fdt_check_header(fdt_blob)) {
		pr_err("Could not find a valid device tree\n");
		return 1;
	}
	images.ft_addr = fdt_blob;
	images.ft_len = fdt_totalsize(fdt_blob);

	return 0;
}

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static void hi_setup_start_tag(struct bd_info *bd)
#else
static void hi_setup_start_tag(bd_t *bd)
#endif
{
	params = (struct tag *)(uintptr_t)bd->bi_boot_params;
	params->hdr.tag = ATAG_CORE;
	params->hdr.size = (uint32_t)tag_size(tag_core);
	params->u.core.flags = 0;
	params->u.core.pagesize = 0;
	params->u.core.rootdev = 0;
	params = tag_next(params);
}

static void hi_setup_end_tag(void)
{
	params->hdr.tag = ATAG_NONE;
	params->hdr.size = 0;
}

static int boot_load_os(bootm_headers_t *image, enum bootfip_type boot_type)
{
	image_info_t os = image->os;
	ulong load_end;
	ulong flush_start = ALIGN_DOWN(os.load, ARCH_DMA_MINALIGN);
	bool no_overlap = false;
	void *load_buf = NULL;
	void *image_buf = NULL;
	int32_t ret;

	if (boot_type == BOOTFIP_FROM_TEE)
		hi_bootm_load_tee();

	load_buf = map_sysmem(os.load, 0);
	image_buf = map_sysmem(os.image_start, os.image_len);

	ret = memmove_s(load_buf, SZ_32M, image_buf, os.image_len + fdt_totalsize(images.ft_addr));
	if (ret != EOK)
		return BOOTM_ERR_RESET;

	load_end = os.load + os.image_len;

	flush_cache(flush_start, ALIGN(os.image_len + fdt_totalsize(images.ft_addr), ARCH_DMA_MINALIGN));
	no_overlap = (os.comp == IH_COMP_NONE && os.load == os.image_start);
	image->ft_addr = (char *)(uintptr_t)image->os.load + image->os.image_len;

	if (!no_overlap && os.load < os.end && load_end > os.start) {
		/* Check what type of image this is. */
		if (image->legacy_hdr_valid) {
			if (image_get_type(&image->legacy_hdr_os_copy) == IH_TYPE_MULTI)
				pr_info("WARNING: legacy format multi component image overwritten\n");
			return BOOTM_ERR_OVERLAP;
		} else {
			pr_err("ERROR: new format image overwritten - must RESET the board to recover\n");
			return BOOTM_ERR_RESET;
		}
	}

	lmb_reserve(&image->lmb, image->os.load, os.image_len + fdt_totalsize(images.ft_addr));

	return 0;
}

static void hi_bootm_kernel_entry(bootm_headers_t *image)
{
	unsigned long machid = gd->bd->bi_arch_number;
	char *s = NULL;
	void (*kernel_entry)(int zero, int arch, uint param);
	unsigned long r2;

	dm_remove_devices_flags(DM_REMOVE_ACTIVE_ALL);
	cleanup_before_linux();

#if defined(CONFIG_BOOT_TEE) && defined(CONFIG_CPU_V7A)
	write_nsacr(read_nsacr() | ARMV7_NSACR_SMP);
	write_actlr(ARMV7_ACTLR_FW);
	write_scr(read_scr() | ARM32_SCR_NS);
#elif defined(CONFIG_CHIP_LUOFU)
	write_actlr(ARMV7_ACTLR_FW);
#endif
	isb();

	kernel_entry = (void (*)(int, int, uint))(uintptr_t)image->ep;
	s = env_get("machid");
	if (s) {
		if (strict_strtoul(s, 0x10, &machid) < 0) {
			debug("strict_strtoul failed!\n");
			return;
		}
		pr_info("Using machid 0x%lx from environment\n", machid);
	}

	pr_info("## Transferring control to Linux ...\n");

	r2 = (unsigned long)(uintptr_t)image->ft_addr;
	kernel_entry(0, (int)machid, (uint)r2);
}

static int32_t hi_load_fip_from_tee_or_kernel(uintptr_t addr, enum bootfip_type boot_type)
{
	int32_t ret;

	boot_fip_image_start();

	ret = boot_find_fip(addr, boot_type);
	if (ret) {
		pr_err("find fip fail\r\n");
		return HI_RET_FAIL;
	}

	ret = hi_boot_find_fdt(addr);
	if (ret) {
		pr_err("find fdt fail\r\n");
		return HI_RET_FAIL;
	}

	ret = hi_boot_apply_overlay((uintptr_t)images.ft_addr, (uintptr_t)images.ft_addr + images.ft_len);
	if (ret) {
		pr_err("boot apply overlay fail\r\n");
		return HI_RET_FAIL;
	}
	hi_boot_set_atag_addr((uintptr_t)images.ft_addr);
	ret = boot_load_os(&images, boot_type);
	if (ret != 0 && ret != BOOTM_ERR_OVERLAP)
			goto err;
	else if (ret == BOOTM_ERR_OVERLAP)
			ret = 0;

	if (ret == 0) {
		hi_setup_start_tag(gd->bd);
		if (BOOTM_ENABLE_SERIAL_TAG)
			setup_serial_tag(&params);
		setup_board_tags(&params);
		hi_setup_end_tag();

		if (boot_type == BOOTFIP_FROM_TEE)
			hi_bootm_tee_entry(&images);
		else if (boot_type == BOOTFIP_FROM_KERNEL)
			hi_bootm_kernel_entry(&images);
	}

	return 0;

err:
	if (ret == BOOTM_ERR_RESET)
		pr_err("load fip image fail - must RESET the board to recover\r\n");

	return HI_RET_FAIL;
}

int32_t hi_bootm_fip(uintptr_t addr, int32_t bootm_flag)
{
	enum bootfip_type boot_type;

	update_bootreg();

	boot_type = hi_check_fip((int8_t *)addr, bootm_flag);
	if (boot_type == BOOTFIP_FROM_ATF)
		hi_load_fip_from_atf((int8_t *)addr, bootm_flag);
	else if (boot_type == BOOTFIP_FROM_TEE)
		hi_load_fip_from_tee_or_kernel(addr, boot_type);
	else if (boot_type == BOOTFIP_FROM_KERNEL)
		hi_load_fip_from_tee_or_kernel(addr, boot_type);

	pr_err("check fip fail\r\n");
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	reset_cpu();
#else
	reset_cpu(0);
#endif
	return HI_RET_FAIL;
}
