/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: serdes ponlink10t28v1 init api
 */
#include <common.h>
#include <hi_comdef.h>
#if (UBOOT_CODE_VERSION > hi_version(2020, 01))
#include <dm/device_compat.h>
#endif
#include <linux/delay.h>
#include "hi_errno.h"
#include "hi_bit.h"
#include "hi_register.h"
#include "hi_net_drv.h"
#include "ponlink_pub.h"
#include "ponlink10t28v1_reg.h"
#include "ponlink10t28v1_init.h"

static uint32_t g_ponlink_cmu_ctrl = HI_PONLINK10T28V1_CMU_AUTO_SELECT;
module_param(g_ponlink_cmu_ctrl, uint, 0600);

static const struct hi_cmu_clk g_cmu_clk[] = {
	/*  in     ni      nf   div1 div2  out */
	{ 40000000LLU, { 54, 115964116, 7, 4, 0 }, 155520000LLU },
	{ 40000000LLU, { 54, 184549376, 7, 4, 0 }, 156250000LLU },
};

static const struct hi_cs_clk g_cs_clk[] = {
	/* in            sel ni        nf  m   k   out */
	{  25000000LLU, { 0, 200,       0, 20, 2 }, 1250000000LLU },
	{  25000000LLU, { 0, 250,       0, 20, 2 }, 3125000000LLU },
	{  40000000LLU, { 0, 125,       0, 20, 2 }, 1250000000LLU },
	{  40000000LLU, { 0, 156, 4194304, 20, 2 }, 3125000000LLU },
};

static const struct hi_ds_clk g_ds_clk[] = {
	/* inclk             t1 t2  p   txw txr   a  rxw rxr      mode  :  t1/a scaled 100 */
	{ 3125000000LLU, {    0, 1, 10, 20,  500, 0, 20,  500 }, HI_GE_2D5G2D5G },
	{ 1250000000LLU, {    0, 1, 10, 40,  250, 0, 40,  250 }, HI_GE_1G1G },
};

static const struct hi_cs_clk g_cs_clk_v40[] = {
	/* in            sel ni        nf   m   k    out */
	{  40000000LLU, { 0, 130,  3495253, 20, 2 }, 3125000000LLU }, /* 2.5GE */
	{  40000000LLU, { 0, 104,  2796202, 20, 2 }, 2500000001LLU }, /* 1G GE */
	{  48000000LLU, { 0, 130,  3495253, 20, 2 }, 3125000000LLU }, /* 2.5GE */
	{  48000000LLU, { 0, 104,  2796202, 20, 2 }, 2500000001LLU }, /* 1G GE */
};

static const struct hi_ds_clk g_ds_clk_v40[] = {
	/* inclk             t1 t2  p   txw txr   a  rxw rxr      mode  :  t1/a amplified 100x */
	{ 3125000000LLU, {    0, 1, 10, 20,  500, 0, 20,  500 }, HI_GE_2D5G2D5G },
	{ 2500000001LLU, {    0, 1, 10, 40,  250, 0, 40,  250 }, HI_GE_1G1G },
};

/**
 * @brief get phase
 */
static void eye_phase_get(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds, int32_t *phase)
{
	struct hi_ponlink10t28v1_ds_info *info = ds_info(sdev, ds);
	uint64_t speed;
	int32_t phase_tmp;

	/* rx speed */
	speed = info->ds.rx.speed;

	phase_tmp = (int32_t)hi_ponlink_divide_64bits(speed, 0xF4240); /* unit M 1000000 */

	phase[0] = (phase_tmp * 0xc / 0x2710 + 0x4); /* datarate in Gb/s  (phase * 12 / 10000 + 4) */
	phase[1] = (phase_tmp * 0x28 / 0x2710 - 0x3); /* datarate in Gb/s  (phase * 40 / 10000 - 3) */

	return;
}

/**
 * @brief CMU general settings before calibration.
 * For all "User Setting" parameters, please refer to Ponlink10T28V100's frequency plan.
 */
static void cmu_cfg_before_calibration(struct hi_ponlink10t28v1_dev *sdev)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_total_info *info = &sdev->info;

	if (g_ponlink_cmu_ctrl == HI_PONLINK10T28V1_CMU_NOT_SELECT)
		return;
	if ((dev->hwver == 0x10) || (dev->hwver == 0x20)) /* only cmu support */
		return;

	if ((dev->hwver == 0x30) || (dev->hwver == 0x40)) {
		/* Set Bias mode and regulator voltage */
		if (dev->hwver != 0x40)
			hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xe), 0x6, 0x6, 0x1); /* csr14[6]:BIASGEN_TESTMODE */
		else
			hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xe), 0x6, 0x6, 0x0); /* csr14[6]:BIASGEN_TESTMODE */
		hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xe), 0xc, 0xa, 0x2); /* csr14[12:10]:LDO_DCO_VREF */
		hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0x3b), 0xf, 0xd, 0x2); /* csr59[15:13]:LDO_BANK_VREF */
		hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0x3c), 0x6, 0x4, 0x2); /* csr60[6:4]:LDO_PFD_VREF_SEL */
		hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0x3d), 0x6, 0x4, 0x2); /* csr61[6:4]:LDO_DIV_VREF_SEL */
	}

	/* Step 1: Configure CMU dividers */
	/* csr15[6:0]:ADPLL control code integer part */
	hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xf), 0x6, 0, info->cmu_div.ni);
	/* hi_cmu_csr34[11:0]:shift 16bit get nf high 12bit */
	hi_ponlink_reg_bits_write(dev, hi_cmu_csr(0, 0x22), 0xb, 0, info->cmu_div.nf >> 0x10);
	/* hi_cmu_csr35[15:0]:nf low 16bit  */
	hi_ponlink_reg_bits_write(dev, hi_cmu_csr(0, 0x23), 0xf, 0, info->cmu_div.nf & 0xffff);
	/* csr13[8:4]:divider1 */
	hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xd), 0x8, 0x4, info->cmu_div.div1);
	/* csr13[3:1]:postdiv2 */
	hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0xd), 0x3, 0x1, info->cmu_div.div2);

	/* Step 2: Configure new added control bits for scaling down the lower bound of CMU tuning range */
	/* csr63[2:0]:the lower bound of CMU tuning range */
	hi_ponlink_reg_bits_write(dev, hi_cmuext_csr(0, 0x3f), 0x2, 0, 0);

	return;
}
/**
 * @brief CS general settings before calibration.
 */
