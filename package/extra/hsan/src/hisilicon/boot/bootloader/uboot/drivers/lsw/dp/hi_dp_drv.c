/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: dp drv,
 * SW_VER: V1.0.0
 * HW_VER: V1 V2
 */
#include <common.h>
#include <reset.h>
#include <hi_comdef.h>
#include <linux/ioport.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_net_drv.h"
#include "hi_lsw_reg.h"
#include "hi_dp_init.h"

static int hi_dp_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_NOP);
	return 0;
}

static void hi_dp_logic_reset(struct udevice *dev)
{
	int ret;
	struct reset_ctl reset;

	ret = reset_get_by_name(dev, "dp_logic", &reset);
	if (ret) {
		dev_err(dev, "%s logic_reset err: %d\n", dev->name, ret);
		return;
	}
	reset_assert(&reset);
	reset_deassert(&reset);
	return;
}

static int32_t fill_mem_info(struct hi_dp_info *info, const char *name)
{
	ofnode rsv_mem_node;
	struct resource res;
	int32_t ret;

	if (name == NULL)
		return -HI_RET_INVALID_PARA;

	rsv_mem_node = ofnode_by_compatible(ofnode_null(), name);
	ret = ofnode_read_resource(rsv_mem_node, 0, &res);
	if (ret) {
		pr_err("failed to find %s resource\n", name);
		return -HI_RET_FAIL;
	}
	info->q_addr = (phys_addr_t)res.start;
	info->q_size = (phys_addr_t)resource_size(&res);
	return HI_RET_SUCC;
}

static int hi_dp_setup(struct udevice *dev)
{
	struct hi_dp_info *info = dev_get_priv(dev);
	struct resource res;
	int ret;

	if (info == NULL) {
		dev_err(dev, "%s info is null\n", dev->name);
		return -EINVAL;
	}
	info->hwver = HI_PSA_VER_10;
	(void)dev_read_u32(dev, "hwver", &info->hwver);

	info->q_size = 0;
	ret = dev_read_resource_byname(dev, "queue", &res);
	if (ret == 0) {
		info->q_addr = res.start;
		info->q_size = resource_size(&res);
	} else {
		ret = fill_mem_info(info, "hsan,queue_reserved");
		if (ret != HI_RET_SUCC)
			dev_err(dev, "%s rsv mem err\n", dev->name);
	}

	info->eqm_base = dev_remap_addr_name(dev, "eqm");
	if (info->eqm_base == NULL) {
		dev_err(dev, "%s get eqm reg err\n", dev->name);
		return -EINVAL;
	}
	info->dp_base = dev_remap_addr_name(dev, "dp");
	if (info->dp_base == NULL) {
		dev_err(dev, "%s get dp reg err\n", dev->name);
		return -EINVAL;
	}
	info->fam_base = dev_remap_addr_name(dev, "fam");
	if (info->fam_base == NULL) {
		dev_err(dev, "%s get fam reg err\n", dev->name);
		return -EINVAL;
	}

	if (reset_get_bulk(dev, &info->resets))
		dev_info(dev, "get reset bulk failed\n");

	return 0;
}

static int hi_dp_probe(struct udevice *dev)
{
	int32_t ret;
	struct hi_dp_info *info = dev_get_priv(dev);

	if (info == NULL)
		return -HI_RET_NULLPTR;
	ret = hi_dp_setup(dev);
	if (ret)
		return ret;
	hi_dp_init(info);
	hi_dp_logic_reset(dev);
	hi_queue_init(info);
	return 0;
}

static int hi_dp_remove(struct udevice *dev)
{
	struct hi_dp_info *info = dev_get_priv(dev);

	if (info != NULL)
		reset_assert_bulk(&info->resets);
	return 0;
}

static const struct udevice_id hi_lsw_ids[] = {
	{ .compatible = "hsan,dp" },
	{ }
};

U_BOOT_DRIVER(lsw_dp) = {
	.name   = "lsw_dp",
	.id = UCLASS_NOP,
	.of_match = hi_lsw_ids,
	.bind = hi_dp_bind,
	.probe = hi_dp_probe,
	.remove = hi_dp_remove,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_dp_info),
#else
	.priv_auto_alloc_size = sizeof(struct hi_dp_info),
#endif
	.flags = DM_FLAG_ACTIVE_DMA,
};
