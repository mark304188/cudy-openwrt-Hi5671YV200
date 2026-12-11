/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of common definition.
 * Author: HSAN
 * Create: 2021-03-08
 * History: 2021-03-08 Hisilicon Init.
 */

#ifndef HI_COMDEF_H
#define HI_COMDEF_H

#include "hi_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define HI_FALSE 0
#define HI_TRUE 1

#ifndef __linux__
#ifndef offsetof
#define offsetof(type, member) ((size_t) &((type *)0)->member)
#endif

#ifndef container_of
#define container_of(ptr, type, member) \
	(type *)((char *)(ptr) - offsetof(type, member))
#endif
#endif /* __linux__ */

/* These macro help about 4-bytes align operations. */
#define hi_byte_align_offset(ptr) ((uint32_t)(ptr)&0x3)
#define hi_byte_align(ptr) ((uint32_t)(ptr) & (~0x3))

#define hi_array_size(x) (sizeof(x) / sizeof((x)[0]))
#define hi_version(a, b) (((a) << 4) | ((b) & 0xf))

#define hi_btoc(bit) ((bit) >> 3) /* bit to char */
#define hi_btoi(bit) ((bit) >> 5) /* bit to int */
#define hi_btol(bit) ((bit) >> 6) /* bit to longloang */
#define hi_ctoi(bit) ((bit) >> 2) /* char to int */
#define hi_cto256b(bit) ((bit) >> 5) /* char to 256bit */

#define hi_wordsize(st)  hi_ctoi(sizeof(st))
#define HI_WORD_BYTE 4
#define HI_WORD_BITN 32

static inline size_t hi_min(size_t a, size_t b)
{
	return a < b ? a : b;
}

static inline size_t hi_max(size_t a, size_t b)
{
	return a > b ? a : b;
}

static inline size_t hi_inc_rollover(size_t n, size_t max)
{
	return n < (max - 1) ? (n + 1) : 0;
}

static inline unsigned int hi_byte_align_value(unsigned int val)
{
	return (((val & 0x3) > 0) ? (0x4 - (val & 0x3)) : 0);
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_COMDEF_H */
