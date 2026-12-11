/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: mdio driver
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */
#include <common.h>
#include <dm.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "hi_crg.h"
#include "hi_errno.h"
#include "hi_net_drv.h"
#include "hi_register.h"
#include "hi_bit.h"
#include "securec.h"
#include "hi_mdio.h"

static int hi_mdio_idle(struct mii_dev *bus)
{
	void __iomem *base = NULL;
	unsigned int offset;
	unsigned int status;
	unsigned int cnt;
	struct hi_mdio_ge_status *ge_status = NULL;

	if (bus == NULL)
		return -ENXIO;

	base = bus->priv;
	offset = HI_MDIO_GE_STATUS_OFFSET;
	ge_status = (struct hi_mdio_ge_status *)&status;

	for (cnt = 0; cnt < HI_MDIO_TIME; cnt++) {
		hi_reg_read(base + offset, status);
		/* mdio is idle */
		if (ge_status->ge_mdio_curr_st == 0)
			return 0;
	}

	return -ETIMEDOUT;
}

static int hi_mdio_done(struct mii_dev *bus)
{
	void __iomem *base = NULL;
	unsigned int offset;
	unsigned int status;
	unsigned int cnt;
	struct hi_mdio_ge_int_st *ge_status = NULL;

	if (bus == NULL)
		return -ENXIO;

	base = bus->priv;
	offset = HI_MDIO_GE_INT_ST_OFFSET;
	ge_status = (struct hi_mdio_ge_int_st *)&status;

	for (cnt = 0; cnt < HI_MDIO_TIME; cnt++) {
		hi_reg_read(base + offset, status);

		/* mdio done reading or writing */
		if ((ge_status->ge_rd_phy_int | ge_status->ge_wr_phy_int) != 0) {
			hi_reg_write(base + offset, status);
			return 0;
		}
	}

	return -ETIMEDOUT;
}

static void mdio_set_mode(const struct mii_dev *bus, int mode)
{
	void __iomem *base = bus->priv;
	struct hi_mdio_mode_cfg mode_cfg;

	hi_net_read32(base + HI_MDIO_MODE_CFG_OFFSET, &mode_cfg);
	mode_cfg.mdio_mode_sel = (uint32_t)mode & HI_BITMASK_LOW01;
	if (mode == MDIO_MODE_CLAUSE_22)
		mode_cfg.clk_div = MDIO_RATE_2P5MHZ;
	else
		mode_cfg.clk_div = MDIO_RATE_10MHZ;
	hi_net_write32(base + HI_MDIO_MODE_CFG_OFFSET, mode_cfg);
}

/* C45 */
static int mdio_wait_ready_c45(const struct mii_dev *bus)
{
	struct hi_mdio_xge_status xge_status;
	int i;
	void __iomem *base = bus->priv;

	for (i = 0; i < HI_MDIO_TIME; i++) {
		hi_net_read32(base + HI_MDIO_XGE_STATUS_OFFSET, &xge_status);
		if (xge_status.xge_sm_curr_st == 0)
			return 0;
	}
	return -ETIMEDOUT;
}

static int mdio_wait_done_c45(const struct mii_dev *bus)
{
	u32 xge_int_st;
	int i;
	void __iomem *base = bus->priv;

	for (i = 0; i < HI_MDIO_TIME; i++) {
		hi_reg_read(base + HI_MDIO_XGE_INT_ST_OFFSET, xge_int_st);
		xge_int_st &= 0xf;
		if (xge_int_st) {
			hi_reg_write(base + HI_MDIO_XGE_INT_ST_OFFSET, xge_int_st);
			return 0;
		}
	}
	return -ETIMEDOUT;
}

static void mdio_ctrl_write_c45(const struct mii_dev *bus, u32 op, int prtad,
				   int devad, u16 data)
{
	void __iomem *base = bus->priv;
	struct hi_mdio_xge_ctrl xge_ctrl;

	hi_net_read32(base + HI_MDIO_XGE_CTRL_OFFSET, &xge_ctrl);
	xge_ctrl.xge_prtad = (uint32_t)prtad;
	xge_ctrl.xge_devad = (uint32_t)devad;
	xge_ctrl.xge_addr_data = data;
	xge_ctrl.xge_op = op;
	xge_ctrl.mdio_xge_cpu_req = 1;
	hi_net_write32(base + HI_MDIO_XGE_CTRL_OFFSET, xge_ctrl);
	return;
}

