/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: pcs dio
 */
#ifndef __HI_PCS_HW_REG_H__
#define __HI_PCS_HW_REG_H__

#include <hi_types.h>

#define HI_PCS_CTRL_OFFSET                0x0020
#define HI_PCS_SOFT_RESET_OFFSET          0x002C
#define HI_PCS_SGMII_CTRL_OFFSET          0x0030

struct hi_pcs_ctrl {
	uint32_t an_enable : 1;
	uint32_t restart_an : 1;
	uint32_t tx_np_write : 1;
	uint32_t load_no_sync_timer : 1;
	uint32_t rx_tbi_order : 1;
	uint32_t pma_loopback : 1;
	uint32_t ftm_rx_los_pol : 1;
	uint32_t laser_ctrl_oe_n : 1;
	uint32_t laser_ctrl : 1;
	uint32_t los_sel : 2;
	uint32_t pcs_out_loopback : 1;
	uint32_t pcs_tx_spd_cfg : 1;
	uint32_t resv_0 : 19;
};

struct hi_pcs_soft_reset {
	uint32_t soft_rst_rx : 1;
	uint32_t soft_rst_tx : 1;
	uint32_t resv_0 : 30;
};

struct hi_pcs_sgmii_ctrl {
	uint32_t sgmii_en : 1;
	uint32_t sgmii_speed_sel : 2;
	uint32_t sgmii_an_en : 1;
	uint32_t sgmii_speed_sel_mod : 1;
	uint32_t resv_0 : 11;
	uint32_t sgmii_tx_config : 16;
};

#endif /* __HI_PCS_HW_REG_H__ */
