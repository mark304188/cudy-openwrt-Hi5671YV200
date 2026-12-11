/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2019-2020. All rights reserved.
 * Description: wdt driver
 * Author: hsan
 * Create: 2019-1-28
 * History: 2019-1-28 hsan code restyle
 *          2020-8-7 u-boot
 */
#include <common.h>
#include <dm.h>
#include <wdt.h>
#include <clk.h>
#include <hi_comdef.h>
#include <hi_register.h>
#include <hi_types.h>
#include <hi_errno.h>
#include <hi_crg.h>

#define HI_WDG_RST_TIME_MIN (0x000 + 1)
#define HI_WDG_RST_TIME_MAX (0x1FF + 1)

#define HI_WDT_US_PER_MS 1000
#define HI_WDG_DEFALUT_TIMEOUT 10

DECLARE_GLOBAL_DATA_PTR;

struct hi_wdt_priv {
	uintptr_t wdt_base_addr;
	uint32_t max_timeout;
	uint32_t min_timeout;
	uint32_t hi_wdt_reset_val0;
	uint32_t hi_wdt_reset_val1;
	uint32_t hi_wdt_stop_val0;
	uint32_t hi_wdt_stop_val1;
	uint32_t hi_wdt_enable_val0;
	uint32_t hi_wdt_enable_val1;
	uint32_t hi_wdt_set_offset;
	uint32_t hi_wdt_en_offset;
	uint32_t hi_wdt_clr_offset;
	uint32_t hwver;
};

#define HI_WDG_HWVER_V1 0x0
#define HI_WDG_HWVER_V2 0x1
#define HI_WDG_HWVER_V3 0x2

/* qishan xiling */
union hi_top_crg_cpu_wdg_cfg_v1 {
	struct {
		uint32_t resv_0 : 1;
		uint32_t wdg_rst_dly_cfg : 2;
		uint32_t wdg_rst_time_cfg : 9;
		uint32_t resv_1 : 20;
	} bits;
	uint32_t value;
};

/* emei */
union hi_top_crg_cpu_wdg_cfg_v2 {
	struct {
		uint32_t sfc_freq_sel : 3;
		uint32_t resv_0 : 7;
		uint32_t wdg_rst_time_cfg : 10;
		uint32_t resv_1 : 7;
		uint32_t wdg_rst_dly_cfg : 5;
	} bits;
	uint32_t value;
};

/* luofu */
union hi_top_crg_cpu_wdg_cfg_v3 {
	struct {
		uint32_t resv_0 : 10;
		uint32_t wdg_rst_time_cfg : 9;
		uint32_t resv_1 : 9;
		uint32_t wdg_rst_dly_cfg : 2;
		uint32_t resv_2 : 2;
	} bits;
	uint32_t value;
};

static void hi_wdt_hw_set_timeout_v1(struct udevice *dev, uint32_t timeout)
{
	union hi_top_crg_cpu_wdg_cfg_v1 wdg_cfg;
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return;

	hi_reg_read(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
	/* The overflow period is wdg_rst_time_cfg + 1(s) */
	wdg_cfg.bits.wdg_rst_time_cfg = timeout - 1;
	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
}

static void hi_wdt_hw_set_timeout_v2(struct udevice *dev, uint32_t timeout)
{
	union hi_top_crg_cpu_wdg_cfg_v2 wdg_cfg;
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return;

	hi_reg_read(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
	/* The overflow period is wdg_rst_time_cfg + 1(s) */
	wdg_cfg.bits.wdg_rst_time_cfg = timeout * 2 - 1; /* 2 corresponds to 1s. */
	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
}

static void hi_wdt_hw_set_timeout_v3(struct udevice *dev, uint32_t timeout)
{
	union hi_top_crg_cpu_wdg_cfg_v3 wdg_cfg;
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return;

	hi_reg_read(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
	/* The overflow period is wdg_rst_time_cfg + 1(s) */
	wdg_cfg.bits.wdg_rst_time_cfg = timeout - 1;
	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_set_offset, wdg_cfg.value);
}

void hi_wdt_hw_set_timeout(struct udevice *dev, uint32_t timeout, uint32_t hwver)
{
	if (hwver == HI_WDG_HWVER_V1)
		hi_wdt_hw_set_timeout_v1(dev, timeout);
	else if (hwver == HI_WDG_HWVER_V2)
		hi_wdt_hw_set_timeout_v2(dev, timeout);
	else if (hwver == HI_WDG_HWVER_V3)
		hi_wdt_hw_set_timeout_v3(dev, timeout);
}

/* Hardware watchdog reset (feed the dog) */
static int32_t hi_wdt_reset(struct udevice *dev)
{
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return HI_RET_FAIL;

	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_clr_offset, priv->hi_wdt_reset_val0);
	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_clr_offset, priv->hi_wdt_reset_val1);

	return HI_RET_SUCC;
}