static int c45_read(struct mii_dev *bus, int addr, int devad, int reg)
{
	int ret;
	void __iomem *base = bus->priv;
	struct hi_mdio_xge_cpu_rdata cpu_rdata;

	ret = mdio_wait_ready_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus is busy\n", bus->name);
		return ret;
	}

	mdio_ctrl_write_c45(bus, XGE_WRITE_ADDR, addr, devad, reg);
	ret = mdio_wait_done_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus hasn't done reading\n", bus->name);
		return ret;
	}

	mdio_ctrl_write_c45(bus, XGE_READ_DATA, addr, devad, reg);
	ret = mdio_wait_done_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus hasn't done reading\n", bus->name);
		return ret;
	}
	hi_net_read32(base + HI_MDIO_XGE_CPU_RDATA_OFFSET, &cpu_rdata);
	return cpu_rdata.xge_cpu_rdata;
}

static int hi_mdio_read(struct mii_dev *bus, int addr, int devad, int reg)
{
	int ret;
	int stat;
	void __iomem *base = NULL;
	unsigned int offset;
	unsigned int val;
	struct hi_mdio_ge_ctrl *ctrl = NULL;
	unsigned int reg_val = (unsigned int)reg;
	int mmd;

	if (bus == NULL)
		return -ENXIO;
	
	if ((MII_ADDR_C45 & reg_val) || devad > 0) {
		mmd = (MII_ADDR_C45 & reg_val) ? ((reg_val >> MII_DEVADDR_C45_SHIFT) & 0x1f) : devad;
		mdio_set_mode(bus, MDIO_MODE_CLAUSE_45);
		return c45_read(bus, addr, mmd, reg_val & MII_REGADDR_C45_MASK);
	}
	mdio_set_mode(bus, MDIO_MODE_CLAUSE_22);

	if ((addr > HI_MDIO_PHY_MAX_NUM) || (reg > HI_MDIO_REG_MAX_NUM))
		return -EINVAL;

	base = bus->priv;
	ret = hi_mdio_idle(bus);
	if (ret != 0)
		return ret;

	ctrl = (struct hi_mdio_ge_ctrl *)&val;
	val = 0;
	ctrl->ge_phy_addr = (uint32_t)addr;
	ctrl->ge_reg_addr = (uint32_t)reg;
	/* mdio read */
	ctrl->ge_op_code = 0;
	/* enable mdio read or write */
	ctrl->mdio_ge_cpu_req = 1;
	offset = HI_MDIO_GE_CTRL_OFFSET;
	hi_reg_write(base + offset, val);

	ret = hi_mdio_done(bus);
	if (ret != 0)
		return ret;

	ret = hi_mdio_idle(bus);
	if (ret != 0)
		return ret;

	offset = HI_MDIO_GE_CPU_RDATA_OFFSET;

	hi_reg_read(base + offset, stat);
	return stat;
}

static int c45_write(struct mii_dev *bus, int addr, int devad, int reg, u16 value)
{
	int ret;

	ret = mdio_wait_ready_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus is busy\n", bus->name);
		return ret;
	}

	mdio_ctrl_write_c45(bus, XGE_WRITE_ADDR, addr, devad, reg);
	ret = mdio_wait_done_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus hasn't done writing\n", bus->name);
		return ret;
	}

	mdio_ctrl_write_c45(bus, XGE_WRITE_DATA, addr, devad, value);
	ret = mdio_wait_done_c45(bus);
	if (ret) {
		pr_err("%s MDIO bus hasn't done writing\n", bus->name);
		return ret;
	}
	return 0;
}

static int hi_mdio_write(struct mii_dev *bus, int addr, int devad, int reg, u16 value)
{
	int ret;
	void __iomem *base = NULL;
	unsigned int offset;
	unsigned int val;
	struct hi_mdio_ge_ctrl *ctrl = NULL;
	uint32_t reg_val = (uint32_t)reg;
	int mmd;

	if (bus == NULL)
		return -ENXIO;

	if ((MII_ADDR_C45 & reg_val) || devad > 0) {
		mdio_set_mode(bus, MDIO_MODE_CLAUSE_45);
		mmd = (MII_ADDR_C45 & reg_val) ? ((reg_val >> MII_DEVADDR_C45_SHIFT) & 0x1f) : devad;
		return c45_write(bus, addr, mmd, reg_val & MII_REGADDR_C45_MASK, value);
	}

	mdio_set_mode(bus, MDIO_MODE_CLAUSE_22);

	if ((addr > HI_MDIO_PHY_MAX_NUM) || (reg > HI_MDIO_REG_MAX_NUM))
		return -EINVAL;

	base = bus->priv;
	ret = hi_mdio_idle(bus);
	if (ret != 0)
		return ret;

	ctrl = (struct hi_mdio_ge_ctrl *)&val;
	val = 0;
	ctrl->ge_phy_addr = (uint32_t)addr;
	ctrl->ge_reg_addr = (uint32_t)reg;
	ctrl->ge_phy_wdata = value;
	/* mdio write */
	ctrl->ge_op_code = 1;
	/* enable mdio read or write */
	ctrl->mdio_ge_cpu_req = 1;

	offset = HI_MDIO_GE_CTRL_OFFSET;
	hi_reg_write(base + offset, val);

	return hi_mdio_done(bus);
}

