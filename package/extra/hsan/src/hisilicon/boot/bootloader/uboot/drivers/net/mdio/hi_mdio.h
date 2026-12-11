/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: mdio header
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#ifndef HI_MDIO_H
#define HI_MDIO_H

#include "hi_types.h"

#define HI_MDIO_MODE_CFG_OFFSET     0x0000
#define HI_MDIO_GE_INT_ST_OFFSET    0x0020
#define HI_MDIO_GE_INT_MSK_OFFSET   0x0024
#define HI_MDIO_GE_INT_SET_OFFSET   0x0028
#define HI_MDIO_GE_STATUS_OFFSET    0x002C
#define HI_MDIO_GE_CTRL_OFFSET      0x0030
#define HI_MDIO_GE_SCAN_OFFSET      0x0034
#define HI_MDIO_GE_CPU_RDATA_OFFSET 0x0038
#define HI_MDIO_XGE_INT_ST_OFFSET   0x0060
#define HI_MDIO_XGE_INT_MSK_OFFSET  0x0064
#define HI_MDIO_XGE_INT_SET_OFFSET  0x0068
#define HI_MDIO_XGE_STATUS_OFFSET   0x006C
#define HI_MDIO_XGE_CTRL_OFFSET     0x0070
#define HI_MDIO_XGE_CPU_RDATA_OFFSET    0x0074
#define HI_MDIO_IDLE_DATA_CFG_OFFSET    0x0078
#define HI_MDIO_IDLE_MDC_CFG_OFFSET     0x007C
#define HI_MDIO_SAMPLE_POINT_CFG_OFFSET 0x0080

/* MDIO */
#define HI_MDIO_BAUD_RATE_1M25    1
#define HI_MDIO_BAUD_RATE_2P5M    0
#define HI_MDIO_TIME              100000000 /* apb freq: 100M */
#define HI_MDIO_PHY_MAX_NUM       31
#define HI_MDIO_REG_MAX_NUM       31

/* Or MII_ADDR_C45 into regnum for read/write on mii_bus to enable the 21 bit
 * IEEE 802.3ae clause 45 addressing mode used by 10GIGE phy chips.
 */
#define MII_ADDR_C45		(1<<30)
#define MII_DEVADDR_C45_SHIFT	16
#define MII_REGADDR_C45_MASK	GENMASK(15, 0)

enum hi_mdio_xge_op {
	XGE_WRITE_ADDR = 0,
	XGE_WRITE_DATA,
	XGE_READ_DATA
};

enum hi_mdio_clk_div {
	MDIO_RATE_2P5MHZ = 0,
	MDIO_RATE_1P25MHZ,
	MDIO_RATE_5MHZ,
	MDIO_RATE_10MHZ
};

enum hi_mdio_mode_sel {
	MDIO_MODE_CLAUSE_22 = 0,
	MDIO_MODE_CLAUSE_45
};

struct hi_mdio_clk_sel {
	uint32_t reg;
	uint32_t mask;
	uint32_t value;
};

struct hi_mdio_mode_cfg {
	unsigned int mdio_mode_sel : 1;
	unsigned int mdio_mdc_oe_n : 1;
	unsigned int clk_div : 2;
	unsigned int mdio_ta_sel : 1;
	unsigned int resv_0 : 27;
};

struct hi_mdio_ge_int_st {
	unsigned int ge_rd_phy_int : 1;
	unsigned int ge_wr_phy_int : 1;
	unsigned int ge_once_int : 1;
	unsigned int ge_scan_exit_int : 1;
	unsigned int ge_cfg_err0_int : 1;
	unsigned int ge_cfg_err1_int : 1;
	unsigned int ge_cfg_err2_int : 1;
	unsigned int ge_cfg_err3_int : 1;
	unsigned int ge_ta_err_int : 1;
	unsigned int resv_0 : 23;
};

struct hi_mdio_ge_int_msk {
	unsigned int ge_rd_phy_int_msk : 1;
	unsigned int ge_wr_phy_int_msk : 1;
	unsigned int ge_once_int_msk : 1;
	unsigned int ge_scan_exit_int_msk : 1;
	unsigned int ge_cfg_err0_int_msk : 1;
	unsigned int ge_cfg_err1_int_msk : 1;
	unsigned int ge_cfg_err2_int_msk : 1;
	unsigned int ge_cfg_err3_int_msk : 1;
	unsigned int ge_ta_err_int_msk : 1;
	unsigned int resv_0 : 23;
};

