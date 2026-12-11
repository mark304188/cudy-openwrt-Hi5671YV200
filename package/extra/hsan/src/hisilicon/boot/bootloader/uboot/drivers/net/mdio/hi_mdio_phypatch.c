/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: Hisilicon Mdio phy patch
 * Author: hsan
 * Create: 2024-7-1
 * History: 2024-7-1
 */

#include <asm-generic/gpio.h>
#include <linux/mdio.h>
#include <linux/delay.h>
#include "hi_errno.h"
#include "hi_net_drv.h"

#define HI_PHY_GPIO_DELAY 100
#define PHY_CONFIG_ARRAY_MAX 32

static void phy_pre_config_gpio(ofnode node, struct gpio_desc *gpio)
{
	uint32_t reset_assert_delay;
	uint32_t reset_deassert_delay;
	uint32_t gpio_val;

	if (ofnode_read_u32(node, "pre-assert-ms", &reset_assert_delay) != 0)
		reset_assert_delay = HI_PHY_GPIO_DELAY;
	if (ofnode_read_u32(node, "pre-deassert-ms", &reset_deassert_delay) != 0)
		reset_deassert_delay = HI_PHY_GPIO_DELAY;
	if (ofnode_read_u32(node, "pre-assert-val", &gpio_val) != 0)
		gpio_val = 1;
	dm_gpio_set_value(gpio, (int32_t)(gpio_val & 1));
	mdelay(reset_assert_delay);
	dm_gpio_set_value(gpio, (int32_t)(~gpio_val & 1));
	mdelay(reset_deassert_delay);
}

static void pre_phyreg_init(ofnode node, struct mii_dev *bus, int32_t phyad)
{
	uint32_t phy_addr[PHY_CONFIG_ARRAY_MAX];
	uint32_t phy_val[PHY_CONFIG_ARRAY_MAX];
	uint32_t i, arr_size;
	int32_t addr_size, val_size;

	addr_size = ofnode_read_size(node, "pre-addr");
	if (addr_size < 0)
		return;
	val_size = ofnode_read_size(node, "pre-val");
	if (val_size < 0)
		return;
	if (addr_size != val_size) {
		pr_err("invalid size of pre-addr %d and pre-val %d\n", addr_size, val_size);
		return;
	}
	arr_size = (uint32_t)(addr_size / sizeof(uint32_t));
	if (ofnode_read_u32_array(node, "pre-addr", phy_addr, arr_size) != 0)
		return;
	if (ofnode_read_u32_array(node, "pre-val", phy_val, arr_size) != 0)
		return;
	for (i = 0; i < arr_size; ++i) {
		bus->write(bus, phyad, MDIO_DEVAD_NONE, phy_addr[i], phy_val[i]);
	}
}

static int vendor_id_match(ofnode node, struct mii_dev *bus, int phyad)
{
	uint32_t phy_addr[PHY_CONFIG_ARRAY_MAX] = {0};
	uint32_t phy_val[PHY_CONFIG_ARRAY_MAX] = {0};
	uint32_t i, arr_size;
	int32_t addr_size, val_size, bus_val;

	addr_size = ofnode_read_size(node, "vendor-addr");
	if (addr_size < 0)
		return -HI_RET_FAIL;

	val_size = ofnode_read_size(node, "vendor-value");
	if (val_size < 0 || addr_size != val_size)
		return -HI_RET_FAIL;

	arr_size = (uint32_t)(addr_size / sizeof(uint32_t));
	if (ofnode_read_u32_array(node, "vendor-addr", phy_addr, arr_size) != 0) {
		pr_err("vendor_id_match vendor-addr\n");
		return -HI_RET_FAIL;
	}

	if (ofnode_read_u32_array(node, "vendor-value", phy_val, arr_size) != 0) {
		pr_err("vendor_id_match vendor-value\n");
		return -HI_RET_FAIL;
	}

	for (i = 0; i < arr_size; ++i) {
		bus_val = bus->read(bus, phyad, MDIO_DEVAD_NONE, phy_addr[i]);
		if (phy_val[i] != (uint32_t)bus_val) {
			pr_err("bus val not match[%u] %#x, bus read %#x\n", i, phy_val[i], bus_val);
			return -HI_RET_FAIL;
		}
	}
	return HI_RET_SUCC;
}

void hi_mdio_precfg_phy(struct mii_dev *bus, ofnode mdio_node)
{
	ofnode child;
	struct gpio_desc gpio;
	uint32_t phyad;
	int32_t ret = 0;

	ofnode_for_each_subnode(child, mdio_node) {
		if (ofnode_read_u32(child, "reg", &phyad) != 0)
			continue;
		if (phyad < 0 || phyad >= PHY_MAX_ADDR)
			continue;
		ret = gpio_request_by_name_nodev(child, "pre-reset", 0, &gpio, GPIOD_IS_OUT);
		if (dm_gpio_is_valid(&gpio))
			phy_pre_config_gpio(child, &gpio);

		if (ret)
			continue;

		if (vendor_id_match(child, bus, phyad) == HI_RET_SUCC)
			pre_phyreg_init(child, bus, phyad);
	}
}