static void hi_mdio_init(struct mii_dev *bus)
{
	unsigned int value = 0;
	struct hi_mdio_mode_cfg *cfg = NULL;

	cfg = (struct hi_mdio_mode_cfg *)&value;
	cfg->clk_div = HI_MDIO_BAUD_RATE_2P5M;
	cfg->mdio_ta_sel = 0;   /* 0: standard protocol PHY */
	cfg->mdio_mdc_oe_n = 0; /* 0: output enable, output mdc to PHY */
	cfg->mdio_mode_sel = 0; /* 0: GE mode */

	hi_reg_write(bus->priv + HI_MDIO_MODE_CFG_OFFSET, value);
	return;
}

static int32_t hi_phy_clk_init(struct udevice *dev)
{
	int32_t ret, size;
	uint32_t value;
	void __iomem *base;
	struct hi_mdio_clk_sel clk;
	ofnode dp_node = dev_ofnode(dev);

	size = ofnode_read_size(dp_node, "phy_clk_src");
	if (size <= 0)
		return HI_RET_SUCC;
	if (size != sizeof(clk)) {
		pr_err("phy_clk_src size err\n");
		return -EINVAL;
	}

	ret = ofnode_read_u32_array(dp_node, "phy_clk_src", (uint32_t *)(uintptr_t)&clk, sizeof(clk) / sizeof(uint32_t));
	if (ret) {
		pr_err("get phy_clk_src err\n");
		return ret;
	}

	base = map_physmem(clk.reg, sizeof(uint32_t), MAP_NOCACHE);
	if (base == NULL) {
		pr_err("ioremap err\n");
		return -EINVAL;
	}

	hi_reg_read(base, value);
	value = ((~clk.mask) & value) | clk.value;
	hi_reg_write(base, value);
	unmap_physmem(base, MAP_NOCACHE);
	return HI_RET_SUCC;
}

static int hi_mdio_probe(struct udevice *dev)
{
	struct hi_net_mdio_priv *priv = dev_get_priv(dev);
	int ret;
	const char *node_name = NULL;

	if (priv == NULL) {
		dev_err(dev, "%s priv is null.\n", dev->name);
		return -EPERM;
	}
	priv->bus = mdio_alloc();
	if (priv->bus == NULL)
		return -ENXIO;

	priv->bus->priv = dev_remap_addr(dev);
	if (priv->bus->priv == NULL) {
		dev_err(dev, "%s mdio reg remap err\n", dev->name);
		return -EPERM;
	}
	priv->bus->read = hi_mdio_read;
	priv->bus->write = hi_mdio_write;
	node_name = ofnode_get_name(dev_ofnode(dev));
	if (node_name != NULL) {
		if (strcpy_s(priv->bus->name, sizeof(priv->bus->name), node_name) != EOK) {
			dev_err(dev, "strcpy failed\n");
			return -EPERM;
		}
	} else {
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
		ret = snprintf_s(priv->bus->name, sizeof(priv->bus->name), sizeof(priv->bus->name) - 1, "eth%d", dev->seq_);
#else
		ret = snprintf_s(priv->bus->name, sizeof(priv->bus->name), sizeof(priv->bus->name) - 1, "eth%d", dev->seq);
#endif
		if (ret < 0)
			return ret;
	}
	dev_err(dev, "mdio_register  %s\n", priv->bus->name);
	ret = mdio_register(priv->bus);
	if (ret)
		return ret;

	/* config mdio mode */
	hi_mdio_init(priv->bus);
	return 0;
}

static int hi_mdio_bind(struct udevice *dev)
{
	int ret;
	ret = hi_phy_clk_init(dev);
	if (ret)
		return ret;
	hi_net_dev_register(dev, HI_NET_MDIO);
	return 0;
}

static const struct udevice_id hi_mdio_ids[] = {
	{ .compatible = "hsan,mdio" },
	{ }
};

U_BOOT_DRIVER(mdio_bus) = {
	.name = "mdio_bus",
	.id = UCLASS_NOP,
	.of_match = hi_mdio_ids,
	.probe = hi_mdio_probe,
	.bind = hi_mdio_bind,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_net_mdio_priv),
#else
	.priv_auto_alloc_size = sizeof(struct hi_net_mdio_priv),
#endif
};
