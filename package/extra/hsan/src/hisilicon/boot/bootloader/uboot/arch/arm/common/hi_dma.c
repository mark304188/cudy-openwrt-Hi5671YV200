/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: DMA coherent driver
 * Author: hsan
 * Create: 2013-02-19
 * History: 2019-1-29 hsan code restyle
 */

#include <common.h>
#include <cpu_func.h>
#include <securec.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <asm/cache.h>
#endif
#include <hi_types.h>
#include <hi_dma.h>

void *hi_dma_alloc_coherent(void *devinfo, uint32_t size, dma_addr_t *handle, uint32_t flag)
{
	void *virt = kmalloc((size_t)size, (int)flag);
	if (virt == NULL)
	return NULL;

	*((uintptr_t *)handle) = hi_virt_to_dma((uintptr_t)virt);

	return virt;
}

void hi_dma_free_coherent(void *devinfo, uint32_t size, const void *cpu_addr, dma_addr_t handle)
{
	kfree(cpu_addr);
}

dma_addr_t hi_dma_map_single(void *devinfo, const void *cpu_addr,
	uint32_t size, enum hi_dma_data_direction dir)
{
	uintptr_t dmaaddr = hi_virt_to_dma((uintptr_t)cpu_addr);
	uint32_t sz = size;

	sz = ALIGN(sz, ARCH_DMA_MINALIGN);
	switch (dir) {
	case HI_DMA_FROM_DEVICE:
		invalidate_dcache_range(dmaaddr, dmaaddr + sz);
		break;
	case HI_DMA_TO_DEVICE:
		flush_dcache_range(dmaaddr, dmaaddr + sz);
		break;
	default:
		break;
	}
	return (dma_addr_t)dmaaddr;
}

void hi_dma_unmap_single(void *devinfo, dma_addr_t handle,
	uint32_t size, enum hi_dma_data_direction dir)
{
	uintptr_t addr = (uintptr_t)hi_bus_to_virt(handle);
	uint32_t sz = size;

	sz = ALIGN(sz, ARCH_DMA_MINALIGN);
	if (dir != HI_DMA_TO_DEVICE)
		invalidate_dcache_range(addr, addr + sz);
}

#ifdef CONFIG_SYS_NONCACHED_MEMORY
void *hi_zalloc_coherent(size_t size)
{
	void *base = (void *)(uintptr_t)noncached_alloc(size, ARCH_DMA_MINALIGN);

	if (base == NULL)
		return NULL;
	if (memset_s(base, size, 0, size) != EOK)
		return NULL;
	return base;
}
#endif
