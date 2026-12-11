/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2023. All rights reserved.
 * Description: board src
 * Author: hsan
 * Create: 2021-6-30
 * History:
 */
#include <common.h>
#include <cpu_func.h>
#include <asm/io.h>
#include <asm/system.h>
#include <asm/global_data.h>
#include <asm/sections.h>
#include <asm/cache.h>
#include <env.h>
#include <env_internal.h>
#include <errno.h>
#include <securec.h>
#include <hi_register.h>
#include <hi_types.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_bit.h>
#include <hi_gic.h>
#include <hi_crg.h>
#include <hi_spi_nor.h>
#include <hi_fmc.h>
#include <hi_get_rstinfo.h>

DECLARE_GLOBAL_DATA_PTR;

#define HI_BOARD_REVISION 0x5651001
#define HI_UBOOT_RST_INFO 2
#define CLEAR_BIT 0

void enable_caches(void)
{
	if (!icache_status())
		icache_enable();
	dcache_enable();
}

void dram_bank_mmu_setup(int bank)
{
	struct bd_info *bd = gd->bd;
	int i, end;

	debug("hsan: %s: bank: %d\n", __func__, bank);
	i = bd->bi_dram[bank].start >> MMU_SECTION_SHIFT;
	end = i + (bd->bi_dram[bank].size >> MMU_SECTION_SHIFT);
	for (; i < end; i++) {
#if defined(CONFIG_SYS_ARM_CACHE_WRITETHROUGH)
	set_section_dcache(i, DCACHE_WRITETHROUGH | TTB_SECT_S_MASK);
#elif defined(CONFIG_SYS_ARM_CACHE_WRITEALLOC)
	set_section_dcache(i, DCACHE_WRITEALLOC | TTB_SECT_S_MASK);
#else
	set_section_dcache(i, DCACHE_WRITEBACK | TTB_SECT_S_MASK);
#endif
	}
}

static void hi_do_clear_remap(void)
{
	uint32_t regtmp;
	ofnode sysctrl_node;
	uintptr_t addr;

	sysctrl_node = ofnode_by_compatible(ofnode_null(), "hsan,sysctrl");
	addr = ofnode_get_addr(sysctrl_node);

	hi_reg_read(addr, regtmp);
	regtmp |= HI_BIT08_1;
	hi_reg_write(addr, regtmp);
}

int arch_cpu_init(void)
{
	return 0;
}

int board_early_init_f(void)
{
	return 0;
}

int dram_init(void)
{
	gd->ram_size = PHYS_SDRAM_1_SIZE;
	return 0;
}

static void set_fdt_addr(void)
{
	if (fdt_magic(gd->fdt_blob) != FDT_MAGIC)
		return;

	env_set_hex("fdt_addr", (ulong)gd->fdt_blob);
}

static void verify_bootflag(void)
{
	const char *bootflag;
	uint32_t *uboot_sel = (uint32_t *)UBOOT_SEL_REG;

	bootflag = env_get("bootflag");
	if (bootflag && (!strcmp(bootflag, "a") || !strcmp(bootflag, "b"))) {
		pr_info("bootflag verify succ\n");
	} else {
		env_set("bootflag", "a");
		pr_info("invalid bootflag, using default\n");
		env_save();
	}

	/* verify and restore uboot flag */
	if (*uboot_sel == UBOOTB_FLAG)
		*uboot_sel = UBOOTA_FLAG;
	else
		*uboot_sel = UBOOTB_FLAG;
}

int misc_init_r(void)
{
	env_set_hex("loadaddr", CONFIG_SYS_LOAD_ADDR);
	set_fdt_addr();
	verify_bootflag();

	return 0;
}

#ifdef CONFIG_REVISION_TAG
u32 get_board_rev(void)
{
	return HI_BOARD_REVISION;
}
#endif /* CONFIG_REVISION_TAG */

int32_t hi_iomux_init(void)
{
	uint32_t val;
	ofnode node;
	int ret;
	uintptr_t iomux_addr;
	uint32_t jtag_sel_offset;
	uint32_t jtag_sel_value;

	node = ofnode_by_compatible(ofnode_null(), "hsan,fmc");
	if (!ofnode_valid(node))
		return -ENODEV;

	if (ofnode_read_bool(node, "enable-quad-mode")) {
		hi_reg_read(0x1490010c, val); // enable spi nand hold and wp
		val |= 0xC;
		hi_reg_write(0x1490010c, val);
	}

	node = ofnode_by_compatible(ofnode_null(), "hsan,iomux");
	iomux_addr = ofnode_get_addr(node);
	ret = ofnode_read_u32(node, "iomux-jtag-sel-offset", &jtag_sel_offset);
	if (ret)
		return HI_RET_FAIL;
	ret = ofnode_read_u32(node, "iomux-jtag-sel-value", &jtag_sel_value);
	if (ret)
		return HI_RET_FAIL;

	hi_reg_write(iomux_addr + jtag_sel_offset, jtag_sel_value);

	return HI_RET_SUCC;
}

