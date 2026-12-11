/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: pcs hw api
 */

#ifndef __HI_PCS_HW_H__
#define __HI_PCS_HW_H__

#include <hi_types.h>

void hi_pcs_serdes_ctrl(void __iomem *base, uint32_t auto_enable, uint32_t rx_tbi_order);
void hi_pcs_sgmii_ctrl(void __iomem *base, uint32_t auto_enable, int32_t speed);
void hi_pcs_restart_an(void __iomem *base);
void hi_pcs_soft_rst(void __iomem *base);

#endif /* __HI_PCS_HW_H__ */