static void cs_cfg_before_calibration(struct hi_ponlink10t28v1_dev *sdev)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_total_info *info = &sdev->info;

	if (dev->hwver >= 0x10) {
		/* Set Bias mode and regulator voltage */
		if (dev->hwver != 0x40)
			hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x19), 0x5, 0x5, 0x1); /* CS_CSR25[5]: BIASGEN_TESTMODE */
		else
			hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x19), 0x5, 0x5, 0x0); /* CS_CSR25[5]: BIASGEN_TESTMODE */
		hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x1a), 0x6, 0x4, 0x2); /* CS_CSR26[6:4]: VREG_LEVEL_POST */
		hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x1a), 0x3, 0x1, 0x2); /* CS_CSR26[3:1]: VREG_LEVEL_REF */
	}

	/* PLL refclk sel 2'b00 for XTAL clock, 2'b01 for CMU clock; 2'b1x for CMOS clock from the pin; */
	/* CS_CSR3[6:5]:PLL reference clock source select */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x3), 0x6, 0x5, info->cs_div.clk_sel);
	/* Set the direction of refclk from CMU */
	/* REFCLKDIRSEL(CS_CSR3 bit[9:7]), 0x0=S2N, 0x1=S2E, 0x2=S2N2E, 0x4=N2S, 0x5=N2E, 0x6=N2S2E, others=off */
	if (info->cs_div.clk_sel != 0)
		hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x3), 0x9, 0x7, 1); /* CS_CSR3[9:7]: S to E */
	else
		hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x3), 0x9, 0x7, 0x7); /* CS_CSR3[9:7]: power down */

	/* Set Clockslice divider ratio */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0x3, 0x3, 0); /* CS_CSR0[3:3]: PLL reference clock divide by 1 */
	/* Ni divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0xf, 0x8, info->cs_div.ni);
	/* CS_CSR0[15:8]:integer feedback divider ratio */
	/* Part of Nf divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(1), 0xf, 0, info->cs_div.nf & 0xffff);
	/* CS_CSR1[15:0]:nf low 16 bits */
	/* Part of Nf divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0x2), 0xf, 0x8, info->cs_div.nf >> 0x10);
	/* CS_CSR2[15:8]:shift right 16bit get nf high 8 bits */
	/* K divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0x5, 0x4, info->cs_div.k);
	/* CS_CSR0[5:4]:High speed clock divide ratio */

	/* Set mclk dividers and select mclk as the source of lifeclk if necessary */
	/* M divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0x2, 1, info->cs_div.m);
	/* CS_CSR0[2:1]:Master clock divide ratio */
	/* R divider setting */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0, 0, 0);
	/* Life clock selection */
	hi_ponlink_reg_bits_write(dev, hi_cs_csr(0), 0x7, 0x7, 0);
	/* CS_CSR0[7:7]:Life clock select the differential reference clock bus */
	/* Other specified Clockslice settings for certain application added below */
	/* Customer should confirm with PONLK10T28 support team for extra settings */
	return;
}

/**
 * @brief calibration SS/CS by using FW.
 * Please refer to the API register doc to get API detail description.
 * The return value can be 0/1, 0 means calibration failed, 1 means calibration success.
 */
