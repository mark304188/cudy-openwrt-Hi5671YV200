/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie driver
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */
#include <common.h>
#include <cpu_func.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include <securec.h>
#include "hi_net_drv.h"
#include "hi_pie.h"

#define hi_align_addr(addr) (((uintptr_t)(addr)) & (~(CONFIG_SYS_CACHELINE_SIZE - 1)))
#define hi_align_size(size) (((size) + (CONFIG_SYS_CACHELINE_SIZE - 1)) & (~(CONFIG_SYS_CACHELINE_SIZE - 1)))
#if defined(CONFIG_L2X0_CACHE) && !defined(CONFIG_SYS_NONCACHED_MEMORY)
static inline void hi_flush_cache(void *addr, uint32_t size) {}
static inline void hi_flush_invalid_cache(void *addr, uint32_t size) {}
#else
#define hi_flush_cache(addr, size) flush_cache(hi_align_addr(addr), hi_align_size(size))
#define hi_flush_invalid_cache(addr, size) \
	invalidate_dcache_range(hi_align_addr(addr), hi_align_addr(addr) + hi_align_size(size))
#endif

struct hi_pie_hw_api {
	uint32_t hwver;
	const struct hi_pie_hw_ctrl *(*get_hw_ctrl)(void);
};

struct hi_pie_priv {
	struct hi_net_ops_priv net_ops;
	void __iomem *base;
	const struct hi_pie_hw_ctrl *hw_ctrl;

	uint32_t rx_rprt;
	uint32_t rx_wprt;
	void *rx_desc_base;
	void *rx_pkt_base;

	uint32_t tx_wprt;
	void *tx_desc_base;
};

static inline void *hi_zalloc(size_t size)
{
	void *base = memalign(ARCH_DMA_MINALIGN, size);

	if (base == NULL)
		return NULL;
	if (memset_s(base, size, 0, size) != EOK) {
		free(base);
		return NULL;
	}
	return base;
}

#ifdef CONFIG_SYS_NONCACHED_MEMORY
static inline void *hi_zalloc_coherent(size_t size)
{
	void *base = (void *)noncached_alloc(size, ARCH_DMA_MINALIGN);

	if (base == NULL)
		return NULL;
	if (memset_s(base, size, 0, size) != EOK) {
		free(base);
		return NULL;
	}
	return base;
}
#endif

/* api */
static int hi_pie_send(struct udevice *dev, void *packet, uint32_t len)
{
	void *desc;
	unsigned int length = len;

	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return -EPERM;
	desc = priv->tx_desc_base + priv->tx_wprt * priv->hw_ctrl->tx_desc_size;

	if (length < ETH_ZLEN) {
		if (memset_s(packet + length, PKTSIZE - length, 0, ETH_ZLEN - length) != EOK)
			return -EPERM;
		length = ETH_ZLEN;
	}
	hi_flush_invalid_cache(desc, priv->hw_ctrl->tx_desc_size);
	if (priv->hw_ctrl->send(priv->base, desc, packet, length))
		return -EPERM;
	hi_flush_cache(desc, priv->hw_ctrl->tx_desc_size);
	hi_flush_cache(packet, length);
	priv->tx_wprt = (priv->tx_wprt + 1) % PIE_TX_CH_DCP_NUM;
	dsb();
	priv->hw_ctrl->set_tx_wptr(priv->base, priv->tx_wprt);
	return 0;
}

static int32_t hi_pie_free_pkt(struct udevice *dev, uchar *packet, uint32_t length)
{
	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return -EPERM;
	priv->rx_wprt = (priv->rx_wprt + 1) % PIE_RX_CH_DCP_NUM;
	priv->hw_ctrl->set_rx_wptr(priv->base, priv->rx_wprt);
	return 0;
}

static int32_t hi_pie_recv(struct udevice *dev, int flags, uchar **packetp)
{
	unsigned int length;
	void *desc;
	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return -EPERM;
	desc = priv->rx_desc_base + priv->rx_rprt * priv->hw_ctrl->rx_desc_size;

	hi_flush_invalid_cache(desc, priv->hw_ctrl->rx_desc_size);
	length = priv->hw_ctrl->get_pkt_len(desc);
	if (length == 0)
		return -EAGAIN;

	*packetp = priv->rx_pkt_base + priv->rx_rprt * PIE_MTU;
	hi_flush_invalid_cache(*packetp, PIE_MTU);
	priv->rx_rprt = (priv->rx_rprt + 1) % PIE_RX_CH_DCP_NUM;
	priv->hw_ctrl->set_rx_rptr(priv->base, priv->rx_rprt);
	return length;
}

static int32_t hi_pie_start(struct udevice *dev)
{
	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return -EPERM;
	priv->hw_ctrl->enable(priv->base, 1);
	return 0;
}

static void hi_pie_stop(struct udevice *dev)
{
	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return;
	priv->hw_ctrl->enable(priv->base, 0);
	return;
}

