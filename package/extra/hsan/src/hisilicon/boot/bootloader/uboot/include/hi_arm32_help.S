/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: arm32 sysreg macro
 * Author: hsan
 */

	# Secure Configuration Register
	.macro read_scr reg
	mrc p15, 0, \reg, c1, c1, 0
	.endm

	.macro write_scr reg
	mcr p15, 0, \reg, c1, c1, 0
	.endm

	# Non-Secure Access Control Register
	.macro read_nsacr reg
	mrc p15, 0, \reg, c1, c1, 2
	.endm

	.macro write_nsacr reg
	mcr p15, 0, \reg, c1, c1, 2
	.endm

	.macro read_actlr reg
	mrc p15, 0, \reg, c1, c0, 1
	.endm

	.macro write_actlr reg
	mcr p15, 0, \reg, c1, c0, 1
	.endm

	# Current program status register
	.macro set_cpsr reg mode
	mrs \reg, cpsr
	cps \mode
	.endm