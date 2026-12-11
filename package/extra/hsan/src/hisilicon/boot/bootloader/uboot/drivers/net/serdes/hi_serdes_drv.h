/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes drv api
 */

#ifndef HI_SERDES_DRV_H
#define HI_SERDES_DRV_H

#include "hi_serdes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define HI_PORT_MAX 4
#define HI_SDS_LANE_MAX 2

#define HI_NNI_MODE_NUM 16

enum hi_serdes_clk_sel {
	HI_SERDES_CLK_LOCAL = 0,
	HI_SERDES_CLK_JTF,
	HI_SERDES_CLK_BUTT
};

struct hi_serdes_data {
	uint64_t speed;  /* bps */
	uint32_t witdth; /* bit */
	uint32_t msb;
};

struct hi_serdes_ds {
	struct hi_serdes_data rx;
	struct hi_serdes_data tx;
	enum hi_serdes_clk_sel tx_clk_sel;
	uint32_t track;
	bool sym;
};

struct hi_serdes_dev;
struct hi_serdes_drv {
	int32_t (*serdes_init)(struct hi_serdes_dev *dev, uint32_t ds, enum hi_serdes_mode mode,
			       const struct hi_serdes_ds *attr);
};


struct hi_serdes_mode_cfg {
	void __iomem *base;
	uint32_t mask;
	int32_t num;
	uint32_t mode[HI_NNI_MODE_NUM];
	const char** mode_name;
};

struct hi_serdes_dev {
	void __iomem *base;
	uint32_t hwver;
	struct hi_serdes_mode_cfg mode;
	uint32_t port[HI_PORT_MAX];
	uint32_t ds[HI_PORT_MAX];
	uint32_t ds_num;
	struct hi_serdes_drv drv;
	struct udevice *udev;
};

void hi_serdes_register(struct hi_serdes_dev *dev, struct hi_net_mii_priv *mii_dev);

#ifdef __cplusplus
}
#endif

#endif
