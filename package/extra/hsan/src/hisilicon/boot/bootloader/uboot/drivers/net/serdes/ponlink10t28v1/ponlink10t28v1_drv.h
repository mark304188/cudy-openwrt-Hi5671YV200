/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes ponlink10t28v1 drv api
 */
#ifndef PONLINK10T28V1_DRV_H
#define PONLINK10T28V1_DRV_H

#include <reset.h>
#include "hi_serdes_drv.h"
#include "ponlink_pub.h"
#ifdef __cplusplus
extern "C" {
#endif

#define PATCH_VER_SIZE   20
#define PATCH_VER_OFFSET 0x20

struct hi_ponlink10t28v1_ds_info {
	uint32_t mode;
	struct hi_serdes_ds ds;
	uint32_t rx_invert;
	uint32_t tx_invert;

	/* clock config */
	struct hi_ds_div div;
	const struct hi_ds_clk *ds_clk;

	/* run status */
	int32_t phase[0x2]; /* eye phase num is 2 */
};

struct hi_ponlink10t28v1_total_info {
	struct hi_cmu_div cmu_div;
	const struct hi_cmu_clk *cmu_clk;
	struct hi_cs_div cs_div;
	const struct hi_cs_clk *cs_clk;

	/* ds info */
	struct hi_ponlink10t28v1_ds_info *ds_info;

	/* firmware */
	uint8_t patch_ver[PATCH_VER_SIZE + 1];
};

struct hi_ponlink10t28v1_dev {
	struct hi_serdes_dev dev;
	struct hi_ponlink10t28v1_total_info info;
	struct reset_ctl ahb_rst;
	struct reset_ctl macropwrdb_rst;
	struct reset_ctl grstb_rst;
	struct reset_ctl endb_ds_rst;
	struct reset_ctl endb_cs_rst;
	struct reset_ctl endb_cmu_rst;
	struct reset_ctl misc_mode_sel;
	struct reset_ctl gate_ahb_rst;
	const uint8_t *patch_data;
	uint32_t patch_len;
	uint64_t clk_in0;
};

#ifdef __cplusplus
}
#endif

#endif
