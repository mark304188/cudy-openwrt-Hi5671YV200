/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: dp drv,
 * SW_VER: V1.0.0
 * HW_VER: V300
 */

#include <common.h>
#include <reset.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_net_drv.h"
#include "hi_lsw_reg.h"
#include "hi_pfe_init.h"

static int hi_pfe_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_NOP);
	return 0;
}

static int hi_pfe_setup(struct udevice *dev)
{
	struct hi_pfe_info *info = dev_get_priv(dev);

	if (info == NULL)
		return -EINVAL;
	info->hwver = 0x200;
	(void)dev_read_u32(dev, "hwver", &info->hwver);

	info->ifc_base = dev_remap_addr_name(dev, "ifc");
	if (info->ifc_base == NULL) {
		dev_err(dev, "%s get ifc reg err\n", dev->name);
		return -EINVAL;
	}
	info->opp_base = dev_remap_addr_name(dev, "opp");
	if (info->opp_base == NULL) {
		dev_err(dev, "%s get opp reg err\n", dev->name);
		return -EINVAL;
	}

	if (reset_get_bulk(dev, &info->resets))
		dev_info(dev, "get reset bulk failed\n");

	return 0;
}

static int hi_pfe_probe(struct udevice *dev)
{
	int ret;
	struct hi_pfe_info *info = dev_get_priv(dev);

	if (info == NULL)
		return -EINVAL;
	ret = hi_pfe_setup(dev);
	if (ret)
		return ret;
	hi_pfe_init(info);
	return 0;
}

static int hi_pfe_remove(struct udevice *dev)
{
	struct hi_pfe_info *info = dev_get_priv(dev);

	if (info != NULL)
		reset_assert_bulk(&info->resets);

	return 0;
}

static const struct udevice_id hi_lsw_ids[] = {
	{ .compatible = "hsan,pfe" },
	{ }
};

U_BOOT_DRIVER(lsw_pfe) = {
	.name   = "lsw_pfe",
	.id = UCLASS_NOP,
	.of_match = hi_lsw_ids,
	.bind = hi_pfe_bind,
	.probe = hi_pfe_probe,
	.remove = hi_pfe_remove,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_pfe_info),
#else
	.priv_auto_alloc_size = sizeof(struct hi_pfe_info),
#endif
	.flags = DM_FLAG_ACTIVE_DMA,
};
