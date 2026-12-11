/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2023. All rights reserved.
 * Description: get reset info driver
 * Author: hsan
 * Create: 2021-7-1
 * History: 2021-7-1
 * History: 2023-12-12 bugfix
 */

#include <common.h>
#include <dm.h>
#include <hi_comdef.h>
#include <hi_types.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/devres.h>
#include <linux/compat.h>
#endif
#include <hi_register.h>
#include <hi_errno.h>
#include "hi_get_rstinfo.h"

#define HARD_RST_TYPE 0x3
#define SAFE_HARD_RST_TYPE 0x4
#define SET_BIT 1

struct hi_rstinfo_priv {
	uintptr_t rstinfo_addr;
	uintptr_t record_addr;
	uint32_t info_num;
	uint32_t *mask;
	uint32_t *offset;
	uint32_t *type;
	uint32_t map_type;
	uint32_t hw_version;
	uint32_t reset_bit_mask;
	uint32_t watch_dog_reset_val;
	uint32_t key_press_reset_val;
};

static char *g_hard_rstinfo_map[][HI_MAX_HARD_RSTINFO_MAP_COUNT] = {
	{"Power-on reset for internal POR circuit timing",
	"Power-on or SYS_RESET_N pin reset",
	"Hardware watchdog reset",
	"Power-off reset",
	"Global soft reset"},
	{"Chip not support this state",
	"Not safe hardware watchdog reset",
	"Global soft reset",
	"Safe hardware watchdog reset",
	"Key press reset",
	"Wifi watchdog reset",
	"Dyinggasp reset",
	"Power-on reset for internal POR circuit timing"}};

static char *g_soft_rstinfo_map[] = {
	"Hard reset",
	"Linux reboot cmd to reset",
	"Uboot reset cmd to reset",
	"Software watchdog or panic reset"};

static char *g_cpu_rst_name[] = {"Aon", "Dsp1", "Dsp0", "Hard", "Safe Hard"};

static bool hi_rstinfo_is_soft_reset(uint32_t rstinfo, rstinfo_reg reg_value,
	const struct hi_rstinfo_priv *priv, uint32_t index)
{
	if ((priv->type[index] != HARD_RST_TYPE) && (priv->type[index] != SAFE_HARD_RST_TYPE))
		return true;

	if ((rstinfo != priv->watch_dog_reset_val) && (rstinfo != priv->key_press_reset_val))
		return true;

	if (reg_value.bits.hard_dog_or_key_rst != SET_BIT)
		return true;

	return false;
}

static int32_t hi_rstinfo_probe(struct udevice *dev)
{
	uint32_t index;
	uint32_t rstinfo;
	rstinfo_reg reg_value;
	struct hi_rstinfo_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return 0;

	hi_reg_read(priv->record_addr, reg_value.val);
	for (index = 0; index < priv->info_num; index++) {
		hi_reg_read(priv->rstinfo_addr, rstinfo);
		rstinfo = (rstinfo & priv->mask[index]) >> priv->offset[index];

		if (hi_rstinfo_is_soft_reset(rstinfo, reg_value, priv, index) == false)
			reg_value.bits.soft_rst = 0;

		if (priv->type[index] == HARD_RST_TYPE)
			reg_value.bits.hard_rst = rstinfo & priv->reset_bit_mask;

		if (!((priv->type[index] == HARD_RST_TYPE) && (reg_value.bits.soft_rst != 0)))
			printf("%s %s\n", g_cpu_rst_name[priv->type[index]], g_hard_rstinfo_map[priv->map_type][rstinfo]);
	}

	reg_value.bits.hard_dog_or_key_rst = SET_BIT;
	hi_reg_write(priv->record_addr, reg_value.val);
	if (reg_value.bits.soft_rst)
		printf("Reset Info: %s\n", g_soft_rstinfo_map[reg_value.bits.soft_rst]);

	return 0;
}

