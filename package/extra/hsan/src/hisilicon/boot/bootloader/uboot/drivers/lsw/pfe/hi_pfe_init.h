/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pfe init api
 */

#ifndef HI_PFE_INIT_H
#define HI_PFE_INIT_H

#include <asm/io.h>
#include <reset.h>

struct hi_pfe_info {
	void __iomem *ifc_base;
	void __iomem *opp_base;
	uint32_t hwver;
	struct reset_ctl_bulk resets;
};

void hi_pfe_init(const struct hi_pfe_info *info);

#endif
