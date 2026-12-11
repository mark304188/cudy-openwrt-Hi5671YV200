/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: mmc partition parse file
 * Author: hsan
 * Create: 2022.07.05
 * History: 2022.07.05 hsan code restyle
 */

#include <common.h>
#include <hi_types.h>
#include <hi_comdef.h>
#ifdef CONFIG_MMC
#include <hi_errno.h>
#endif
#include <securec.h>
#include <malloc.h>
#include <mmc.h>
#include <linux/compat.h>

#include "hi_mmc_partition.h"

static LIST_HEAD(mmc_part_head_list);

struct hi_mmc_partition_list {
	struct list_head list;
	struct hi_mmc_partition *mmc_part;
};

struct hi_mmc_partition* hi_mmc_get_partition(const char *name)
{
	struct hi_mmc_partition_list *mmc_part_list = NULL;

	if (name == NULL)
		return NULL;

	list_for_each_entry(mmc_part_list, &mmc_part_head_list, list)
		if (strcmp(mmc_part_list->mmc_part->name, name) == 0)
			return mmc_part_list->mmc_part;

	return NULL;
}

#ifdef CONFIG_MMC
struct mmc *hi_init_mmc_dev(int dev, bool force_init)
{
	struct mmc *mmc;
	mmc = find_mmc_device(dev);
	if (!mmc) {
		pr_err("no mmc device at slot %x\n", dev);
		return NULL;
	}

	if (!mmc_getcd(mmc))
		force_init = true;

	if (force_init)
		mmc->has_init = 0;
	if (mmc_init(mmc))
		return NULL;

#ifdef CONFIG_BLOCK_CACHE
	struct blk_desc *bd = mmc_get_blk_desc(mmc);
	blkcache_invalidate(bd->if_type, bd->devnum);
#endif

	return mmc;
}
#else
struct mmc *hi_init_mmc_dev(int dev, bool force_init)
{
	return NULL;
}
#endif

#ifdef CONFIG_MMC
static int32_t hi_mmc_partition_parse(char **start, uint64_t *offset,
	uint64_t *size, char *name, const uint32_t len)
{
	char tag = 0;
	char *p = NULL;
	char *q = NULL;
	uint32_t name_len;
	char *index = *start;

	*size = ustrtoull(index, (char **)&index, 0);
	if (*size == 0)
		return HI_RET_FAIL;

	if (*index == '@') {
		index++;
		*offset = ustrtoull(index, (char **)&index, 0);
	}

	if (*index == '(')
		tag = ')';

	if (tag) {
		q = ++index;
		p = strchr(q, tag);
		if (p == NULL)
			return HI_RET_FAIL;

		name_len = p - q;
		if (name_len > HI_MMC_PARTITION_NAME_LEN)
			return HI_RET_FAIL;

		if (memcpy_s(name, len, q, name_len))
			return HI_RET_FAIL;
		name[name_len] = '\0';
		index = ++p;
	} else {
		q = NULL;
		name_len = HI_MMC_PARTITION_NAME_LEN;
	}

	if (*index == ',')
		++index;
	else
		return HI_RET_FAIL;

	*start = index;

	return HI_RET_SUCC;
}

static void hi_mmc_add_partition(uint32_t num, const struct hi_mmc_partition *partition)
{
	uint32_t i;
	struct hi_mmc_partition_list *mmc_part_list = NULL;

	for (i = 0; i < num; i++) {
		mmc_part_list = (struct hi_mmc_partition_list *)memalign(ARCH_DMA_MINALIGN,
				sizeof(struct hi_mmc_partition_list));
		if (mmc_part_list == NULL) {
				pr_err("mmc_part_list memalign err\n");
				return;
			}

		mmc_part_list->mmc_part = &partition[i];
		list_add(&mmc_part_list->list, &mmc_part_head_list);
	}
}

static int32_t hi_mmc_fill_partition(struct mmc *mmc, char **index, struct hi_mmc_partition *partition)
{
	int32_t ret;
	uint32_t id = 0;
	uint64_t offset = 0;
	uint64_t size;
	char name[HI_MMC_PARTITION_NAME_LEN] = {0};

	while (**index != '-') {
		ret = hi_mmc_partition_parse(index, &offset,
			&size, name, HI_MMC_PARTITION_NAME_LEN);
		if (ret) {
			pr_err("partition parse failed\r\n");
			return HI_RET_FAIL;
		}
		if (strcpy_s(partition[id].name, HI_MMC_PARTITION_NAME_LEN, name))
			return HI_RET_FAIL;
		if (offset) {
			partition[id].offset = offset;
		} else {
			if (id == 0)
				partition[id].offset = 0;
			else
				partition[id].offset =
					partition[id - 1].offset + partition[id - 1].size;
		}
		partition[id].size = size;
		id++;
	}

	if (**index == '-') {
		if (id == 0 || id > HI_MMC_PARTITION_MAX)
			pr_err("invalid cmdline partitition\r\n");
		if (strcpy_s(partition[id].name, sizeof(partition[id].name), "other"))
			return HI_RET_FAIL;
		partition[id].offset = partition[id - 1].offset + partition[id - 1].size;
		partition[id].size = mmc->capacity_user - partition[id].offset;
		id++;
	}

	hi_mmc_add_partition(id, partition);

	return HI_RET_SUCC;
}

int32_t hi_mmc_partition_init(void)
{
	char *index = NULL;
	const char *mmcids = env_get("mmcids");
	struct hi_mmc_partition *partition = NULL;
	struct mmc *mmc = NULL;
	int32_t ret;

	partition = kmalloc(sizeof(*partition) * HI_MMC_PARTITION_MAX, GFP_KERNEL);
	if (partition == NULL) {
		pr_err("malloc for mmc failed\r\n");
		return HI_RET_FAIL;
	}
	(void)memset_s(partition, sizeof(*partition) * HI_MMC_PARTITION_MAX, 0,
		sizeof(*partition) * HI_MMC_PARTITION_MAX);

	index = strchr(mmcids, ':');
	if (index == NULL) {
		pr_err("no partition found\r\n");
		return HI_RET_FAIL;
	}
	index++;

	mmc = hi_init_mmc_dev(0, false);
	if (mmc == NULL)
		return HI_RET_FAIL;

	ret = hi_mmc_fill_partition(mmc, &index, partition);
	if (ret)
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}
#endif
