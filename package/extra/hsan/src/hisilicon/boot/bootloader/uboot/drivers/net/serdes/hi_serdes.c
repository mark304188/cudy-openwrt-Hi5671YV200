/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes api
 */
#include <common.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include "securec.h"
#include "hi_errno.h"
#include "hi_net_drv.h"
#include "hi_serdes_drv.h"

#define SDS_DEV_MAX 3

struct hi_serdes_ds_data {
	enum hi_serdes_mode mode;
	struct hi_serdes_ds ds;
};

struct hi_serdes_attr {
	uint32_t port_en[HI_PORT_MAX];
	enum hi_serdes_mode mode[HI_PORT_MAX];
	struct hi_net_mii_priv *mii_dev;
	struct hi_serdes_dev *dev;
};

struct hi_serdes_record {
	struct hi_serdes_attr attr[SDS_DEV_MAX];
};

static struct hi_serdes_record g_serdes_record = {0};
static const struct hi_serdes_ds_data g_ds_data[] = {
	{
		HI_GE_1G1G,
		{{125000000, 10, HI_FALSE}, {125000000, 10, HI_FALSE}, HI_SERDES_CLK_LOCAL, HI_FALSE, HI_TRUE},
	},
	{
		HI_GE_2D5G2D5G,
		{{312500000, 10, HI_FALSE}, {312500000, 10, HI_FALSE}, HI_SERDES_CLK_LOCAL, HI_FALSE, HI_TRUE},
	},
};
static const char *g_serdes_mode_strs[] = HI_SERDES_MODE_STRS;

static int32_t hi_serdes_get_record_id(enum hi_dp_port port)
{
	int32_t i, j;
	struct hi_serdes_record *record = &g_serdes_record;

	for (i = 0; i < SDS_DEV_MAX; i++) {
		if (record->attr[i].dev == NULL)
			continue;
		for (j = 0; j < record->attr[i].dev->ds_num; ++j) {
			if (record->attr[i].dev->port[j] == port)
				return i;
		}
	}
	pr_err("serdes port(%u) not exist\n", port);
	return -HI_RET_FAIL;
}

static struct hi_serdes_attr *hi_serdes_attr_get(enum hi_dp_port port)
{
	int32_t id;

	id = hi_serdes_get_record_id(port);
	if (id < 0)
		return NULL;
	return &g_serdes_record.attr[id];
}

static const struct hi_serdes_ds_data *hi_serdes_ds_data_get(enum hi_serdes_mode mode)
{
	uint32_t i;
	uint32_t max = hi_array_size(g_ds_data);

	for (i = 0; i < max; i++) {
		if (g_ds_data[i].mode == mode)
			return &g_ds_data[i];
	}
	return NULL;
}

static void hi_niimode_config(struct hi_serdes_dev *dev, enum hi_serdes_mode mode)
{
	uint32_t i;
	uint32_t reg;
	struct hi_serdes_mode_cfg *cfg = &dev->mode;

	if (mode >= HI_PON_MODE_BUTT)
		return;
	if (cfg->base == NULL)
		return;
	reg = readl(cfg->base);
	for (i = 0; i < cfg->num; i++) {
		if (strcmp(cfg->mode_name[i], g_serdes_mode_strs[mode]))
			continue;
		reg = (~cfg->mask & reg) | cfg->mode[i];
		break;
	}
	writel(reg, cfg->base);
	return;
}

static void hi_serdes_eth_config(struct udevice *udev, int speed, int duplex)
{
	int32_t ret;
	enum hi_serdes_mode mode = HI_GE_1G1G;

	if (speed == SPEED_2500)
		mode = HI_GE_2D5G2D5G;
	ret = hi_serdes_init(0, mode);
	if (ret < 0)
		dev_err(udev, "dev init mode %d err\n", mode);
	return;
}

int32_t hi_serdes_init(enum hi_dp_port port, enum hi_serdes_mode mode)
{
	struct hi_serdes_attr *attr;
	const struct hi_serdes_ds_data *ds_data;
	int32_t i;
	int32_t ret = 0;

	ds_data = hi_serdes_ds_data_get(mode);
	if (ds_data == NULL)
		return -HI_RET_FAIL;
	attr = hi_serdes_attr_get(port);
	if (attr == NULL)
		return -HI_RET_FAIL;
	hi_niimode_config(attr->dev, mode);

	for (i = 0; i < attr->dev->ds_num; i++) {
		if (port == attr->dev->port[i]) {
			attr->port_en[i] = 1;
			attr->mode[i] = mode;
			if (attr->dev->drv.serdes_init == NULL)
				return -HI_RET_NULL_PTR;
			ret = attr->dev->drv.serdes_init(attr->dev, attr->dev->ds[i], mode, &ds_data->ds);
			if (ret != HI_RET_SUCC)
				pr_err("port=%u mode=%u pon serdes_init function fail\n", port, mode);
			break;
		}
	}
	if (ret != HI_RET_SUCC)
		return -HI_RET_FAIL;
	pr_info("port=%u mode=%u pon serdes_init function succ\n", port, mode);
	return HI_RET_SUCC;
}

void hi_serdes_register(struct hi_serdes_dev *dev, struct hi_net_mii_priv *mii_dev)
{
	uint32_t i;
	struct hi_serdes_record *record = &g_serdes_record;
	for (i = 0; i < SDS_DEV_MAX; i++) {
		if (record->attr[i].dev == NULL) {
			record->attr[i].dev = dev;
			record->attr[i].mii_dev = mii_dev;
			mii_dev->config = hi_serdes_eth_config;
			return;
		}
	}
	return;
}