static int32_t clock_top_fw_calibration(struct hi_ponlink10t28v1_dev *sdev)
{
	uint32_t check_count;
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_total_info *info = &sdev->info;

	/* Step1: hold MCU in reset mode */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x0); /* CP_CSR9[0:0]:MCU Reset */
	/* Step2: load binary file to 32K byte size SRAM */
	/* If SRAM have been loaded, this step can bypass */
	/* Please follow the flow in the chapter Loading Firmware to SRAM */
	/* Step3: API configuration */
	/* Configure CS calibration BYPASS enable */
	if (dev->hwver >= 0x10) {
		if (hi_ponlink_reg_bits_read(dev, hi_cp_csr(0xd), 0x7, 0x5) == 0x4) /* CP_CSR13[7:5]:TECHNODE */
			hi_ponlink_reg_bits_write(dev, hi_topapi_csr(0), 0x5, 0x4, 0x1);
			/* TOPAPI_CSR0[5:4]:CHIP_TYPE_API */
		else
			hi_ponlink_reg_bits_write(dev, hi_topapi_csr(0), 0x5, 0x4, 0x0);
	}
	/* There is bypass API */
	/* CMUCALBYPASS_API default value is 0x0 */
	if (info->cs_div.clk_sel != 0)
		hi_ponlink_reg_bits_write(dev, hi_csapi_csr(1), 0xf, 0xf, 0);
		/* CSAPI_CSR1[15:15]:bypass calibration bypass control */
	else
		hi_ponlink_reg_bits_write(dev, hi_csapi_csr(1), 0xf, 0xf, 1);
		/* CSAPI_CSR1[15:15]:not bypass calibration bypass control */

	/* default value is 0x0 */
	hi_ponlink_reg_bits_write(dev, hi_csapi_csr(1), 0xe, 0xe, 0); /* CSAPI_CSR1[14:14]:not bypass CS0 calibration */
	/* default value is 0x1 */
	hi_ponlink_reg_bits_write(dev, hi_csapi_csr(1), 0xd, 0xd, 1); /* CSAPI_CSR1[13:13]:bypass CS1 calibration */
	/* enable CS calibration */
	hi_ponlink_reg_bits_write(dev, hi_csapi_csr(0), 0xf, 0xf, 0x1);
	/* CSAPI_CSR0[15:15]:CS global calibration enable */

	/* Step4: release MCU from reset */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x1); /* CP_CSR9[0:0]:Enable MCU */
	/* Step5: monitor TOP_FSM_DONE until calibration finished */
	/* TOPAPI_CSR0[15:15]:check Top FSM is done */
	/* Wait for calibration to complete by checking status of TOP_FSM_DONE 100 */
	check_count = 0;
	do {
		check_count++;
		udelay(0x32); /* delay 50us */
	} while ((hi_ponlink_reg_bits_read(dev, hi_topapi_csr(0), 0xf, 0xf) == 0x0) && (check_count < 0x64));

	/* Step6: check result and reset MCU again */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x0); /* CP_CSR9[0:0]:Reset MCU */
	/* disable CS calibration */
	hi_ponlink_reg_bits_write(dev, hi_csapi_csr(0), 0xf, 0xf, 0x0);
	/* hi_csapi_csr[15:15]:CS global calibration enable */

	if (check_count >= 0x64) {
		pr_err("clock_top_fw_calibration timeout\n");
		return -HI_RET_TIMEOUT;
	}

	return HI_RET_SUCC;
}

/**
 * @brief DS general settings before calibration, rx
 * dsIndex: the Ds lane number that should be do Ds configuration before calibration
 * DS power up sequence and data rate configurations.
 */
static void ds_cfg_before_calibration_rx(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_ds_info *info = ds_info(sdev, ds);
	struct hi_ponlink10t28v1_total_info *ponlink_info = &sdev->info;

	/* Step3: RX configuration. */
	/* Set Rx bit order, 0=LSB first, 1=MSB */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0), 0xb, 0xb, info->ds.rx.msb);
	/* DSRX_CSR0[11:11]:the serial bit order */
	/* Set Rx data polarity */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0), 0xc, 0xc, info->rx_invert);
	/* DSRX_CSR0[12:12]:RX data polarity */
	/* Set RX rate mode */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 1), 0x8, 0x7, info->div.rx_rate);
	/* DSRX_CSR1[8:7]:RX bit rate mode */
	/* Set RX data width */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 1), 0xb, 0x9, info->div.rx_witdth);
	/* DSRX_CSR1[11:9]:Rx parallel bus width */

	/* set CDR register */
	/* phase_gain 3;freq_gain 2;freq_atten 1;jtf_intthresh 2;jtf_gain 1:jtf_sdthresh 2 */
	/* PUG condition:rxdatarate >= 5Gbps(5000000000),the same as follows */
	if (ponlink_info->cs_div.clk_sel != 0) {
		if (dev->hwver >= 0x10)
			hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xc, 0xa, 0x4);
			/* DSRX_CSR3[12:10]:CDR phase gain */
		else
			hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xc, 0xa, 0x3);
			/* DSRX_CSR3[12:10]:CDR phase gain */

		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xe, 0xd, 0x2);
		/* DSRX_CSR3[14:13]:CDR frequency gain */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0x9, 0x8, 0x1);
		/* DSRX_CSR3[9:8]:Num of dither bits of the first integral */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0xd, 0xc, 0x2);
		/* DSRX_CSR7[13:12]:Integrator threshold for JTF */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0x9, 0x7, 0x1);
		/* DSRX_CSR7[9:7]:JTF gain control */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0xb, 0xa, 0x2);
		/* DSRX_CSR7[11:10]:Sigmadelta threshold for JTF */
	} else {
	/* set CDR register: rxdatarate < 5Gbps */
	/* phase_gain 1;freq_gain 0;freq_atten 3;jtf_intthresh 2;jtf_gain 1:jtf_sdthresh 2 */
	/* CDRPHSGN phase_gain 1 */
		if (dev->hwver >= 0x10)
			hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xc, 0xa, 0x4);
			/* DSRX_CSR3[12:10]:CDR phase gain */
		else
			hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xc, 0xa, 0x2);
			/* DSRX_CSR3[12:10]:CDR phase gain */

		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0xe, 0xd, 0x0);
		/* DSRX_CSR3[14:13]:CDR frequency gain */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x3), 0x9, 0x8, 0x2);
		/* DSRX_CSR3[9:8]:Num of dither bits of the first integral */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0xd, 0xc, 0x2);
		/* DSRX_CSR7[13:12]:Integrator threshold for JTF */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0x9, 0x7, 0x1);
		/* DSRX_CSR7[9:7]:JTF gain control */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0xb, 0xa, 0x2);
		/* DSRX_CSR7[11:10]:Sigmadelta threshold for JTF */
	}

	/* customers need to scan the Green Box to fine the optimal value of these CTLE coefficients. */
	/* If not, please use the default value. */
	/* Set CTLE releated registers DSRX_CSR37/DSRX_CSR56/DSRX_CSR20 */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x14), 0xf, 0xd, 0x0);
	/* DSRX_CSR20[15:13]:Input passive attenuator control */

	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x25), 0xf, 0xc, 0x4);
	/* DSRX_CSR37[15:12]:CTLE EQ stage1 BOOST control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x25), 0xb, 0xa, 0x0);
	/* DSRX_CSR37[11:10]:CTLE EQ stage1 HFZERO control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x25), 0x9, 0x8, 0x0);
	/* DSRX_CSR37[9:8]:CTLE EQ stage1 BOOST control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x25), 0x7, 0x6, 0x0);
	/* DSRX_CSR37[7:6]:CTLE EQ stage1 HFZERO control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x25), 0x5, 0x2, 0x0);
	/* DSRX_CSR37[5:2]:CTLE EQ stage1 SQUELCH control */

	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x14), 0xc, 0x9, 0x4);
	/* DSRX_CSR20[12:9]:CTLE GAIN stage1 GAIN control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x38), 0xf, 0xe, 0x0);
	/* DSRX_CSR56[15:14]:CTLE GAIN stage1 HFZERO control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x38), 0xb, 0x8, 0x4);
	/* DSRX_CSR56[11:8]:CTLE GAIN stage2 GAIN control */
	hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x38), 0xd, 0xc, 0x0);
	/* DSRX_CSR56[13:12]:CTLE GAIN stage2 HFZERO control */

	return;
}

