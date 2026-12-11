/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: cpu init
 * Author: hsan
 * Create: 2023-11-29
 * History: 2023-11-29 hsan code restyle
 */

#include <config.h>
#include <dm/uclass.h>
#include <hi_types.h>

#ifdef CONFIG_L2X0_CACHE
#include <asm/armv7.h>
#include <asm/pl310.h>

static const struct pl310_regs *const pl310 = (struct pl310_regs *)CONFIG_SYS_PL310_BASE;

void v7_outer_cache_enable(void)
{
	struct udevice *dev;

	if (uclass_get_device(UCLASS_CACHE, 0, &dev))
		pr_err("cache controller driver NOT found!\n");
}

void v7_outer_cache_disable(void)
{
	clrbits_le32(&pl310->pl310_ctrl, L2X0_CTRL_EN);
}
#endif
