/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2019-2020. All rights reserved.
 * Description: crg driver
 * Author: hsan
 * Create: 2019-1-28
 * History: 2019-1-28 hsan code restyle
 *          2020-8-7 u-boot
 */
#include <common.h>
#include <dm.h>
#include <wdt.h>
#include <clk.h>
#include <dm/uclass.h>
#include <dm/device.h>
#include <dm/lists.h>
#include <dm/uclass-internal.h>
#include <dm/device-internal.h>
#include <hi_comdef.h>
#include <hi_register.h>
#include <hi_crg.h>
#include <hi_errno.h>
#include <hi_types.h>

#define HI_WDG_RST_TIME_MIN (0x000 + 1)
#define HI_WDG_RST_TIME_MAX (0x1FF + 1)

#define HI_WDG_RST_TIME_SHIFT 10
#define HI_WDG_RST_TIME_MASK_VAL  (0x1FF)

#define HI_WDG_DEFALUT_TIMEOUT 10
#define HI_MMCRESET_TIME       1
#define HI_CRG_ENABLE          1
#define HI_CRG_DISABLE         0

#define HI_CRG_MAX_BIT 31
#define HI_CRG_MAX_NUM 10

#define HI_PERI_INDEX 0
#define HI_AON_INDEX 1
#define HI_DSP_INDEX 2
#define HI_TOP_INDEX 3

DECLARE_GLOBAL_DATA_PTR;

struct hi_crg_priv {
	uintptr_t crg_base[HI_CRG_MAX_NUM];
};

struct hi_crg_priv *g_crg_priv = NULL;

int32_t hi_crg_enable(uint32_t type, uint32_t offset, uint32_t field)
{
	uintptr_t addr;
	uint32_t value;

	if (type >= HI_CRG_MAX_NUM)
		return HI_RET_FAIL;

	addr = g_crg_priv->crg_base[type];
	if (addr == 0)
		return HI_RET_FAIL;

	hi_reg_read(addr + offset, value);
	value = value | (1 << field);
	hi_reg_write(addr + offset, value);

	return HI_RET_SUCC;
}

int32_t hi_crg_disable(uint32_t type, uint32_t offset, uint32_t field)
{
	uintptr_t addr;
	uint32_t value;

	if (type >= HI_CRG_MAX_NUM)
		return HI_RET_FAIL;

	addr = g_crg_priv->crg_base[type];
	if (addr == 0)
		return HI_RET_FAIL;

	hi_reg_read(addr + offset, value);
	value = value & ~(1 << field);
	hi_reg_write(addr + offset, value);

	return HI_RET_SUCC;
}

int32_t hi_crg_set_field(uint32_t type, uint32_t offset, uint32_t field, uint32_t sz, uint32_t val)
{
	uint32_t value;
	uint32_t max = (1 << sz) - 1;
	uintptr_t addr;

	if ((type >= HI_CRG_MAX_NUM) || (field > HI_CRG_MAX_BIT) || (val > max))
		return HI_RET_FAIL;

	addr = g_crg_priv->crg_base[type];
	if (addr == 0)
		return HI_RET_FAIL;

	hi_reg_read(addr + offset, value);
	value &= (~(max << field));
	value |= (val << field);
	hi_reg_write(addr + offset, value);

	return HI_RET_SUCC;
}

static int32_t hi_crg_probe(struct udevice *dev)
{
	return 0;
}

static int32_t hi_crg_ofdata_to_platdata(struct udevice *dev)
{
	struct hi_crg_priv *priv = dev_get_priv(dev);
	int32_t i;

	if (priv == NULL)
		return -ENOMEM;
	g_crg_priv = priv;

	for (i = 0; i < HI_CRG_MAX_NUM; i++) {
		priv->crg_base[i] = devfdt_get_addr_index(dev, i);
		if (priv->crg_base[i] == 0)
			return -ENOMEM;
	}

	return 0;
}

void hi_initr_crg(void)
{
	struct udevice *dev = NULL;
	uclass_find_first_device(UCLASS_POWER_DOMAIN, &dev);

	for (; dev; uclass_find_next_device(&dev)) {
		if (device_probe(dev))
			continue;
	}
}

static const struct udevice_id hi_crg_ids[] = {
	{ .compatible = "hsan,crg" },
	{}
};

U_BOOT_DRIVER(hi_crg) = {
	.name = "hi_crg",
	.id = UCLASS_POWER_DOMAIN,
	.of_match = hi_crg_ids,
	.probe = hi_crg_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_crg_priv),
	.of_to_plat = hi_crg_ofdata_to_platdata,
#else
	.priv_auto_alloc_size = sizeof(struct hi_crg_priv),
	.ofdata_to_platdata = hi_crg_ofdata_to_platdata,
#endif
};

UCLASS_DRIVER(hi_crg) = {
	.id		= UCLASS_POWER_DOMAIN,
	.name		= "hi_crg",
};