struct hi_mdio_ge_int_set {
	unsigned int ge_rd_phy_int_set : 1;
	unsigned int ge_wr_phy_int_set : 1;
	unsigned int ge_once_int_set : 1;
	unsigned int ge_scan_exit_int_set : 1;
	unsigned int ge_cfg_err0_int_set : 1;
	unsigned int ge_cfg_err1_int_set : 1;
	unsigned int ge_cfg_err2_int_set : 1;
	unsigned int ge_cfg_err3_int_set : 1;
	unsigned int ge_ta_err_int_set : 1;
	unsigned int resv_0 : 23;
};

struct hi_mdio_ge_status {
	unsigned int ge_sram_curr_st : 2;
	unsigned int resv_0 : 6;
	unsigned int ge_sm_curr_st : 4;
	unsigned int resv_1 : 4;
	unsigned int ge_mdio_curr_st : 3;
	unsigned int resv_2 : 13;
};

struct hi_mdio_ge_ctrl {
	unsigned int ge_phy_wdata : 16;
	unsigned int ge_phy_addr : 5;
	unsigned int resv_0 : 3;
	unsigned int ge_reg_addr : 5;
	unsigned int resv_1 : 1;
	unsigned int ge_op_code : 1;
	unsigned int mdio_ge_cpu_req : 1;
};

struct hi_mdio_ge_scan {
	unsigned int ge_phy_addr_s : 5;
	unsigned int resv_0 : 3;
	unsigned int ge_phy_addr_e : 5;
	unsigned int resv_1 : 3;
	unsigned int mdio_ge_scan_md : 2;
	unsigned int resv_2 : 14;
};

struct hi_mdio_ge_cpu_rdata {
	unsigned int ge_cpu_rdata : 16;
	unsigned int resv_0 : 16;
};

struct hi_mdio_xge_int_st {
	unsigned int xge_wr0_phy_int : 1;
	unsigned int xge_wr1_phy_int : 1;
	unsigned int xge_rd0_phy_int : 1;
	unsigned int xge_rd1_phy_int : 1;
	unsigned int xge_cfg_err0_int : 1;
	unsigned int xge_cfg_err1_int : 1;
	unsigned int xge_cfg_err2_int : 1;
	unsigned int xge_ta_err_int : 1;
	unsigned int resv_0 : 24;
};

struct hi_mdio_xge_int_msk {
	unsigned int xge_wr0_phy_int_msk : 1;
	unsigned int xge_wr1_phy_int_msk : 1;
	unsigned int xge_rd0_phy_int_msk : 1;
	unsigned int xge_rd1_phy_int_msk : 1;
	unsigned int xge_cfg_err0_int_msk : 1;
	unsigned int xge_cfg_err1_int_msk : 1;
	unsigned int xge_cfg_err2_int_msk : 1;
	unsigned int xge_ta_err_int_msk : 1;
	unsigned int resv_0 : 24;
};

struct hi_mdio_xge_int_set {
	unsigned int xge_wr0_phy_int_set : 1;
	unsigned int xge_wr1_phy_int_set : 1;
	unsigned int xge_rd0_phy_int_set : 1;
	unsigned int xge_rd1_phy_int_set : 1;
	unsigned int xge_cfg_err0_int_set : 1;
	unsigned int xge_cfg_err1_int_set : 1;
	unsigned int xge_cfg_err2_int_set : 1;
	unsigned int xge_ta_err_int_set : 1;
	unsigned int resv_0 : 24;
};

struct hi_mdio_xge_status {
	unsigned int xge_sm_curr_st : 4;
	unsigned int resv_0 : 28;
};

struct hi_mdio_xge_ctrl {
	unsigned int xge_addr_data : 16;
	unsigned int xge_prtad : 5;
	unsigned int resv_0 : 3;
	unsigned int xge_devad : 5;
	unsigned int xge_op : 2;
	unsigned int mdio_xge_cpu_req : 1;
};

struct hi_mdio_xge_cpu_rdata {
	unsigned int xge_cpu_rdata : 16;
	unsigned int resv_0 : 16;
};

struct hi_mdio_idle_data_cfg {
	unsigned int mdio_idle_data_cfg : 1;
	unsigned int resv_0 : 31;
};

struct hi_mdio_idle_mdc_cfg {
	unsigned int mdio_idle_mdc_cfg : 1;
	unsigned int resv_0 : 31;
};

struct hi_mdio_sample_point_cfg {
	unsigned int mdio_sample_point_cfg : 6;
	unsigned int resv_0 : 26;
};

#endif