/**
 * @brief DS general settings before calibration, tx
 */
static void ds_cfg_before_calibration_tx(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_ds_info *info = ds_info(sdev, ds);

	/* Step4: TX configuration. */
	/* TX data path configuration */
	/* set TX clk configure */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 1), 1, 0, info->div.p); /* DSTX_CSR1[1:0]:p div */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 1), 0x3, 0x2, info->div.a); /* DSTX_CSR1[3:2]:a div */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x1c), 0x3, 0x2, info->div.t2); /* DSTX_CSR28[3:2]:t div 2 */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x1c), 1, 0, info->div.t1); /* DSTX_CSR28[1:0]:t div 1 */

	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 1), 0xe, 0xe, info->ds.tx.msb);
	/* DSTX_CSR1[14:14]:Tx bit order */

	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 1), 0xd, 0xd, info->tx_invert);
	/* DSTX_CSR1[13:13]:Tx polarity */

	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0x9, 0x8, info->div.tx_rate);
	/* DSTX_CSR7[9:8]:TX bit rate mode select */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0xc, 0xa, info->div.tx_witdth);
	/* DSTX_CSR7[12:10]:TX parallel bus width */

	/* customers need to scan the Green Box to fine the optimal value of these FIR coefficients. */
	/* If not, please use the default value. */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x11), 0xf, 0xb, 0x0);
	/* DSTX_CSR17[15:11]:Pre2 tap coefficients */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x11), 0xa, 0x6, 0x0);
	/* DSTX_CSR17[10:6]:Pre1 tap coefficients */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x11), 0x5, 0, 0x3f);
	/* DSTX_CSR17[5:0]:Main tap coefficients */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x12), 0xf, 0xb, 0x0);
	/* DSTX_CSR18[15:11]:Post1 tap coefficients */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x12), 0xa, 0x6, 0x0);
	/* DSTX_CSR18[10:6]:Post2 tap coefficients */

	/* Set xPON application */
	if (info->ds.tx_clk_sel == HI_SERDES_CLK_JTF) {
	/* MUST be Master Mode in xPON Applications */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0xf, 0xd, 0); /* DSTX_CSR7[15:13]:TX phase align mode */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0x7, 0x6, 0x3);
	/* DSTX_CSR7[7:6]:clock derived from one of the clock spines */
	} else {
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0xf, 0xd, 0x0); /* DSTX_CSR7[15:13]:TX phase align mode */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x7), 0x7, 0x6, 0x3);
	/* DSTX_CSR7[7:6]:clock derived from one of the clock spines */
	}

	/* Set TX Data Source, 0=Core Data, 1=RX Parallel Data, 2=BIST PRBS Generator */
	hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 1), 0xc, 0xb, 0);
	/* DSTX_CSR1[12:11]:the parallel TX data to be sent */

	return;
}

/**
 * @brief DS general settings before calibration
 */
static void ds_cfg_before_calibration(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	struct hi_serdes_dev *dev = &sdev->dev;

	if (dev->hwver >= 0x10) {
		/* Set Bias mode and regulator voltage */
		if (dev->hwver != 0x40) {
			hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0x8), 0xe, 0xe, 0x1); /* DSCLK_CSR8[14]:DSBIASRCVTEST */
		} else {
			hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0x8), 0xe, 0xe, 0x0); /* DSCLK_CSR8[14]:DSBIASRCVTEST */
		}
		hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0xb), 0xf, 0xd, 0x2); /* DSCLK_CSR11[15:13]:DSREGDRVLEVEL */
		hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0xb), 0x8, 0x4, 0x0); /* DSCLK_CSR11[8:4]:DSREGDRVPATDEPSRC */
	}

	if (dev->hwver == 0x40) { /* PUG */
		/* DSCLKPIDRVPWRDB DSCLK_CSR11 bit 2 set 0x1; */
		hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0xb), 0x2, 0x2, 0x1);
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0xb), 0xf, 0xf, 0x1); /* RXPWRDNB DSRX_CSR11 bit 15 set 0x1; */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0x0), 0xd, 0xd, 0x1); /* TXPWRDB DSTX_CSR0 bit 13 set 0x1; */
		udelay(10); /* wait 10us */
	}
	ds_cfg_before_calibration_rx(sdev, ds);

	/* Step4: TX configuration. */
	ds_cfg_before_calibration_tx(sdev, ds);

	return;
}

