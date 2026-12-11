/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes lib api
 */
#include <common.h>
#include <hi_comdef.h>
#include <hi_bit.h>
#include "hi_net_drv.h"
#include "ponlink_pub.h"

uint64_t hi_ponlink_divide_64bits(uint64_t a_input, uint32_t b)
{
	uint32_t ua;
	uint32_t offset = 0;
	uint64_t ret;
	uint64_t a = a_input;

	if (b == 0)
		return 0;

	while (a >> 0x20) {
		a = a >> 1;
		offset++;
	}

	ua = (uint32_t)a;
	ret = (uint64_t)(ua / b);
	ret = ret << offset;
	return ret;
}

void sdev_read(struct hi_serdes_dev *dev, uint32_t addr, uint32_t *data)
{
	if (dev != NULL && dev->base != NULL && data != NULL)
		*(data) = readl((void __iomem *)(dev->base + (addr << 1)));
	return;
}

void sdev_write(struct hi_serdes_dev *dev, uint32_t addr, uint32_t data)
{
	if (dev != NULL && dev->base != NULL)
		writel(data, (void __iomem *)(dev->base + (addr << 1)));
	return;
}

uint32_t hi_ponlink_reg_bits_read(struct hi_serdes_dev *dev,
				  uint32_t addr, uint32_t msb, uint32_t lsb)
{
	uint32_t reg = 0;
	uint32_t len = msb + 1 - lsb;
	if (lsb > msb || dev == NULL)
		return 0xffffffff;
	sdev_read(dev, addr, &reg);
	return hi_bits_get(reg, lsb, len);
}

void hi_ponlink_reg_bits_write(struct hi_serdes_dev *dev,
				uint32_t addr, uint32_t msb, uint32_t lsb, uint32_t data)
{
	uint32_t reg = 0;
	uint32_t len = msb + 1 - lsb;

	sdev_read(dev, addr, &reg);
	hi_bits_set(reg, lsb, len, data);
	sdev_write(dev, addr, reg);
	return;
}