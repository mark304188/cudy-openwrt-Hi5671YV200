// SPDX-License-Identifier: GPL-2.0+
/*
 * (C) Copyright 2000
 * Wolfgang Denk, DENX Software Engineering, wd@denx.de.
 */

/* #define	DEBUG	*/

#include <common.h>
#include <autoboot.h>
#include <bootstage.h>
#include <cli.h>
#include <command.h>
#include <console.h>
#include <env.h>
#include <init.h>
#include <net.h>
#include <version_string.h>
#include <efi_loader.h>
#if defined(CONFIG_HSAN)
#include <net.h>
#include <asm/io.h>
#include <dm/device.h>
#endif
static void run_preboot_environment_command(void)
{
	char *p;

	p = env_get("preboot");
	if (p != NULL) {
		int prev = 0;

		if (IS_ENABLED(CONFIG_AUTOBOOT_KEYED))
			prev = disable_ctrlc(1); /* disable Ctrl-C checking */

		run_command_list(p, -1, 0);

		if (IS_ENABLED(CONFIG_AUTOBOOT_KEYED))
			disable_ctrlc(prev);	/* restore Ctrl-C checking */
	}
}

#if defined(CONFIG_HSAN)
#if defined(CONFIG_ACTIVE_STANDBY_BOOT)
#define HI_SOFTRESET_BOOTREG_A 0x10
#define HI_SOFTRESET_BOOTREG_B 0x11
#define HI_SOFTRESET_BOOTREG_MASK 0xFF
static void check_bootflag(void)
{
	char *s;
	u32 reg;
	u32 bootreg;
	ofnode sysctrl_node;
	ofnode sysenv_node;
	uintptr_t sysenv_base;
	uint32_t bootreg_offset;

	sysctrl_node = ofnode_by_compatible(ofnode_null(), "hsan,sysctrl");
	sysenv_base = ofnode_get_addr(sysctrl_node);

	sysenv_node = ofnode_by_compatible(ofnode_null(), "hsan,sysenv");
	if (!ofnode_valid(sysenv_node)) {
		pr_err("no sysenv_node exists, later change bootflag only");
		return;
	}

	ofnode_read_u32(sysenv_node, "bootreg-offset", &bootreg_offset);

	s = env_get("bootflag");
	bootreg = readl(sysenv_base + bootreg_offset);
	reg = bootreg & HI_SOFTRESET_BOOTREG_MASK;
	printf("bootflag %s bootreg %x\n", s, reg);

	/* after hard reset, init bootreg */
	if (reg == 0x00) {
		if (!strcmp(s, "a")) {
			bootreg &= ~HI_SOFTRESET_BOOTREG_MASK;
			bootreg |= HI_SOFTRESET_BOOTREG_A;
		} else {
			bootreg &= ~HI_SOFTRESET_BOOTREG_MASK;
			bootreg |= HI_SOFTRESET_BOOTREG_B;
		}
		writel(bootreg, sysenv_base + bootreg_offset);
		printf("bootreg init, set %x\n", readl(sysenv_base + bootreg_offset));
		return;
	}

	/* boot failed last time, change bootflag */
	if (strcmp(s, "a") == 0 && reg == HI_SOFTRESET_BOOTREG_B) {
		printf("boot from kernela failed, change to kernelb\n");
		env_set("bootflag", "b");
		env_save();
	} else if (strcmp(s, "b") == 0 && reg == HI_SOFTRESET_BOOTREG_A) {
		printf("boot from kernelb failed, change to kernela\n");
		env_set("bootflag", "a");
		env_save();
	}
	return;
}

#endif
#endif

/* We come here after U-Boot is initialised and ready to process commands */
void main_loop(void)
{
	const char *s;

	bootstage_mark_name(BOOTSTAGE_ID_MAIN_LOOP, "main_loop");

	if (IS_ENABLED(CONFIG_VERSION_VARIABLE))
		env_set("ver", version_string);  /* set version variable */

	cli_init();

	if (IS_ENABLED(CONFIG_USE_PREBOOT))
		run_preboot_environment_command();

	if (IS_ENABLED(CONFIG_UPDATE_TFTP))
		update_tftp(0UL, NULL, NULL);

	if (IS_ENABLED(CONFIG_EFI_CAPSULE_ON_DISK_EARLY)) {
		/* efi_init_early() already called */
		if (efi_init_obj_list() == EFI_SUCCESS)
			efi_launch_capsules();
	}

#if defined(CONFIG_HSAN)
#if defined(CONFIG_ACTIVE_STANDBY_BOOT)
	check_bootflag();
#endif
#endif

	s = bootdelay_process();
	if (cli_process_fdt(&s))
		cli_secure_boot_cmd(s);

#if defined(CONFIG_HSAN)
#if defined(CONFIG_MULTIUPG)
	if (CONFIG_BOOTDELAY != 0 && env_get_ulong("bootdelay", 0, 0) != 0)
		net_loop(MULTIUPG);
#endif
#endif
	autoboot_command(s);

	cli_loop();
	panic("No CLI available");
}