/**
 * @brief DS general settings after calibration
 */
static int32_t ds_cfg_after_calibration(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	uint32_t check_count;
	struct hi_serdes_dev *dev = &sdev->dev;
	struct hi_ponlink10t28v1_ds_info *info = ds_info(sdev, ds);
	uint32_t rate_mode = hi_ponlink_reg_bits_read(dev, hi_dsrx_csr(ds, 1), 0x8, 0x7); /* DSRX_CSR1[8:7]:rate_mode */
	/* Step 1: Disable RX's edge channel and its correlated clock path in the non-full rate */
	if (rate_mode != 0x0) {
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 1), 0xf, 0xf, 0x0);
		/* DSRX_CSR1[15:15]:disable center and edge coarse align */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0), 0x9, 0x9, 0x1);
		/* DSRX_CSR0[9:9]:enable edge data comes from center sampling */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x1c), 1, 1, 0x0);
		/* DSRX_CSR28[1:1]:power down the edge channel */
	} else {
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 1), 0xf, 0xf, 0x1);
		/* DSRX_CSR1[15:15]:enable center and edge coarse align */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0), 0x9, 0x9, 0x0);
		/* DSRX_CSR0[9:9]:disable edge data comes from center sampling */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x1c), 1, 1, 0x1);
		/* DSRX_CSR28[1:1]:power up the edge channel */
	}

	/* Step 2: Enable JTF if necessary */
	if (info->ds.tx_clk_sel == HI_SERDES_CLK_JTF)
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0x7), 0xf, 0xf, 0x1);
		/* DSRX_CSR7[15:15]:Set xPON application */

	if (dev->hwver == 0x10 || dev->hwver == 0x40) {
		/* Fix RX term code */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0xf), 0xf, 0xc, 0x7);
		/* DSRX_CSR15[15:12]:RXTERMCALCODE */
		/* Fix TX driver term code and trigger a FIR mapping */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0xc), 0xd, 0x8, 0x20);
		/* DSTX_CSR12[13:8]:TXDRVNCALUP */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0xc), 0x7, 0x2, 0x20);
		/* DSTX_CSR12[7:2]:TXDRVNCALDN */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0xf), 0xf, 0xe, 0x2);
		/* DSTX_CSR15[15:14]:TXTERMCALMODE */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0), 0xe, 0xe, 0x0);
		/* DSTX_CSR0[14]:TXFIRTAPSTART */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0), 0xe, 0xe, 0x1);
		/* DSTX_CSR0[14]:TXFIRTAPSTART */

		check_count = 0;
		do {
			check_count++;
			udelay(1);
		} while ((check_count <= 0x64) && /* 100 conut */
			 (hi_ponlink_reg_bits_read(dev, hi_dstx_csr(ds, 0), 0xe, 0xe) == 1)); /* ds0 bit14 */

		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0xf), 0xf, 0xe, 0x0);
		/* DSTX_CSR15[15:14]:TXTERMCALMODE */
		if (check_count > 0x64) {
			pr_err("ds_cfg_after_calibration timeout\n");
			return -HI_RET_TIMEOUT;
		}
	}
	return HI_RET_SUCC;
}

/**
 * @brief calibration DS by using FW
 */
