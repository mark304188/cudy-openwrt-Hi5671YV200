/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: eth sgmii driver
 * Author: hsan
 * Create: 2021-10-21
 * History: 2021-10-21 coding
 */
#include <common.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_net_drv.h"
#include "hi_register.h"

#undef pr_fmt
#define pr_fmt(fmt) "[MISC]" fmt

#define HI_SPEED_MAX 16
#define HI_DUPLEX_MAX 2
#define of_get_val(dev, name, val) dev_read_u32(dev, name, val)
#define of_get_array(dev, name, val) hi_misc_of_get_array(dev, name, val, hi_array_size(val))

struct hi_misc_priv {
	void __iomem *base;
	uint32_t speed_mask;
	int speed_num;
	uint32_t speed_value[HI_SPEED_MAX];
	uint32_t speed_type[HI_SPEED_MAX];
	uint32_t duplex_mask;
	uint32_t duplex_value[HI_DUPLEX_MAX];
	uint32_t default_mask;
	uint32_t default_value;
};

static inline void hi_set_val(uint32_t *reg, uint32_t mask, uint32_t val)
{
	*reg = (((~mask) & *reg) | val);
	return;
}

static void hi_misc_config(struct udevice *dev, int speed, int duplex)
{
	u32 i;
	u32 reg;
	struct hi_misc_priv *priv;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);

	if (mii_dev == NULL) {
		dev_err(dev, "mii dev priv get err\n");
		return;
	}
	priv = (struct hi_misc_priv *)(mii_dev + 1);
	hi_reg_read(priv->base, reg);
	if (priv->default_mask)
		hi_set_val(&reg, priv->default_mask, priv->default_value);
	if (priv->duplex_mask)
		hi_set_val(&reg, priv->duplex_mask, priv->duplex_value[(uint32_t)duplex & 1]);
	for (i = 0; i < (uint32_t)priv->speed_num; i++) {
		if (priv->speed_type[i] != (uint32_t)speed)
			continue;
		hi_set_val(&reg, priv->speed_mask, priv->speed_value[i]);
		break;
	}
	hi_reg_write(priv->base, reg);
	return;
}

static int hi_misc_of_get_array(struct udevice *dev, const char *name, uint32_t *val, int size)
{
	int ret;
	int len;

	if (dev_read_prop(dev, name, &len) == NULL)
		return 0;
	len /= sizeof(uint32_t);
	if (len == 0)
		return 0;
	if (len > size)
		len = size;
	ret = dev_read_u32_array(dev, name, val, len);
	if (ret)
		return ret;
	return len;
}

static inline void hi_misc_reg_read(struct hi_misc_priv *priv, uint32_t offset, uint32_t *var)
{
	hi_reg_hw_read(((uintptr_t)(priv->base)), offset, var);
	return;
}

static inline void hi_misc_reg_write(struct hi_misc_priv *priv, uint32_t offset, uint32_t var)
{
	hi_reg_hw_write(((uintptr_t)(priv->base)), offset, var);
	return;
}

static void hi_misc_init_config_once(struct hi_misc_priv *priv)
{
	uint32_t reg = 0;

	hi_misc_reg_read(priv, 0x0, &reg);
	if (priv->default_mask)
		hi_set_val(&reg, priv->default_mask, priv->default_value);
	hi_misc_reg_write(priv, 0x0, reg);
}

static void hi_misc_init_config(struct hi_net_mii_priv *mii_dev)
{
	struct hi_misc_priv *priv = (struct hi_misc_priv *)(mii_dev + 1);

	if (priv->speed_num == 0 && priv->duplex_mask == 0)
		hi_misc_init_config_once(priv);
	return;
}

static int32_t hi_misc_setup(struct udevice *dev, struct hi_misc_priv *priv)
{
	int ret;

	priv->base = dev_remap_addr(dev);
	if (priv->base == NULL) {
		dev_err(dev, "%s ioremap err\n", dev->name);
		return -EINVAL;
	}

	ret = of_get_val(dev, "speed-mask", &priv->speed_mask);
	if (ret >= 0) {
		ret = of_get_array(dev, "speed-type", priv->speed_type);
		if (ret <= 0) {
			dev_err(dev, "%s speed-type err:%d\n", dev->name, ret);
			return -EINVAL;
		}
		priv->speed_num = ret;
		ret = of_get_array(dev, "speed-value", priv->speed_value);
		if ((ret <= 0) || (ret != priv->speed_num)) {
			dev_err(dev, "%s speed-value err:%d\n", dev->name, ret);
			return -EINVAL;
		}
	}

	ret = of_get_val(dev, "duplex-mask", &priv->duplex_mask);
	if (ret >= 0) {
		ret = of_get_array(dev, "duplex-value", priv->duplex_value);
		if (ret <= 0) {
			dev_err(dev, "%s duplex-value err:%d\n", dev->name, ret);
			return -EINVAL;
		}
	}

	ret = of_get_val(dev, "default-mask", &priv->default_mask);
	if (ret >= 0) {
		ret = of_get_val(dev, "default-value", &priv->default_value);
		if (ret < 0) {
			dev_err(dev, "%s default-value err:%d\n", dev->name, ret);
			return -EINVAL;
		}
	}
	return 0;
}

static int hi_mii_misc_probe(struct udevice *dev)
{
	int ret;
	struct hi_net_mii_priv *mii_dev = dev_get_priv(dev);

	if (mii_dev == NULL)
		return -EINVAL;

	hi_net_dev_enable(dev);

	mii_dev->config = hi_misc_config;
	ret = hi_misc_setup(dev, (struct hi_misc_priv *)(mii_dev + 1));
	if (ret) {
		dev_err(dev, "%s setup err\n", dev->name);
		return ret;
	}
	hi_misc_init_config(mii_dev);
	return 0;
}

static int hi_mii_misc_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_MII);
	return 0;
}

static const struct udevice_id hi_mii_misc_ids[] = {
	{ .compatible = "hsan,mii_misc" },
	{ }
};

U_BOOT_DRIVER(mii_misc) = {
	.name = "mii_misc",
	.id = UCLASS_NOP,
	.of_match = hi_mii_misc_ids,
	.probe = hi_mii_misc_probe,
	.bind = hi_mii_misc_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_misc_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_net_mii_priv) + sizeof(struct hi_misc_priv),
#endif
};
