/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: lowlevel_init
 * Author: hsan
 * Create: 2021-6-30
 * History:
 */

#include <hi_arm.h>
#include <hi_arm32_help.S>
#include "emei.h"
#include "hi_ddr_init_com.h"
#include "hi_ddr_config.h"

#ifndef DEFAULT_CPUFREQ
#define DEFAULT_CPUFREQ 0xcaca0800
#endif

.globl lowlevel_init
.globl _scu_disable
.globl _scu_invalidate
.globl _scu_enable

.pushsection .text.lowlevel_init, "ax"

lowlevel_init:
	/* r9记录跳转地址 */
	mov	r9, lr
	b	smp_process

table_cpu_cfg:
	/* USR_DEF | PLL_PARAM */
	.word 0xcaca0800, 0x60000
	.word 0xcaca0900, 0x6C000
	.word 0xcaca1000, 0x78000
	.word 0xcaca1100, 0x84000
	.word 0xcaca1200, 0x90000
	.word 0x0, 0x0

/***************************************************************************************************
 * smp process
 ***************************************************************************************************/
smp_process:
	mrc	p15, 0, r0, c0, c0, 5		@ check cpuid
	and	r0, r0, #0xf
	cmp	r0, #0
	beq	main_cpu

	mrc p15, 0, r0, c1, c0, 0
	bic r0, r0, #0x00001000			@ disable bit 12 (I) I-cache
	mcr p15, 0, r0, c1, c0, 0

	bl invalidate_dcache			@ invalidate dcache

	mcr p15, 0, r0, c8, c7, 0		@ invalidate tlb
	mcr p15, 0, r0, c8, c6, 0
	mcr p15, 0, r0, c8, c5, 0
	isb
	dsb

	mcr p15, 0, r0, c7, c5, 0		@ invalidate icache
	mcr p15, 0, r0, c7, c5, 6
	isb
	dsb

	ldr	r0, =0x7f000000
	ldr	r1, [r0, #0x104]
	and	r1, r1, #0x1
	cmp	r1, #0x0
	beq	slave_cpu

	mrc	p15, 0, r0, c1, c0, 1
	orr	r0, r0, #0x8			@enable CPU FOZ if PL310 FOZ is up
	mcr	p15, 0, r0, c1, c0, 1

slave_cpu:
	ldr r6, =HI_SC_TESTREG0			@ 用软件测试寄存器 0x10100c00 来传递hiboot和kernel共用的变量

do_slave_cpu_loop:
	ldr	r7, [r6, #0]
	cmp	r7, #0
	beq	do_slave_cpu_loop
	mov pc, r7				@ jump to hi_secondary_startup in kernel
	b	.

main_cpu:
	mov	r0, pc, lsr#28
	cmp	r0, #0x8
	beq ddr_init_complete

	ldr	r2, = HI_SC_TESTREG0
	ldr	r1, = 0x00000000
	str	r1, [r2 , #0x0]

/***************************************************************************************************
 * 看门狗时间配置(bit10~18)为16S
 ***************************************************************************************************/
switch_watchdog:
	ldr	r1, = 0x14880050
	ldr	r2, = 0x30003c02 /* bit[0:2]=2 fmc freq 50M */
	str	r2, [r1]

/***************************************************************************************************
 * SCU 初始化
 ***************************************************************************************************/
	bl	_scu_disable			@ scu initial，Disable SCU
	bl	_scu_invalidate			@ Invalidate SCU
	bl	_scu_enable			@ Enable SCU

/***************************************************************************************************
 * 根据PC指针地址判断是否初始化DDR
 ***************************************************************************************************/
	bl	crg_init
	bl	ddr_init
	ldr r0, =(CONFIG_SYS_INIT_SP_ADDR)
	bic sp, r0, #0xf
	b hi_relocate_uboot
ddr_init_complete:
/***************************************************************************************************
 * 回到start.S
 ***************************************************************************************************/
	mov	lr, r9
	bx	lr

/***************************************************************************************************
 * SCU处理函数
 ***************************************************************************************************/
_scu_disable:
	ldr	r1, =HI_SCU_REG_BASE
	ldr	r0, [r1, #0x0]			@ Read SCU Control Register
	bic	r0, r0, #0x1			@ Clear Enable SCU bit
	str	r0, [r1, #0x0]			@ Update SCU Control Register
	bx	lr

_scu_invalidate:
	mvn	r0, #0
	ldr	r1, =HI_SCU_REG_BASE
	str	r0, [r1, #0xc]			@ Invalidate all SCU TAG RAMs
	bx	lr

_scu_enable:
	ldr	r1, =HI_SCU_REG_BASE		@ allow non secure accesses to scu & timers
	ldr	r0, [r1, #0x0]			@ Read SCU Control Register
	orr	r0, r0, #0x1			@ Set Enable SCU bit
	str	r0, [r1, #0x0]			@ Update SCU Control Register

	ldr	r0, [r1, #0x54]
	orr	r0, r0, #0xFF
	str	r0, [r1, #0x54]
	bx	lr

/***************************************************************************************************
 * 副核DCACHE初始化
 ***************************************************************************************************/
invalidate_dcache:
	mov r0, #0
	mcr p15, 2, r0, c0, c0, 0		@ select L1 data cache
	mrc p15, 1, r3, c0, c0, 0		@ Read Current Cache Size Identification Register
	ldr r1, =0x1ff
	and r3, r1, r3, LSR #13			@ r3 = (number of sets -1)
	mov r0, #0

way_loop:
	mov r1, #0				@ r1->set counter

line_loop:
	mov r2, r0, LSL #30
	orr r2, r1, LSL #5			@ r2->set/way cache-op format
	mcr p15, 0, r2, c7, c6, 2		@ Invalidate line described by r2
	add r1, r1, #1				@ Increment set counter
	cmp r1, r3				@ Check if the last set is reached...
	ble line_loop				@ if not, continue the set_loop
	add r0, r0, #1				@ else, Increment way counter
	cmp r0, #4				@ Check if the last way is reached...
	blt way_loop
	dsb st
	isb
	bx lr

/* crg init */
crg_init:
	/*
	* check if boot from bootrom
	* (boottom_disablt_efuse == 0 && hpocfgb_boot_sel == 1)||(se_boot_en == 1), boot from bootrom
	*/
	ldr	r1, =0x14900320  /* se_boot_en: 0x14900320[7] */
	ldr	r2, [r1, #0]
	and	r2, r2, #0x80
	cmp	r2, #0x80
	moveq	pc, lr

	mov	r0, pc, lsr#28
	cmp	r0, #8
	moveq	pc, lr

/* config nand pwd */
	ldr	r1, =0x10a2000c
	ldr	r2, =0x375
	str	r2, [r1, #0]

	ldr	r1, =HI_TOP_CRG_BASE  /* TOP CRG base address */
	ldr	r2, =HI_ECS_CRG_BASE  /* ECS CRG base address */

/* select xtal clock */
	ldr	r3, [r1, #0x138]
	orr	r3, r3, #0x10 /* select pll out put clock */
	str	r3, [r1, #0x138]

#ifdef CONFIG_CPU_DEBUG
	ldr	r3, =HI_SC_TESTREG1
	ldr	r6, [r3]
	cmp	r6, #0
	bne	table_compare
#endif
	ldr	r6, =DEFAULT_CPUFREQ /* default 800M */
#ifdef CONFIG_CPU_DEBUG
	str r6, [r3]
#endif

table_compare:
	adr	r4, table_cpu_cfg
1:
	ldr	r5, [r4]
	cmp	r5, #0
	bxeq	lr /* return */
	cmp	r5, r6
	beq	table_compare_done
	add	r4, r4, #8
	b	1b

table_compare_done:
	ldr	r5, [r4, #0x4]

	/* step1: pll power down */
	ldr	r3, [r1, #CPU_PLL_CTRL0_OFFSET]
	orr	r3, r3, #0x80 /* pll powerdown */
	str	r3, [r1, #CPU_PLL_CTRL0_OFFSET]

	/* step2: pll cfg */
	ldr	r4, =0xff000fff
	and	r3, r4
	orr	r3, r3, r5 /* pll powerdown */
	str	r3, [r1, #CPU_PLL_CTRL0_OFFSET]

	/* step3: delay 1us */
	ldr	r4, =0x800
1:
	sub	r4, r4, #1
	cmp	r4, #0
	bne	1b

	/* step4: pll powerup */
	bic	r3, r3, #0x80 /* pll powerdown */
	str	r3, [r1, #CPU_PLL_CTRL0_OFFSET]

	/* wait for 10us */
	ldr	r4, =0x5000
1:
	sub	r4, r4, #1
	cmp	r4, #0
	bne	1b

pll_init_complete:
/* wait more than 1us */
	ldr	r3, =0x800
wait_delay0:
	sub	r3, r3, #1
	cmp	r3, #0
	bne	wait_delay0
	/* detect ecs pll and usb pll lock */
	ldr	r3, =0x0             /* count pll continuous lock times(10) */
	ldr	r4, =0x0             /* count pll lock detect times (2048) */
detect_ecs_pll_lock:
	ldr	r5, [r1, #0x90]      /* CRG_STAT0 */
	ldr	r6, [r2, #0x1a8]     /* USB_PLL_STAT */
	and	r5, r5, #0x20000000  /* judge A9 pll lock, CRG_STAT0 bit[29] = 1 */
	and	r6, r6, #0x2         /* judge usb pll lock, USB_PLL_STAT bit[1] = 1 */
	orr	r6, r6, r5           /* merge test results */
	add	r4, r4, #1           /* detect times add 1 */
	cmp	r4, #0x800           /* count detect times wether arrive 2048 */
	beq	work_in_slow_mode
	cmp	r6, #0x20000002
	bne	clear_lock_count
	add	r3, r3, #1
	cmp	r3, #0xa
	beq	switch_normal_mode
	b	detect_ecs_pll_lock

clear_lock_count:
	ldr	r3, =0x0
	b	detect_ecs_pll_lock

switch_normal_mode:
	ldr	r7, [r1, #0x138]
	bic	r7, r7, #0x10 /* select pll out put clock */
	str	r7, [r1, #0x138]
	mov	pc, lr

work_in_slow_mode:
	ldr	r1, = HI_SC_TESTREG5
	ldr	r2, = 0x12345678 /* set ecs pll lock fail flag */
	str	r2, [r1]
	mov	pc, lr

.popsection