static int32_t ds_fw_calibration(struct hi_serdes_dev *dev, uint32_t ds)
{
	uint32_t check_count;

	/* Step1: hold MCU in reset mode */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x0); /* CP_CSR9[0:0]:Reset MCU */
	/* Step2: load binary file to 16K byte size SRAM */
	/* If SRAM have been loaded, this step can bypass */
	/* Please follow the flow in the chapter Loading Firmware to SRAM */
	/* Step3: API configuration */
	if (dev->hwver >= 0x10) {
		if (hi_ponlink_reg_bits_read(dev, hi_cp_csr(0xd), 0x7, 0x5) == 0x4) /* CP_CSR13[7:5]:TECHNODE */
			hi_ponlink_reg_bits_write(dev, hi_topapi_csr(0), 0x5, 0x4, 0x1);
			/* TOPAPI_CSR0[5:4]:CHIP_TYPE_API */
		else
			hi_ponlink_reg_bits_write(dev, hi_topapi_csr(0), 0x5, 0x4, 0x0);
			/* TOPAPI_CSR0[5:4]:CHIP_TYPE_API */
	}
	/* DSCLK cal releated bypass */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xf, 0xf, 0x0);
	/* DSAPI_CSR1[15:15]:not bypass DSCLKLOWOFFCALBYPASSUP */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xe, 0xe, 0x0);
	/* DSAPI_CSR1[14:14]:not bypass DSCLKLOWOFFCALBYPASSDN */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xd, 0xd, 0x0);
	/* DSAPI_CSR1[13:13]:not bypass TXCPDCCCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xc, 0xc, 0x0);
	/* DSAPI_CSR1[12:12]:not bypass TXDRVTERMCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xb, 0xb, 0x0);
	/* DSAPI_CSR1[11:11]:not bypass RXTERMCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0xa, 0xa, 0x0);
	/* DSAPI_CSR1[10:10]:not bypass RXCTLELOADREPCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x2, 0x2, 0x1);
	/* DSAPI_CSR1[10:10]:bypass TX2RXLPBKCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x9, 0x9, 0x0);
	/* DSAPI_CSR1[9:9]:not bypass RXALOSOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x8, 0x8, 0x0);
	/* DSAPI_CSR1[8:8]:not bypass RXCTLEOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x7, 0x7, 0x0);
	/* DSAPI_CSR1[7:7]:not bypass RXISUMOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x5, 0x5, 0x0);
	/* DSAPI_CSR1[5:5]:not bypass RXCENTERSAOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x4, 0x4, 0x0);
	/* DSAPI_CSR1[4:4]:not bypass RXEDGESAOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x6, 0x6, 0x0);
	/* DSAPI_CSR1[6:6]:not bypass RXMONOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 1), 0x3, 0x3, 0x0);
	/* DSAPI_CSR1[3:3]:not bypass RXMONSAOFSTCAL */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 0), 0xf, 0xf, 0x1);
	/* DSAPI_CSR0[15:15]:DS Calibration enable */

	/* Step4: release MCU from reset */
	hi_ponlink_reg_bits_write(dev, hi_topapi_csr(0), 0xf, 0xf, 0x0); /* TOPAPI_CSR0[15:15]:Top FSM is running */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x1); /* CP_CSR9[0:0]:Enable MCU */

	/* Step5: monitor TOP_FSM_DONE until calibration finished */
	/* TOPAPI_CSR0[15:15]:check Top FSM is done */
	/* Wait for calibration to complete by checking status TOP_FSM_DONE 1000time */
	check_count = 0;
	do {
		check_count++;
		udelay(0x3E8); /* delay 1000 us */
	} while ((hi_ponlink_reg_bits_read(dev, hi_topapi_csr(0), 0xf, 0xf) == 0x0) && (check_count < 0x3E8));

	/* Step6 check result and hold MCU in reset again */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x0); /* CP_CSR9[0:0]:Reset MCU */

	/* Disable DS calibration */
	hi_ponlink_reg_bits_write(dev, hi_dsapi_csr(ds, 0), 0xf, 0xf, 0x0);
	/* DSAPI_CSR0[15:15]:DS Calibration disable */

	if (check_count >= 0x3E8) {
		pr_err("ds_fw_calibration timeout\n");
		return -HI_RET_TIMEOUT;
	}
	return HI_RET_SUCC;
}

static int32_t hi_ponlink_fw_init(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	int32_t ret;

	/* 1.Maro power up and Reset */
	/* 2.Configure before calibration */
	cmu_cfg_before_calibration(sdev);
	cs_cfg_before_calibration(sdev);
	/* 3.Load firmware SRAM */
	/* 4.Clock Top calibration */
	ret = clock_top_fw_calibration(sdev);
	if (ret != HI_RET_SUCC)
		return ret;
	/* 5.Dataslice (DS) calibration */
	ds_cfg_before_calibration(sdev, ds);
	ret = ds_fw_calibration(dev, ds);
	if (ret != HI_RET_SUCC)
		return ret;
	ret = ds_cfg_after_calibration(sdev, ds);
	return ret;
}

static int32_t hi_ponlink_cmu_clk_get(uint64_t inclk, uint64_t outclk, const struct hi_cmu_clk **cmuclk)
{
	const struct hi_cmu_clk *tmp = NULL;
	uint32_t i, size;

	size = hi_array_size(g_cmu_clk);
	for (i = 0; i < size; i++) {
		if ((g_cmu_clk[i].outclk != outclk) || (g_cmu_clk[i].inclk != inclk)) {
			continue;
		}
		tmp = &g_cmu_clk[i];
		break;
	}

	if (tmp == NULL)
		return -HI_RET_ITEM_NOTEXIST;

	*cmuclk = tmp;
	return HI_RET_SUCC;
}


static int32_t hi_ponlink_cs_clk_exist(uint32_t clk_sel, uint64_t clk_in0, uint64_t inclk,
				     const struct hi_cmu_clk **cmuclk)
{
	int32_t ret;

	if (!clk_sel && inclk == clk_in0) {
		return HI_RET_SUCC;
	} else if (clk_sel) {
		ret = hi_ponlink_cmu_clk_get(clk_in0, inclk, cmuclk);
		return ret;
	} else {
		return -HI_RET_FAIL;
	}
}
static int32_t hi_ponlink_cs_clk_get(struct hi_ponlink10t28v1_dev *sdev, uint64_t outclk,
				     const struct hi_cs_clk **csclk, const struct hi_cmu_clk **cmuclk)
{
	const struct hi_cs_clk *tmp = NULL;
	uint32_t i, size;
	const struct hi_cs_clk *cs_clk = NULL;
	int32_t ret;

	if (sdev->dev.hwver == 0x40) {
		cs_clk = g_cs_clk_v40;
		size = hi_array_size(g_cs_clk_v40);
	} else {
		cs_clk = g_cs_clk;
		size = hi_array_size(g_cs_clk);
	}

	for (i = 0; i < size; i++) {
		if (cs_clk[i].outclk == outclk) {
			if (cs_clk[i].div.clk_sel == 1 && g_ponlink_cmu_ctrl == HI_PONLINK10T28V1_CMU_NOT_SELECT)
				continue;
			ret = hi_ponlink_cs_clk_exist(cs_clk[i].div.clk_sel, sdev->clk_in0, cs_clk[i].inclk, cmuclk);
			if (ret == HI_RET_SUCC) {
				tmp = &cs_clk[i];
				break;
			}
		}
	}

	if (tmp == NULL)
		return -HI_RET_ITEM_NOTEXIST;

	*csclk = tmp;
	return HI_RET_SUCC;
}

