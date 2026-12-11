/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: timer driver
 * Author: hsan
 * Create: 2021-07-16
 * History: 2021-07-16 HSAN Init.
 */
#include <common.h>
#include <dm.h>
#include <clk.h>
#include <timer.h>
#include <linux/err.h>
#include <asm/io.h>
#include <hi_comdef.h>
#include <hi_types.h>
#include <hi_register.h>
#include <hi_errno.h>

DECLARE_GLOBAL_DATA_PTR;

#define HI_TIMER_SEC 1000000
#define HI_TIMER_LOAD_VALUE 0xFFFFFFFF
#define HI_TIMER_CTL_REG_VALUE 0x3

struct hi_timer_priv {
	uintptr_t timer_base_addr;
	uint32_t hi_timer_load;
	uint32_t hi_timer_cnt;
	uint32_t hi_timer_ctl;
	uint32_t hi_timer_status;
};

#if CONFIG_IS_ENABLED(TIMER)
#if CONFIG_IS_ENABLED(BOOTSTAGE)
uint64_t timer_get_boot_us(void)
{
	uint64_t val = get_ticks() * HI_TIMER_SEC;

	return val / get_tbclk();
}
#endif
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static u64 hi_timer_get_count(struct udevice *dev)
{
	struct hi_timer_priv *priv = dev_get_priv(dev);
	uint32_t cntr;

	if (priv == NULL)
		return 0;

	hi_reg_read(priv->timer_base_addr + priv->hi_timer_cnt, cntr);
	return timer_conv_64(~cntr);
}
#else
static int32_t hi_timer_get_count(struct udevice *dev, uint64_t *count)
{
	struct hi_timer_priv *priv = dev_get_priv(dev);
	uint32_t cntr;

	if (priv == NULL)
		return HI_RET_FAIL;

	hi_reg_read(priv->timer_base_addr + priv->hi_timer_cnt, cntr);
	*count = timer_conv_64(~cntr);

	return HI_RET_SUCC;
}
#endif
#else /* !CONFIG_TIMER */
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
static u64 hi_timer_get_count(struct udevice *dev)
{
	return 0;
}
#else
static int32_t hi_timer_get_count(struct udevice *dev, uint64_t *count)
{
	return HI_RET_SUCC;
}
#endif
#endif

static int32_t hi_timer_probe(struct udevice *dev)
{
	struct timer_dev_priv *uc_priv = dev_get_uclass_priv(dev);
	struct hi_timer_priv *priv = dev_get_priv(dev);
	struct clk clk;
	int32_t err;
	uint64_t ret;

	if (uc_priv == NULL || priv == NULL)
		return HI_RET_INV_PARM;
	/* get arm global timer base address */
	priv->timer_base_addr = devfdt_get_addr_index(dev, 0);
	priv->hi_timer_load = (uint32_t)dev_read_u32_default(dev, "load-reg-offset", 0);
	priv->hi_timer_cnt = (uint32_t)dev_read_u32_default(dev, "count-reg-offset", 0);
	priv->hi_timer_ctl = (uint32_t)dev_read_u32_default(dev, "contrl-reg-offset", 0);
	priv->hi_timer_status = (uint32_t)dev_read_u32_default(dev, "status-reg-offset", 0);

	err = clk_get_by_index(dev, 0, &clk);
	if (!err) {
		ret = clk_get_rate(&clk);
		if (IS_ERR_VALUE(ret))
			return ret;
		uc_priv->clock_rate = ret;
	} else {
		uc_priv->clock_rate = CONFIG_SYS_HZ_CLOCK;
	}

	/* init timer */
	hi_reg_write(priv->timer_base_addr +
		priv->hi_timer_load, HI_TIMER_LOAD_VALUE);
	hi_reg_write(priv->timer_base_addr + priv->hi_timer_cnt, 0);
	hi_reg_write(priv->timer_base_addr +
		priv->hi_timer_ctl, HI_TIMER_CTL_REG_VALUE);
	hi_reg_write(priv->timer_base_addr + priv->hi_timer_status, 0);

	return HI_RET_SUCC;
}

static const struct timer_ops hi_timer_ops = {
	.get_count = hi_timer_get_count,
};

static const struct udevice_id hi_timer_ids[] = {
	{ .compatible = "arm,cortex-a9-twd-timer" },
	{}
};

U_BOOT_DRIVER(hi_timer) = {
	.name = "hi_timer",
	.id = UCLASS_TIMER,
	.of_match = hi_timer_ids,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_timer_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_timer_priv),
#endif
	.probe = hi_timer_probe,
	.ops = &hi_timer_ops,
};