static int32_t hi_pie_init_priv(struct udevice *dev)
{
	struct hi_pie_priv *priv = dev_get_priv(dev);

	if (priv == NULL)
		return -EPERM;
	priv->net_ops.send = hi_pie_send;
	priv->net_ops.recv = hi_pie_recv;
	priv->net_ops.free_pkt = hi_pie_free_pkt;
	priv->net_ops.stop = hi_pie_stop;
	priv->net_ops.start = hi_pie_start;

	/* rx */
	priv->rx_wprt = PIE_RX_CH_DCP_NUM - 1;
	priv->rx_rprt = 0;
#ifdef CONFIG_SYS_NONCACHED_MEMORY
	priv->rx_desc_base = hi_zalloc_coherent(PIE_RX_CH_DCP_NUM * priv->hw_ctrl->rx_desc_size);
#else
	priv->rx_desc_base = hi_zalloc(PIE_RX_CH_DCP_NUM * priv->hw_ctrl->rx_desc_size);
#endif
	if (priv->rx_desc_base == NULL) {
		dev_err(dev, "rx_desc_base size %u err\n", PIE_RX_CH_DCP_NUM * priv->hw_ctrl->rx_desc_size);
		return -EPERM;
	}
	priv->rx_pkt_base = hi_zalloc(PIE_RX_CH_DCP_NUM * PIE_MTU);
	if (priv->rx_pkt_base == NULL) {
		dev_err(dev, "rx_pkt_base size %d err\n", PIE_RX_CH_DCP_NUM * PIE_MTU);
		return -EPERM;
	}

	/* tx */
	priv->tx_wprt = 0;
#ifdef CONFIG_SYS_NONCACHED_MEMORY
	priv->tx_desc_base = hi_zalloc_coherent(PIE_RX_CH_DCP_NUM * priv->hw_ctrl->tx_desc_size);
#else
	priv->tx_desc_base = hi_zalloc(PIE_RX_CH_DCP_NUM * priv->hw_ctrl->tx_desc_size);
#endif
	if (priv->tx_desc_base == NULL) {
		dev_err(dev, "tx_desc_base size %u err\n", PIE_RX_CH_DCP_NUM * priv->hw_ctrl->tx_desc_size);
		return -EPERM;
	}
	return 0;
}

static struct hi_pie_hw_api g_hw_ctrl_api[] = {
	{0x250, hi_pie_get_hw_ctrl_v100},
	{0x200, hi_pie_get_hw_ctrl_v200},
	{0, hi_pie_get_hw_ctrl_v100},
};

static const struct hi_pie_hw_ctrl *hi_pie_get_hw_ctrl(uint32_t hwver)
{
	uint32_t i;
	for (i = 0; i < hi_array_size(g_hw_ctrl_api); i++) {
		if (hwver >= g_hw_ctrl_api[i].hwver)
			return g_hw_ctrl_api[i].get_hw_ctrl();
	}
	return NULL;
}

static int hi_pie_probe(struct udevice *dev)
{
	struct hi_pie_priv *priv = dev_get_priv(dev);
	uint32_t hwver = hi_version(1, 0);

	if (priv == NULL)
		return -EPERM;
	if (dev_read_u32(dev, "hwver", &hwver) != EOK)
		dev_info(dev, "uboot pie is no hwver.\n");
	priv->base = dev_remap_addr(dev);
	if (priv->base == NULL) {
		dev_err(dev, "%s reg remap err\n", dev->name);
		return -EPERM;
	}

	priv->hw_ctrl = hi_pie_get_hw_ctrl(hwver);
	if (priv->hw_ctrl == NULL)
		return -EPERM;
	if (hi_pie_init_priv(dev))
		return -EPERM;
	priv->hw_ctrl->init(priv->base, priv->rx_desc_base,
			    priv->rx_pkt_base, priv->tx_desc_base);
	hi_flush_cache(priv->rx_desc_base, PIE_RX_CH_DCP_NUM * priv->hw_ctrl->rx_desc_size);
	hi_flush_cache(priv->rx_pkt_base, PIE_RX_CH_DCP_NUM * PIE_MTU);
	hi_flush_cache(priv->tx_desc_base, PIE_TX_CH_DCP_NUM * priv->hw_ctrl->tx_desc_size);
	dsb();
	return 0;
}

static int hi_pie_bind(struct udevice *dev)
{
	hi_net_dev_register(dev, HI_NET_OPS);
	return 0;
}

static const struct udevice_id hi_pie_ids[] = {
	{ .compatible = "hsan,pie" },
	{ }
};

U_BOOT_DRIVER(hsan_pie) = {
	.name = "hsan_pie",
	.id = UCLASS_ETH,
	.of_match = hi_pie_ids,
	.bind = hi_pie_bind,
	.probe = hi_pie_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_pie_priv),
	.plat_auto = sizeof(struct eth_pdata),
#else
	.priv_auto_alloc_size = sizeof(struct hi_pie_priv),
	.platdata_auto_alloc_size = sizeof(struct eth_pdata),
#endif
};