/* Hardware watchdog off */
static int32_t hi_wdt_stop(struct udevice *dev)
{
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return HI_RET_FAIL;

	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_en_offset, priv->hi_wdt_stop_val0);
	hi_reg_write(priv->wdt_base_addr +
		priv->hi_wdt_en_offset, priv->hi_wdt_stop_val1);

	return HI_RET_SUCC;
}

static int32_t hi_wdt_start(struct udevice *dev, u64 timeout_ms, ulong flags)
{
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	uint32_t timeout = timeout_ms / HI_WDT_US_PER_MS;

	if (priv == NULL)
		return HI_RET_FAIL;

	hi_wdt_reset(dev);

	/* Watchdog overflow time configuration */
	if ((timeout < priv->min_timeout) || (timeout > priv->max_timeout))
		timeout = HI_WDG_DEFALUT_TIMEOUT;

	hi_wdt_hw_set_timeout(dev, timeout, priv->hwver);

	return HI_RET_SUCC;
}

static int32_t hi_wdt_expire_now(struct udevice *dev, ulong flags)
{
	return HI_RET_SUCC;
}

static int32_t hi_wdt_probe(struct udevice *dev)
{
	return HI_RET_SUCC;
}

static int32_t hi_wdt_ofdata_to_platdata(struct udevice *dev)
{
	struct hi_wdt_priv *priv = dev_get_priv(dev);
	if (priv == NULL)
		return HI_RET_FAIL;

	priv->wdt_base_addr = devfdt_get_addr_index(dev, 0);
	priv->max_timeout = (uint32_t)dev_read_u32_default(dev, "timeout-max", 0);
	priv->min_timeout = (uint32_t)dev_read_u32_default(dev, "timeout-min", 0);
	priv->hi_wdt_reset_val0 = (uint32_t)dev_read_u32_default(dev, "reset-val0", 0);
	priv->hi_wdt_reset_val1 = (uint32_t)dev_read_u32_default(dev, "reset-val1", 0);
	priv->hi_wdt_stop_val0 = (uint32_t)dev_read_u32_default(dev, "stop-val0", 0);
	priv->hi_wdt_stop_val1 = (uint32_t)dev_read_u32_default(dev, "stop-val1", 0);
	priv->hi_wdt_enable_val0 = (uint32_t)dev_read_u32_default(dev, "enable-val0", 0);
	priv->hi_wdt_enable_val1 = (uint32_t)dev_read_u32_default(dev, "enable-val1", 0);
	priv->hi_wdt_set_offset = (uint32_t)dev_read_u32_default(dev, "set-offset", 0);
	priv->hi_wdt_en_offset = (uint32_t)dev_read_u32_default(dev, "en-offset", 0);
	priv->hi_wdt_clr_offset = (uint32_t)dev_read_u32_default(dev, "clr-offset", 0);

	if (ofnode_read_u32(dev_ofnode(dev), "hwver", &priv->hwver)) {
		priv->hwver = HI_WDG_HWVER_V1;
		pr_warn("The watchdog hardware version is not specified. Version 1 is used by default");
	}

	return HI_RET_SUCC;
}

static const struct wdt_ops hi_wdt_ops = {
	.start = hi_wdt_start,
	.reset = hi_wdt_reset,
	.stop = hi_wdt_stop,
	.expire_now = hi_wdt_expire_now,
};

static const struct udevice_id hi_wdt_ids[] = {
	{ .compatible = "hsan,hsan-watchdog" },
	{}
};

U_BOOT_DRIVER(hi_wdt) = {
	.name = "hi_wdt",
	.id = UCLASS_WDT,
	.of_match = hi_wdt_ids,
	.probe = hi_wdt_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_wdt_priv),
	.of_to_plat = hi_wdt_ofdata_to_platdata,
#else
	.priv_auto_alloc_size = sizeof(struct hi_wdt_priv),
	.ofdata_to_platdata = hi_wdt_ofdata_to_platdata,
#endif
	.ops = &hi_wdt_ops,
};
