/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: dp init api
 */

#ifndef HI_DP_INIT_H
#define HI_DP_INIT_H

#include <asm/io.h>
#include <reset.h>

struct hi_dp_info {
	void __iomem *eqm_base;
	void __iomem *dp_base;
	void __iomem *fam_base;
	uint32_t hwver;
	uintptr_t q_addr;
	uint32_t q_size;
	struct reset_ctl_bulk resets;
};

void hi_dp_init(const struct hi_dp_info *info);
void hi_queue_init(const struct hi_dp_info *info);

#endif