static int32_t hi_ponlink_ds_clk_get(const struct hi_serdes_dev *dev, enum hi_serdes_mode mode,
	const struct hi_ds_clk **dsclk)
{
	uint32_t i;
	const struct hi_ds_clk *clk = NULL;
	const struct hi_ds_clk *tmp_clk;
	uint32_t size;

	if (dev->hwver == 0x40) {
		tmp_clk = g_ds_clk_v40;
		size = hi_array_size(g_ds_clk_v40);
	} else {
		tmp_clk = g_ds_clk;
		size = hi_array_size(g_ds_clk);
	}
	for (i = 0; i < size; i++) {
		if (tmp_clk[i].mode == mode) {
			clk = &tmp_clk[i];
			break;
		}
	}

	if (clk == NULL)
		return -HI_RET_ITEM_NOTEXIST;

	*dsclk = clk;
	return HI_RET_SUCC;
}

static void hi_ponlink_cmu_clk_set(const struct hi_cmu_clk *clk, struct hi_cmu_div *div)
{
	if (clk == NULL || div == NULL)
		return;

	*div = clk->div;
	return;
}

static int32_t hi_adapt_in(uint32_t idx, const uint8_t a[], uint32_t size)
{
	uint32_t i;

	for (i = 0; i < size; i++) {
		if (a[i] == idx)
			return i;
	}
	return 0;
}

static void hi_ponlink_cs_clk_set(const struct hi_cs_clk *clk, struct hi_cs_div *div)
{
	const uint8_t k[] = { 2, 4, 8, 1 };
	const uint8_t m[] = { 8, 16, 10, 20 };

	*div = clk->div;
	div->k = hi_adapt_in(div->k, k, hi_array_size(k));
	div->m = hi_adapt_in(div->m, m, hi_array_size(m));
	return;
}

static void hi_ponlink_ds_clk_set(const struct hi_ds_clk *clk, struct hi_ds_div *div)
{
	const uint8_t t1[] = { 0,  66, 33, 10 };  /* scale 8 */
	const uint8_t t2[] = { 0,  1,  2,  4 };
	const uint8_t p[] = { 4,  5,  8,  10 };
	const uint8_t witdth[] = { 16, 20, 32, 40,  10 };
	const uint8_t rate[] = { 1,  2,  4,  8 };
	const uint8_t a[] = { 1,  2,  4,  4 };

	*div = clk->div;
	div->t1 = hi_adapt_in((div->t1 * 0x8 / 0x3E8), t1, hi_array_size(t1)); /* t1*8/1000 */
	div->t2 = hi_adapt_in(div->t2, t2, hi_array_size(t2));
	div->p = hi_adapt_in(div->p, p, hi_array_size(p));
	div->tx_witdth = hi_adapt_in(div->tx_witdth, witdth, hi_array_size(witdth));
	div->tx_rate = hi_adapt_in((0x3E8 / div->tx_rate), rate, hi_array_size(rate)); /* 1000/rate */
	div->a = hi_adapt_in(div->a, a, hi_array_size(a));
	div->rx_witdth = hi_adapt_in(div->rx_witdth, witdth, hi_array_size(witdth));
	div->rx_rate = hi_adapt_in((0x3E8 / div->rx_rate), rate, hi_array_size(rate)); /* 1000/rate */
	return;
}

static int32_t hi_ponlink_info_init(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds,
				    enum hi_serdes_mode mode, const struct hi_serdes_ds *attr)
{
	int32_t ret;
	const struct hi_cmu_clk *cmuclk = NULL;
	const struct hi_cs_clk *csclk = NULL;
	const struct hi_ds_clk *dsclk = NULL;
	struct hi_ponlink10t28v1_total_info *total_info = &sdev->info;
	struct hi_ponlink10t28v1_ds_info *info = ds_info(sdev, ds);

	/* get clock para */
	ret = hi_ponlink_ds_clk_get(&sdev->dev, mode, &dsclk);
	if (ret != HI_RET_SUCC)
		return ret;

	ret = hi_ponlink_cs_clk_get(sdev, dsclk->inclk, &csclk, &cmuclk);
	if (ret != HI_RET_SUCC)
		return ret;

	hi_ponlink_ds_clk_set(dsclk, &info->div);
	hi_ponlink_cs_clk_set(csclk, &total_info->cs_div);
	if (csclk->div.clk_sel != 0)
		hi_ponlink_cmu_clk_set(cmuclk, &total_info->cmu_div);

	total_info->cmu_clk = cmuclk;
	total_info->cs_clk = csclk;
	info->mode = mode;
	info->ds_clk = dsclk;
	info->ds = *attr;
	eye_phase_get(sdev, ds, info->phase);

	return HI_RET_SUCC;
}

