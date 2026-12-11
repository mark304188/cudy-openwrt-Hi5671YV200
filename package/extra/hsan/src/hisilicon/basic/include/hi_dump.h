/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of dump module.
 * Author: HSAN
 * Create: 2021-06-01
 * History: 2021-06-01 HSAN Init.
 */

#ifndef HI_DUMP_H
#define HI_DUMP_H

#include "hi_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define HI_MODULE_NAME_LEN 6

struct hi_dump_minfo {
	bool isregister;
	char name[HI_MODULE_NAME_LEN + 1]; /* end with '\0' */
	void (*dump)(void);
};

void hi_dump_mlist(void);
void hi_dump_minfo_all(void);
uint32_t hi_dump_minfo(const char *name);

uint32_t hi_dump_reg_minfo(struct hi_dump_minfo *info);
uint32_t hi_dump_unreg_minfo(struct hi_dump_minfo *info);

void hi_dump_init(struct hi_dump_minfo *minfo, uint32_t cnt);
void hi_dump_exit(void);
void hi_phy_log_init(void);
void hi_phy_log_exit(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_DUMP_H */
