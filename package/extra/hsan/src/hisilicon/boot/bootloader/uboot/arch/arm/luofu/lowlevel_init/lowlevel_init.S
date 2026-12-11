/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: lowlevel_init
 * Author: hsan
 * Create: 2021-6-30
 * History:
 */

#include "hi_arm.h"
#include "hi_arm32_help.S"
#include "lowleve_init.h"

.globl lowlevel_init
.globl _scu_disable
.globl _scu_invalidate
.globl _scu_enable

.pushsection .text.lowlevel_init, "ax"

lowlevel_init:
	/* r9记录跳转地址 */
	mov	r9, lr

/***************************************************************************************************
 * smp process
 ***************************************************************************************************/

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
	ldr r6, =0x10100c00

do_slave_cpu_loop:
	ldr	r7, [r6, #0]
	cmp	r7, #0
	beq	do_slave_cpu_loop
	mov pc, r7				@ jump to hi_secondary_startup in kernel
	b	.

main_cpu:
	ldr	r2, =0x10100c00
	ldr	r1, = 0x00000000		@ forbid secondary cpu bootup before boot cpu
	str	r1, [r2 , #0x0]

/***************************************************************************************************
 * 看门狗时间配置(bit10~18)为16S
 ***************************************************************************************************/
switch_watchdog:
	ldr	r1, = 0x14880050
	ldr	r2, = 0x30003c00
	str	r2, [r1]

/***************************************************************************************************
 * SCU 初始化
 ***************************************************************************************************/
	bl	_scu_disable			@ scu initial，Disable SCU
	bl	_scu_invalidate			@ Invalidate SCU
	bl	_scu_enable			@ Enable SCU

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

.popsection