#define SC_CTRL_OFFSET 0x0
union hi_sc_ctrl {
	struct {
		uint32_t rsv0 : 8;
		uint32_t remapclear : 1;
		uint32_t remapstat : 1;
		uint32_t rsv1 : 5;
		uint32_t timeren0sel : 1;
		uint32_t timeren0ov : 1;
		uint32_t timeren1sel : 1;
		uint32_t timeren1ov : 1;
		uint32_t timeren2sel : 1;
		uint32_t timeren2ov : 1;
		uint32_t timeren3sel : 1;
		uint32_t timeren3ov : 1;
		uint32_t rsv2 : 9;
	} bits;
	uint32_t value;
};

void hi_timer_en(void)
{
	ofnode sysctrl_node;
	uintptr_t sysctrl_addr;
	union hi_sc_ctrl reg;

	sysctrl_node = ofnode_by_compatible(ofnode_null(), "hsan,sysctrl");
	sysctrl_addr = ofnode_get_addr(sysctrl_node);

	hi_reg_read(sysctrl_addr + SC_CTRL_OFFSET, reg.value);
	reg.bits.timeren0ov = 1;
	reg.bits.timeren1ov = 1;
	hi_reg_write(sysctrl_addr + SC_CTRL_OFFSET, reg.value);
}

int board_init(void)
{
	int32_t ret;

	gd->bd->bi_arch_number = CONFIG_MACH_TYPE;
	hi_initr_crg();

	ret = hi_iomux_init();
	if (ret)
		return -ENODEV;

	hi_timer_en();

	return 0;
}

#define HI_CFG_MEM_SIZE_SMP 0x40000
void hi_smp_cpu_init(void)
{
	int32_t ret;
	ret = memcpy_s((void *)CONFIG_SYS_SDRAM_BASE, HI_CFG_MEM_SIZE_SMP,
		(void *)CONFIG_SYS_TEXT_BASE, HI_CFG_MEM_SIZE_SMP);
	if (ret != EOK) {
		debug("hi_smp_cpu_init::memcpy fail!\n");
		return;
	}
}

#ifdef CONFIG_BOARD_LATE_INIT
int board_late_init(void)
{
	int ret;
	enum hi_flash_type flash_type = hi_flash_get_type();

	hi_do_clear_remap();

	hi_smp_cpu_init();

	if (flash_type == HI_FLASH_TYPE_SPI_NOR_E) {
		ret = hi_spi_nor_drv_register();
		if (ret)
			return ret;
	}
#ifdef CONFIG_UBOOT_DRIVERS_GETRSTINFO
	hi_initr_rstinfo();
#endif
	hi_gic_drv_register();

	return 0;
}
#endif

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
void reset_cpu(void)
#else
void reset_cpu(ulong addr)
#endif
{
	ofnode node;
	uintptr_t crg_addr;
	uint32_t softrst_val0;
	uint32_t softrst_val1;
#ifdef CONFIG_UBOOT_DRIVERS_GETRSTINFO
	uint32_t record_addr;
	rstinfo_reg rstinfo_value;
#endif

	node = ofnode_by_compatible(ofnode_null(), "hsan,crg");
	crg_addr = ofnode_get_addr(node);
	ofnode_read_u32(node, "softrst_val0", &softrst_val0);
	ofnode_read_u32(node, "softrst_val1", &softrst_val1);

#ifdef CONFIG_UBOOT_DRIVERS_GETRSTINFO
	node = ofnode_by_compatible(ofnode_null(), "hsan,rstinfo");
	if (ofnode_valid(node)) {
		ofnode_read_u32(node, "record_addr", &record_addr);

		hi_reg_read((uintptr_t)record_addr, rstinfo_value.val);
		rstinfo_value.bits.soft_rst = HI_UBOOT_RST_INFO;
		rstinfo_value.bits.hard_dog_or_key_rst = CLEAR_BIT;
		hi_reg_write((uintptr_t)record_addr, rstinfo_value.val);
	}
#endif

	printf("reset_cpu\n");
	hi_reg_write(crg_addr, softrst_val0);
	hi_reg_write(crg_addr, softrst_val1);
}
