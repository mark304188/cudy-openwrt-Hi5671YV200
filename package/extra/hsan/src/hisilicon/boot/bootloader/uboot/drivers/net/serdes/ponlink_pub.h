/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes lib api
 */

#ifndef PONLINK_PUB_H
#define PONLINK_PUB_H

#include "hi_types.h"
#include "hi_serdes_drv.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct hi_cmu_div {
	uint32_t ni;
	uint32_t nf;
	uint32_t div1;
	uint32_t div2;
	uint32_t fcw;
	uint32_t iir;
};

struct hi_cmu_clk {
	uint64_t inclk; /* refclk */
	struct hi_cmu_div div;
	uint64_t outclk; /* rcdclk */
};

struct hi_cs_div {
	uint32_t clk_sel;  /* ref sel */
	uint32_t ni;
	uint32_t nf;
	uint32_t m;
	uint32_t k;
	uint32_t r; /* 12t12 add, 10t28 default 0 */
};

struct hi_cs_clk {
	uint64_t inclk; /* refclk / rcdclk */
	struct hi_cs_div div;
	uint64_t outclk; /* hsclk */
};

struct hi_ds_div {
	/**< TX */
	uint32_t t1;
	uint32_t t2;
	uint32_t p;
	uint32_t tx_witdth;
	uint32_t tx_rate;
	uint32_t a;

	/**< RX */
	uint32_t rx_witdth;
	uint32_t rx_rate;
};

struct hi_ds_clk {
	uint64_t inclk; /* hsclk */
	struct hi_ds_div div;
	uint32_t mode;
};

uint64_t hi_ponlink_divide_64bits(uint64_t a_input, uint32_t b);

void sdev_read(struct hi_serdes_dev *dev, uint32_t addr, uint32_t *data);
void sdev_write(struct hi_serdes_dev *dev, uint32_t addr, uint32_t data);

uint32_t hi_ponlink_reg_bits_read(struct hi_serdes_dev *dev, uint32_t addr, uint32_t msb, uint32_t lsb);
void hi_ponlink_reg_bits_write(struct hi_serdes_dev *dev, uint32_t addr, uint32_t msb, uint32_t lsb, uint32_t data);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
