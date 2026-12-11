/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of basic init and exit APIs.
 * Author:  HSAN
 * Create: 2021/12/20
*/

#ifndef HI_INIT_H
#define HI_INIT_H

#include "hi_types.h"
#include "hi_dump.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct hi_base_init {
	uintptr_t log_buff_base;
	size_t log_buff_size;
	struct hi_dump_minfo *minfo;
	uint32_t minfo_cnt;
};

int32_t hi_basic_init(struct hi_base_init *init);
void hi_basic_exit(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_INIT_H */
