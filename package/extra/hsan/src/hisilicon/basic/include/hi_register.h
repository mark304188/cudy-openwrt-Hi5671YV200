/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of register operation definition and APIs.
 * Author:  HSAN
 * Create: 2021/12/20
*/

#ifndef HI_REGISTER_H
#define HI_REGISTER_H

#include <hi_types.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/* Attetion: Follow APIs are Non-Atomic, users should provide ordering selfs. */
#define hi_reg_write(addr, val) \
	(*(volatile uint32_t *)(uintptr_t)(addr) = (val))
#define hi_reg_read(addr, val) \
	((val) = *(volatile uint32_t *)(uintptr_t)(addr))

#define hi_reg_write64(addr, val) \
	(*(volatile uint64_t *)(uintptr_t)(addr) = (val))
#define hi_reg_read64(addr, val) \
	((val) = *(volatile uint64_t *)(uintptr_t)(addr))

#define hi_reg_read_field(type, addr, field, data) \
	do {                                           \
		uint32_t __value;                         \
		type *__data = (type *)&__value;           \
		hi_reg_read(addr, __value);                \
		(data) = __data->field;                    \
	} while (0)

#define hi_reg_write_field(type, addr, field, data) \
	do {                                            \
		uint32_t __value;                          \
		type *__data = (type *)&__value;            \
		hi_reg_read(addr, __value);                 \
		__data->field = data;                       \
		hi_reg_write(addr, __value);                \
	} while (0)

enum hi_reg_bus_type {
	HI_REG_BUS_AXI,
	HI_REG_BUS_SPI,
};

static inline void hi_reg_rw_set_mask(uintptr_t addr, uint32_t val,
	uint32_t mask)
{
	uint32_t data;
	hi_reg_read(addr, data);
	hi_reg_write(addr, (data & (~(mask))) | (val));
}

static inline void hi_reg_rw_set(uint32_t addr, uint32_t val)
{
	uint32_t data;
	hi_reg_read(addr, data);
	hi_reg_write(addr, (data | (val)));
}

static inline void hi_reg_rw_clr(uint32_t addr, uint32_t val)
{
	uint32_t data;
	hi_reg_read(addr, data);
	hi_reg_write(addr, data & (~(val)));
}

static inline void hi_reg_rw_set_bit(uint32_t addr, uint32_t bit)
{
	uint32_t data;
	hi_reg_read(addr, data);
	hi_reg_write(addr, data | (1 << (bit)));
}

static inline void hi_reg_rw_clr_bit(uint32_t addr, uint32_t bit)
{
	uint32_t data;
	hi_reg_read(addr, data);
	hi_reg_write(addr, data & (~(1 << (bit))));
}

static inline void hi_reg_hw_read(uintptr_t base, uint32_t offset, uint32_t *val)
{
	hi_reg_read(base + offset, *val);
}

static inline void hi_reg_hw_write(uintptr_t base, uint32_t offset, uint32_t val)
{
	hi_reg_write(base + offset, val);
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_REGISTER_H */
