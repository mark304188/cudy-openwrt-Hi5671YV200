/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: clk driver
 * Author: hsan
 * Create: 2021-10-11
 */
#include <common.h>
#include <dm.h>
#include <clk-uclass.h>
#include <regmap.h>
#include <syscon.h>
#include <hi_comdef.h>
#include <hi_errno.h>

/* clock separated gate register offset */
#define CLK_ENABLE_OFFSET		0x0
#define CLK_DISABLE_OFFSET		0x4
#define CLK_STATUS_OFFSET		0x8

#define CLK_OPTION0                     0
#define CLK_OPTION1                     1
#define CLK_DEFAULT_OPTION              CLK_OPTION0
/* clock separated gate register offset */
#define CLK_OPION0_ENABLE_OFFSET        0x0
#define CLK_OPION0_DISABLE_OFFSET       0x4

#define CLK_OPION1_ENABLE_OFFSET        0x0
#define CLK_OPION1_DISABLE_OFFSET       0x0

struct clk_version_offset {
	uint32_t clk_enable_offset;
	uint32_t clk_disable_offset;
};

static struct clk_version_offset g_clk_map[] = {
	{CLK_OPION0_ENABLE_OFFSET, CLK_OPION0_DISABLE_OFFSET},
	{CLK_OPION1_ENABLE_OFFSET, CLK_OPION1_DISABLE_OFFSET},
};

struct hi_clk_gate {
	uint32_t offset;
	uint32_t bit;
	struct regmap *regmap;
	uint32_t hwver;
	uint32_t rate;
};

static int hi_clk_gate_enable(struct clk *clk)
{
	struct hi_clk_gate *gate = dev_get_priv(clk->dev);
	uint32_t reg;

	if (gate == NULL)
		return -EINVAL;

	regmap_read(gate->regmap, gate->offset + g_clk_map[gate->hwver].clk_enable_offset, &reg);
	/* Writing 1 is enabled */
	reg |= BIT(gate->bit);
	return regmap_write(gate->regmap, gate->offset + g_clk_map[gate->hwver].clk_enable_offset, reg);
}

static int hi_clk_gate_disable(struct clk *clk)
{
	struct hi_clk_gate *gate = dev_get_priv(clk->dev);
	uint32_t reg;

	if (gate == NULL)
		return -EINVAL;

	regmap_read(gate->regmap, gate->offset + g_clk_map[gate->hwver].clk_disable_offset, &reg);
	/* OPTION0 Writing 1 is disabled, OPTION1 Writing 0 is disabled. */
	if (gate->hwver == CLK_OPTION0)
		reg |= BIT(gate->bit);
	else
		reg &= ~BIT(gate->bit);
	return regmap_write(gate->regmap, gate->offset + g_clk_map[gate->hwver].clk_disable_offset, reg);
}

static ulong hi_clk_get_rate(struct clk *clk)
{
	struct hi_clk_gate *gate = dev_get_priv(clk->dev);
	if (gate == NULL) {
		pr_warn("The clock rate cannot be obtained.");
		return 0;
	}

	if (gate->rate == 0)
		pr_warn("The clock rate is abnormal. The abnormal value is %u\n", gate->rate);

	return gate->rate;
}

static const struct clk_ops hi_clk_gate_ops = {
	.enable		= hi_clk_gate_enable,
	.disable	= hi_clk_gate_disable,
	.get_rate	= hi_clk_get_rate,
};

static const struct udevice_id hi_clk_id_table[] = {
	{
		.compatible = "hsan,clk-gate",
	},
	{}
};

static int hi_clk_probe(struct udevice *dev)
{
	int32_t ret;
	struct clk clk;
	ofnode node = dev_ofnode(dev);
	struct hi_clk_gate *priv = dev_get_priv(dev);
	if (priv == NULL)
		return -HI_RET_NULL_PTR;

	ret = ofnode_read_u32(node, "reg-offset", &priv->offset);
	if (ret != 0)
		return ret;

	ret = ofnode_read_u32(node, "bit", &priv->bit);
	if (ret != 0)
		return ret;

	if (ofnode_read_u32(dev_ofnode(dev->parent), "hwver", &priv->hwver) != 0)
		priv->hwver = CLK_DEFAULT_OPTION;

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	priv->regmap = syscon_node_to_regmap(dev_ofnode(dev->parent));
#else
	priv->regmap = syscon_node_to_regmap(dev_get_parent(dev)->node);
#endif
	if (IS_ERR(priv->regmap))
		return (int)PTR_ERR(priv->regmap);

	ret = clk_get_by_index(dev, 0, &clk);
	if (ret == 0)
		priv->rate = clk_get_rate(&clk);

	return 0;
}

U_BOOT_DRIVER(hi_clk_gate) = {
	.name = "hi_clk_gate",
	.id = UCLASS_CLK,
	.of_match = hi_clk_id_table,
	.ops = &hi_clk_gate_ops,
	.probe = hi_clk_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_clk_gate),
#else
	.priv_auto_alloc_size = sizeof(struct hi_clk_gate),
#endif
};