int32_t hi_ponlink10t28v1_init(struct hi_ponlink10t28v1_dev *sdev, uint32_t ds, enum hi_serdes_mode mode,
			       const struct hi_serdes_ds *attr)
{
	struct hi_serdes_dev *dev = &sdev->dev;
	int32_t ret;

	if (dev == NULL)
		return -HI_RET_FAIL;
	if (ds >= dev->ds_num) {
		dev_err(dev->udev, "ds err. ds:%d ds_num:%d\n", ds, dev->ds_num);
		return -HI_RET_FAIL;
	}
	ret = hi_ponlink_info_init(sdev, ds, mode, attr);
	if (ret != HI_RET_SUCC) {
		dev_err(dev->udev, "hi_ponlink_info_init fail. ds:%d mode:%d\n", ds, mode);
		return ret;
	}

	ret = hi_ponlink_fw_init(sdev, ds);
	if (ret != 0)
		dev_err(dev->udev, "hi_ponlink_fw_init fail.\n");

	return ret;
}

/**
 * @brief Lane Power Up or Down
 */
static void lane_power(struct hi_serdes_dev *dev, uint32_t ds, uint32_t enable)
{
	if (enable) {
		/* Power up PI driver */
		hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0xb), 0x2, 0x2, 1);
		/* DSCLK_CSR11[2:2]:DSCLK PI driver power on */
		udelay(0x32); /* delay 50us */
		/* Powerup TX */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0), 0xd, 0xd, 1);
		/* DSCLK_CSR0[13:13]:TX analog global power on */
		udelay(0x32);
		/* Power up RX */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0xb), 0xf, 0xf, 1);
		/* DSRX_CSR11[15:15]:RX analog global power on */
		udelay(0x32);
	} else {
		/* Power down TX */
		hi_ponlink_reg_bits_write(dev, hi_dstx_csr(ds, 0), 0xd, 0xd, 0);
		/* DSCLK_CSR0[13:13]:TX analog global power down */
		udelay(0x32);
		/* Power down RX */
		hi_ponlink_reg_bits_write(dev, hi_dsrx_csr(ds, 0xb), 0xf, 0xf, 0);
		/* DSRX_CSR11[15:15]:RX analog global power down */
		udelay(0x32);
		/* Power down PI driver */
		hi_ponlink_reg_bits_write(dev, hi_dsclk_csr(ds, 0xb), 0x2, 0x2, 0);
		/* DSCLK_CSR11[2:2]:DSCLK PI driver power down */
		udelay(0x32);
	}
	return;
}

void macro_power_up(struct hi_serdes_dev *dev)
{
	uint32_t i;

	/* Lane Power Up means enable DS analog to get DS ready for the Mission mode. */
	for (i = 0; i < dev->ds_num; i++)  /* NUM_DS is the total number of dataslice in a macro. */
		lane_power(dev, i, HI_TRUE);
	return;
}

/**
 * @brief load firmware to sram.
 */
void load_firmware_to_sram(struct hi_serdes_dev *dev, const uint8_t *data, uint32_t len)
{
	uint32_t i, tmp;

	if (dev->hwver >= 0x10) {
		/* Bypass ECC and disable ECC error protection */
		hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x10), 1, 1, 0x0); /* CP_CSR16[1]:INSTRECCEN */
		hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x10), 0, 0, 0x0); /* CP_CSR16[0]:DATAECCEN */
		/* Enable ECC function */
		hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x6), 0x8, 0x8, 0x1); /* CP_CSR6[8]:ECCBYPASS */
	}

	/* Step1: hold MCU in reset mode */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x9), 0, 0, 0x0); /* CP_CSR9[0:0]:Enable MCU */
	/* Step2: Load firmware */
	/* Load SRAM with binary file at starting location 0x10000 */
	/* PonLink10T28V100_FW_SRAM is byte array that come from firmware bin document */
	/* WriteAHB(Addr, wData) is a common function for register access. */
	for (i = 0; i + 1 < len; i += 0x2) { /* uint8 array, write 16bit every time, += */
		tmp = data[i] | (((uint32_t)data[i + 1]) << 0x8);
		sdev_write(dev, 0x10000 + i, tmp);
	}
	/* Setp3: Clear ecc2bit interrupt */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0xa), 0xa, 0xa, 0x0); /* CP_CSR10[10:10]:no ecc 2bit  error */
	/* Setp4: ECC2BIT interrupt enable */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0xb), 0xa, 0xa, 0x1); /* CP_CSR11[10:10]:ECC 2bit error interrupt Mask */
	/* Ecc error protection */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x10), 1, 1, 0x1); /* CP_CSR16[1:1]:instruction ecc enable */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x10), 0, 0, 0x1); /* CP_CSR16[0:0]:data SRAM ecc enable */
	/* Enable ecc function */
	hi_ponlink_reg_bits_write(dev, hi_cp_csr(0x6), 0x8, 0x8, 0x0); /* CP_CSR6[8:8]:not bypass ecc function */

	return;
}
/**
 * @brief get patch version
 */
int32_t hi_ponlink10t28v1_patch_ver_get(struct hi_ponlink10t28v1_dev *sdev, const uint8_t *data, uint32_t len)
{
	uint32_t i;
	struct hi_ponlink10t28v1_total_info *info = &sdev->info;

	if (len < (PATCH_VER_OFFSET + PATCH_VER_SIZE))
		return -HI_RET_FAIL;

	for (i = 0; i < PATCH_VER_SIZE; i++)
		info->patch_ver[i] = data[i + PATCH_VER_OFFSET];

	return HI_RET_SUCC;
}
