/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: gic v2 driver
 * Author: hsan
 * Create: 2020-6-30
 * History:
 */
#include <common.h>
#include <dm.h>
#include <asm/gic.h>
#include <hi_comdef.h>
#include <hi_register.h>
#include <hi_types.h>
#include <hi_gic.h>

#define GICD_IGROUPR_PERNBITS 32
#define GICD_ICFGR_PERNBITS   2
#define GICD_ITLINES_NUM_MASK 0x1F
#define GICC_ACKINTID_MASK    0x3FF
#define HI_GIC_IRQ_MAX        1020

struct hi_gic_priv {
	uintptr_t dist_base;
	uintptr_t cpu_base;
	uint32_t max_irqs;
	uint32_t gic_irq_start;
	bool is_secure_status;
};

struct hi_gic_priv *gic_ctrl = NULL;

static __inline__ uint32_t hi_gic_m0_val(uint32_t number)
{
	return (number >> 5); /* Shift right 5bit */
}

static __inline__ uint32_t hi_gic_m0_bit(uint32_t number)
{
	return (number & 0x1f); /* the lower 5 bits */
}

/* Interrupt Set-Enable, per 1bit for each irq */
void hi_gic_irq_enable(uint32_t irq)
{
	u32 data = 0;

	/* 0x4 calculate offset */
	uintptr_t offset = (uintptr_t)(GICD_ISENABLERn + 0x4 * hi_gic_m0_val(irq));
	hi_reg_read(gic_ctrl->dist_base + offset, data);
	hi_reg_write(gic_ctrl->dist_base + offset,
		data | ((u32)(1 << hi_gic_m0_bit(irq))));
}

/* Interrupt Clear-Enable */
void hi_gic_irq_disable(uint32_t irq)
{
	u32 data = 0;

	/* 0x4 calculate offset */
	uintptr_t offset = (uintptr_t)(GICD_ICENABLERn + 0x4 * hi_gic_m0_val(irq));
	hi_reg_read(gic_ctrl->dist_base + offset, data);
	hi_reg_write(gic_ctrl->dist_base + offset,
		data | ((u32)(1 << hi_gic_m0_bit(irq))));
}

/* Interrupt Processor Targets, set irq on target cpu, per 8bits for one irq */
void hi_gic_set_cpu(uint32_t irq, uint32_t cpu)
{
	u32 data = 0;
	uintptr_t offset = GICD_ITARGETSRn + 0x4 * (irq >> 2); /* 0x4、2 calculate offset */
	hi_reg_read(gic_ctrl->dist_base + offset, data);
	hi_reg_write(gic_ctrl->dist_base + offset,
		(data | (cpu << (0x8 * (irq & 0x3))))); /* 0x8、0x3 shift calculation */
}

/* RO, Interrupt Acknowledge Register, ackint id[9:0] */
uint32_t hi_gic_get_irq(void)
{
	uint32_t val;
	hi_reg_read(gic_ctrl->cpu_base + GICC_IAR, val);
	return val & GICC_ACKINTID_MASK;
}

/* WO, End of Interrupt Reg, eoiint id[9:0] */
void hi_gic_set_eof(uint32_t irq)
{
	u32 data = 0;
	hi_reg_read(gic_ctrl->cpu_base + GICC_EOIR, data);
	hi_reg_write(gic_ctrl->cpu_base + GICC_EOIR,
		(data | (irq & GICC_ACKINTID_MASK)));
}

/* a irq number corresponding to per_nbits on 32bits reg, write the value to the reg */
static void hi_gic_write_per_nbits(uintptr_t base, uint32_t irq_start, uint32_t irq_end,
	uint32_t per_nbits, uint32_t val)
{
	uint32_t irq_id;
	uint32_t step;

	if (per_nbits == 0)
		return;

	step = GICD_IGROUPR_PERNBITS / per_nbits;
	for (irq_id = irq_start; irq_id < irq_end; irq_id += step)
		hi_reg_write(base + 0x4 * irq_id / step, val);
}

static uint32_t hi_gic_init(void)
{
	uint32_t max_irq;

	hi_reg_write(gic_ctrl->dist_base + GICD_CTLR, 0);

	hi_reg_read(gic_ctrl->dist_base + GICD_TYPER, max_irq);
	max_irq = gic_ctrl->gic_irq_start + (max_irq & GICD_ITLINES_NUM_MASK) * GICD_IGROUPR_PERNBITS;

	if (max_irq > max((uint32_t)HI_GIC_IRQ_MAX, gic_ctrl->max_irqs))
		max_irq = max((uint32_t)HI_GIC_IRQ_MAX, gic_ctrl->max_irqs);

	hi_gic_write_per_nbits(gic_ctrl->dist_base + GICD_ICFGR, gic_ctrl->gic_irq_start, max_irq,
		GICD_ICFGR_PERNBITS, 0x0);

	hi_gic_write_per_nbits(gic_ctrl->dist_base + GICD_ITARGETSRn, gic_ctrl->gic_irq_start, max_irq,
		0x8, 0x03030303);

	if (!gic_ctrl->is_secure_status)
		hi_gic_write_per_nbits(gic_ctrl->dist_base + GICD_IGROUPRn, 0, max_irq,
			GICD_IGROUPR_PERNBITS, 0xffffffff);

	hi_gic_write_per_nbits(gic_ctrl->dist_base + GICD_ICPENDRn, 0, max_irq, 1, ~0x0);

	hi_gic_write_per_nbits(gic_ctrl->dist_base + GICD_ICENABLERn, 0, max_irq, 1, ~0x0);

	hi_reg_rw_set(gic_ctrl->dist_base + GICD_CTLR, 0x3);

	hi_reg_rw_set(gic_ctrl->cpu_base + GICC_CTLR, 0x3);

	return 0;
}

static int32_t hi_gic_probe(struct udevice *dev)
{
	hi_gic_init();
	return 0;
}

static int32_t hi_gic_ofdata_to_platdata(struct udevice *dev)
{
	gic_ctrl = dev_get_priv(dev);
	gic_ctrl->dist_base = dev_read_addr_index(dev, 0);
	gic_ctrl->cpu_base = dev_read_addr_index(dev, 1);
	dev_read_u32(dev, "max-irqs", &gic_ctrl->max_irqs);
	dev_read_u32(dev, "gic-irq-start", &gic_ctrl->gic_irq_start);
	gic_ctrl->is_secure_status = dev_read_bool(dev, "off-secure-status");

	return 0;
}

int32_t hi_gic_drv_register(void)
{
	int ret;
	struct udevice *dev = NULL;

	/* this func will call auto alloc, drv.ofdata_to_platdata then probe */
	ret = uclass_get_device(UCLASS_IRQ, 0, &dev);
	if (ret || (dev == NULL)) {
		printf("err gic null\n");
		return -ENODEV;
	}

	return 0;
}

static const struct udevice_id hi_gic_ids[] = {
	{ .compatible = "arm,cortex-a9-gic" },
	{ }, /* sentinel */
};

U_BOOT_DRIVER(hi_gic_drv) = {
	.name     = "hi_gicv2",
	.id       = UCLASS_IRQ,
	.of_match = hi_gic_ids,
	.probe    = hi_gic_probe,
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
	.priv_auto = sizeof(struct hi_gic_priv),
	.of_to_plat = hi_gic_ofdata_to_platdata,
#else
	.priv_auto_alloc_size = sizeof(struct hi_gic_priv),
	.ofdata_to_platdata = hi_gic_ofdata_to_platdata,
#endif
};

UCLASS_DRIVER(gic) = {
	.id   = UCLASS_IRQ,
	.name = "gic",
};
