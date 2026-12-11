/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2019-2020. All rights reserved.
 * Description: TOP CRG header
 * Author: hsan
 * Create: 2019-1-28
 * History: 2019-1-28 hsan code restyle
 *          2020-8-7 u-boot
 */
#ifndef __HI_CRG_H__
#define __HI_CRG_H__

#include <hi_types.h>

union hi_peri_sc_per_clk_en0 {
	struct {
		uint32_t j2c_clk_gate_en : 1;
		uint32_t peri_dmac_clk_gate_en : 1;
		uint32_t peri_sdio0_clk_gate_en : 1;
		uint32_t peri_sdio1_clk_gate_en : 1;
		uint32_t peri_emmc_clk_gate_en : 1;
		uint32_t peri_ir_clk_gate_en : 1;
		uint32_t cpucnt_clk_gate_en : 1;
		uint32_t cpu_pclk_clk_gate_en : 1;
		uint32_t cpu_at_clk_gate_en : 1;
		uint32_t cpu_gic_clk_gate_en : 1;
		uint32_t resv_0 : 1;
		uint32_t gemac_clk_gate_en : 1;
		uint32_t npu_apb_clk_gate_en : 1;
		uint32_t npu_axi_clk_gate_en : 1;
		uint32_t aic_axi_clk_gate_en : 1;
		uint32_t aic_hwts_clk_gate_en : 1;
		uint32_t aic_clk_gate_en : 1;
		uint32_t resv_1 : 15;
	} bits;

	uint32_t value;
};

union hi_peri_sc_per_clk_en1 {
	struct {
		uint32_t peri_fmc_clk_gate_en : 1;
		uint32_t peri_sfmc_clk_gate_en : 1;
		uint32_t resv_0 : 1;
		uint32_t peri_spi1_clk_gate_en : 1;
		uint32_t peri_qspi_clk_gate_en : 1;
		uint32_t peri_uart1_clk_gate_en : 1;
		uint32_t peri_uart2_clk_gate_en : 1;
		uint32_t peri_uart3_clk_gate_en : 1;
		uint32_t peri_pwm_clk_gate_en : 1;
		uint32_t peri_mdio_clk_gate_en : 1;
		uint32_t resv_1 : 22;
	} bits;

	uint32_t value;
};

union hi_peri_sc_rst_ctrl0 {
	struct {
		uint32_t peri_fmc_srst_n : 1;
		uint32_t peri_sfmc_srst_n : 1;
		uint32_t peri_mdio_srst_n : 1;
		uint32_t peri_dmac_srst_n : 1;
		uint32_t peri_spi1_srst_n : 1;
		uint32_t peri_qspi_srst_n : 1;
		uint32_t peri_gpio0_srst_n : 1;
		uint32_t peri_gpio1_srst_n : 1;
		uint32_t resv_0 : 1;
		uint32_t apb_iomux_srst_n : 1;
		uint32_t gemac_srst_n : 1;
		uint32_t gemac_logic_srst_n : 1;
		uint32_t npu_apb_srst_n : 1;
		uint32_t aic_hwts_hw_srst_n : 1;
		uint32_t aic_hwts_srst_n : 1;
		uint32_t aic_hw_srst_n : 1;
		uint32_t aic_srst_n : 1;
		uint32_t aic_axi_srst_n : 1;
		uint32_t npu_axi_srst_n : 1;
		uint32_t peri_ir_srst_n : 1;
		uint32_t resv_1 : 12;
	} bits;

	uint32_t value;
};

union hi_peri_sc_rst_ctrl2 {
	struct {
		uint32_t efuse_srst_n : 1;
		uint32_t resv_0 : 1;
		uint32_t fastctrl_apb_srst_n : 1;
		uint32_t rgmii0_div_srst_n : 1;
		uint32_t sdio0_srst_n : 1;
		uint32_t resv_1 : 1;
		uint32_t sdio1_srst_n : 1;
		uint32_t resv_2 : 1;
		uint32_t pcie2_x1_phy_srst_n : 1;
		uint32_t pcie2_x1_mstr_axi_srst_n : 1;
		uint32_t pcie2_x1_slv_axi_srst_n : 1;
		uint32_t pcie1_apb_srst_n : 1;
		uint32_t usb_pcie2_x1_phy_srst_n : 1;
		uint32_t usb_pcie2_x1_mstr_axi_srst_n : 1;
		uint32_t usb_pcie2_x1_slv_axi_srst_n : 1;
		uint32_t pcie0_apb_srst_n : 1;
		uint32_t emmc_srst_n : 1;
		uint32_t sdio1_div_srst_n : 1;
		uint32_t sdio0_div_srst_n : 1;
		uint32_t emmc_div_srst_n : 1;
		uint32_t usb3_mstr_axi_srst_n : 1;
		uint32_t usb2_mstr_axi_srst_n : 1;
		uint32_t usb3_apb_srst_n : 1;
		uint32_t usb2_apb_srst_n : 1;
		uint32_t usb3phy_por_srst_n : 1;
		uint32_t usb3phy_port_srst_n : 1;
		uint32_t usb2phy1_sys_com_srst_n : 1;
		uint32_t usb2phy1_por_srst_n : 1;
		uint32_t usb2phy1_port_srst_n : 1;
		uint32_t usb2phy0_sys_com_srst_n : 1;
		uint32_t usb2phy0_por_srst_n : 1;
		uint32_t usb2phy0_port_srst_n : 1;
	} bits;

	uint32_t value;
};


/* peri crg */
#define HI_PERI_CRG_SC_RST_CTRL0 0x002c
#define HI_PERI_CRG_SC_RST_CTRL1 0x0030
#define HI_PERI_CRG_SC_RST_CTRL2 0x0034
#define HI_PERI_CRG_SC_PER_CLK_EN0 0x0008
#define HI_PERI_CRG_SC_PER_CLK_EN1 0x0014
#define HI_PERI_CRG_SC_PER_CLK_EN2 0x0020

void hi_initr_crg(void);

int32_t hi_crg_enable(uint32_t type, uint32_t offset, uint32_t field);
int32_t hi_crg_disable(uint32_t type, uint32_t offset, uint32_t field);
int32_t hi_crg_set_field(uint32_t type, uint32_t offset, uint32_t field, uint32_t sz, uint32_t val);

#endif /* __HI_CRG_H__ */
