/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: common reset driver
 * Author: hsan
 * Create: 2021-06-15
 * History: 2021-06-15 code init
 */

#include <common.h>
#include <dm.h>
#include <asm/io.h>
#include <reset-uclass.h>
#include <hi_comdef.h>
#include <hi_crg.h>

#define HI_RESET_CELL 2 /* <offset bit_field> */

struct hi_reset_priv {
	uint32_t type;
};

static int hi_reset_deassert(struct reset_ctl *rst)
{
	struct hi_reset_priv *priv = dev_get_priv(rst->dev);
	if (priv == NULL)
		return -EINVAL;

	if (hi_crg_enable(priv->type, (uint32_t)rst->data, (uint32_t)rst->id))
		return -EINVAL;

	return 0;
}

static int hi_reset_assert(struct reset_ctl *rst)
{
	struct hi_reset_priv *priv = dev_get_priv(rst->dev);
	if (priv == NULL)
		return -EINVAL;

	if (hi_crg_disable(priv->type, (uint32_t)rst->data, (uint32_t)rst->id))
		return -EINVAL;

	return 0;
}

static int hi_reset_request(struct reset_ctl *rst)
{
	return 0;
}

static int hi_reset_of_xlate(struct reset_ctl *rst,
			       struct ofnode_phandle_args *args)
{
	if (args->args_count != HI_RESET_CELL) {
		debug("Invalid args_count: %d\n", args->args_count);
		return -EINVAL;
	}

	/* Use .data field as register offset and .id field as bit shift */
	rst->data = args->args[0];
	rst->id = args->args[1];

	return 0;
}

static const struct reset_ops hi_reset_ops = {
	.of_xlate = hi_reset_of_xlate,
	.rst_assert = hi_reset_assert,
	.rst_deassert = hi_reset_deassert,
	.request = hi_reset_request,
};

static const struct udevice_id hi_reset_ids[] = {
	{ .compatible = "hsan,hsan-reset" },
	{ }
};

static int hi_reset_probe(struct udevice *dev)
{
	int32_t ret;
	struct hi_reset_priv *priv = dev_get_priv(dev);
	ofnode reset_node = dev_ofnode(dev);

	if (priv == NULL)
		return -EINVAL;

	ret = ofnode_read_u32(reset_node, "value", &priv->type);
	if (ret < 0)
		return -FDT_ERR_NOTFOUND;

	return 0;
}

U_BOOT_DRIVER(hisi_reset) = {
	.name = "hi_reset",
	.id = UCLASS_RESET,
	.of_match = hi_reset_ids,
	.ops = &hi_reset_ops,
	.probe = hi_reset_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_reset_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_reset_priv),
#endif
};
