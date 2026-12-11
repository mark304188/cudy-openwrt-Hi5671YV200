/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2012-2019. All rights reserved.
 * Description: header files
 * Author: hsan
 * Create: 2012-10-08
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_GIC_H__
#define __HI_GIC_H__

#include <hi_types.h>

void hi_gic_irq_enable(uint32_t irq);
void hi_gic_irq_disable(uint32_t irq);
void hi_gic_set_cpu(uint32_t irq, uint32_t cpu);
uint32_t hi_gic_get_irq(void);
void hi_gic_set_eof(uint32_t irq);
int32_t hi_gic_drv_register(void);

#endif /* __HI_GIC_H__ */
