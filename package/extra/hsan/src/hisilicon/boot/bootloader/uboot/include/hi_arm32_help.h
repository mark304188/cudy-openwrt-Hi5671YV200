/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: arm32 sysreg define
 * Author: hsan
 */
#ifndef __HI_ARM32_HELP_H__
#define __HI_ARM32_HELP_H__

#include <hi_types.h>

/* Secure Configuration Register */
static inline uint32_t read_scr(void)
{
	uint32_t v;

	asm volatile ("mrc p15, 0, %0, c1, c1, 0" : "=r"  (v));
	return v;
}

static inline void write_scr(uint32_t v)
{
	asm volatile ("mcr p15, 0, %0, c1, c1, 0" : : "r"  (v));
}

/* Non-Secure Access Control Register */
static inline uint32_t read_nsacr(void)
{
	uint32_t v;

	asm volatile ("mrc p15, 0, %0, c1, c1, 2" : "=r"  (v));
	return v;
}

static inline void write_nsacr(uint32_t v)
{
	asm volatile ("mcr p15, 0, %0, c1, c1, 2" : : "r"  (v));
}

static inline void write_actlr(uint32_t v)
{
	asm volatile ("mcr p15, 0, %0, c1, c0, 1" : : "r"  (v));
}

/* Current program status register */
static inline uint32_t read_cpsr(void)
{
	uint32_t cpsr;

	asm volatile ("mrs	%[cpsr], cpsr"
			: [cpsr] "=r" (cpsr)
	);
	return cpsr;
}

static inline void write_cpsr(uint32_t cpsr)
{
	asm volatile ("msr	cpsr_fsxc, %[cpsr]"
			: : [cpsr] "r" (cpsr)
	);
}

#endif /* __HI_ARM32_HELP_H__ */
