/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2013-2019. All rights reserved.
 * Description: header files
 * Author: hsan
 * Create: 2013-2-19
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_DMA_H__
#define __HI_DMA_H__

#include <hi_types.h>
#include <linux/dma-direction.h>
#include <linux/compat.h>

enum hi_dma_data_direction {
	HI_DMA_BIDIRECTIONAL = DMA_BIDIRECTIONAL,
	HI_DMA_TO_DEVICE = DMA_TO_DEVICE,
	HI_DMA_FROM_DEVICE = DMA_FROM_DEVICE,
	HI_DMA_NONE = DMA_NONE,
};

#define hi_ioremap(addr, len) (addr)
#define hi_iounmap(addr)      (void)
#define hi_bus_to_virt(addr)  (addr)
#define hi_virt_to_dma(addr)  (addr)

void *hi_dma_alloc_coherent(void *devinfo, uint32_t size, dma_addr_t *handle, uint32_t flag);
void hi_dma_free_coherent(void *devinfo, uint32_t size, const void *cpu_addr, dma_addr_t handle);
dma_addr_t hi_dma_map_single(void *devinfo, const void *cpu_addr, uint32_t size, enum hi_dma_data_direction dir);
void hi_dma_unmap_single(void *devinfo, dma_addr_t handle, uint32_t size, enum hi_dma_data_direction dir);
void *hi_zalloc_coherent(size_t size);

static inline uintptr_t hi_align_end(uintptr_t addr)
{
	return (((uintptr_t)(addr) + (CONFIG_SYS_CACHELINE_SIZE - 1)) & (~(CONFIG_SYS_CACHELINE_SIZE - 1)));
}

#endif /* __HI_DMA_H__ */