static int32_t hi_rstinfo_ofdata_to_platdata(struct udevice *dev)
{
	int32_t size;
	uint32_t offset;
	int32_t ret;
	struct hi_rstinfo_priv *priv = dev_get_priv(dev);
	ofnode rstinfo_node = dev_ofnode(dev);

	priv->rstinfo_addr = devfdt_get_addr_index(dev, 0);
	if (priv->rstinfo_addr == 0)
		return -ENOMEM;

	ret = ofnode_read_u32(rstinfo_node, "reg-offset", &offset);
	if (ret != 0)
		return ret;
	priv->rstinfo_addr += offset;

	ret = ofnode_read_u32(rstinfo_node, "record_addr", &offset);
	if (ret != 0)
		return ret;
	priv->record_addr = (uintptr_t)offset;
	if (priv->record_addr == 0)
		return -ENOMEM;

	size = ofnode_read_size(rstinfo_node, "rstinfo-mask");
	if (size < 0) {
		printf("%s failed to parse \"rstinfo-mask\" property", ofnode_get_name(rstinfo_node));
		return -ENOMEM;
	}

	priv->hw_version = ofnode_read_u32_default(rstinfo_node, "hwver", RSTINFO_HWVER_1_0);
	if (priv->hw_version == RSTINFO_HWVER_1_0) {
		priv->map_type = 0;
		priv->reset_bit_mask = HW_VERSION_1_RESET_BIT_MASK;
		priv->watch_dog_reset_val = HW_VERSION_1_WATCH_DOG_RESET_VALUE;
	} else if (priv->hw_version == RSTINFO_HWVER_2_0) {
		priv->map_type = 1;
		priv->reset_bit_mask = HW_VERSION_2_RESET_BIT_MASK;
		priv->watch_dog_reset_val = HW_VERSION_2_WATCH_DOG_RESET_VALUE;
		priv->key_press_reset_val = HW_VERSION_2_KEY_PRESS_RESET_VALUE;
	}

	priv->info_num = (uint32_t)(size / sizeof(uint32_t));
	if (size != 0) {
		priv->mask = devm_kzalloc(dev, sizeof(*priv->mask) * priv->info_num, GFP_KERNEL);
		priv->offset = devm_kzalloc(dev, sizeof(*priv->offset) * priv->info_num, GFP_KERNEL);
		priv->type = devm_kzalloc(dev, sizeof(*priv->type) * priv->info_num, GFP_KERNEL);
	}

	if ((priv->mask == NULL) || (priv->offset == NULL) || (priv->type == NULL))
		return -ENOMEM;

	ofnode_read_u32_array(rstinfo_node, "rstinfo-mask", &priv->mask[0], priv->info_num);
	ofnode_read_u32_array(rstinfo_node, "rstinfo-offset", &priv->offset[0], priv->info_num);
	ofnode_read_u32_array(rstinfo_node, "rstinfo-type", &priv->type[0], priv->info_num);

	return 0;
}

int32_t hi_initr_rstinfo(void)
{
	int32_t ret;
	ofnode node;
	struct udevice *dev = NULL;

	node = ofnode_by_compatible(ofnode_null(), "hsan,rstinfo");
	if (!ofnode_valid(node)) {
		printf("not find 'hsan,rstinfo' node\n");
		return HI_RET_FAIL;
	}

	ret = uclass_get_device_by_ofnode(UCLASS_SYSCON, node, &dev);
	if ((ret != 0) || (dev == NULL))
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}

static const struct udevice_id hi_rstinfo_ids[] = {
	{ .compatible = "hsan,rstinfo" },
	{}
};

U_BOOT_DRIVER(hi_get_rstinfo) = {
	.name = "hi_rstinfo",
	.id = UCLASS_SYSCON,
	.of_match = hi_rstinfo_ids,
	.probe = hi_rstinfo_probe,

#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_rstinfo_priv),
	.of_to_plat = hi_rstinfo_ofdata_to_platdata,
#else
	.priv_auto_alloc_size = sizeof(struct hi_rstinfo_priv),
	.ofdata_to_platdata = hi_rstinfo_ofdata_to_platdata,
#endif
};
