/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2014-2019. All rights reserved.
 * Description: header files
 * Author: hsan
 * Create: 2014-3-09
 * History: 2019-1-29 hsan code restyle
 */

#ifndef __HI_MAP_H__
#define __HI_MAP_H__

/* sysctrl */
#define HI_REG_BASE_SCTL                   0x10100000U
#define HI_REG_IOSIZE_SCTL                 0x1000

/* timer */
#define HI_REG_BASE_TIMER0                 0x10104000
#define HI_REG_BASE_TIMER1                 0x10104020
#define HI_REG_IOSIZE_TIMER01              0x1000
#define HI_REG_BASE_TIMER2                 0x10105000
#define HI_REG_BASE_TIMER3                 0x10105020
#define HI_REG_IOSIZE_TIMER23              0x1000
#define HI_REG_BASE_TIMER4                 0x10116000
#define HI_REG_BASE_TIMER5                 0x10116020
#define HI_REG_IOSIZE_TIMER45              0x1000
#define HI_REG_BASE_TIMER6                 0x10117000
#define HI_REG_BASE_TIMER7                 0x10117020
#define HI_REG_IOSIZE_TIMER67              0x1000

/* gpio */
#define HI_REG_BASE_GPIO0                  0x10106000
#define HI_REG_BASE_GPIO1                  0x10107000
#define HI_REG_BASE_GPIO2                  0x10108000
#define HI_REG_IOSIZE_GPIO                 0x1000

/* uart */
#define HI_REG_BASE_UART0                  0x1010E000
#define HI_REG_IOSIZE_UART0                0x1000
#define HI_REG_BASE_UART1                  0x1010F000
#define HI_REG_IOSIZE_UART1                0x1000
#define HI_REG_BASE_UART2                  0x10118000
#define HI_REG_IOSIZE_UART2                0x1000

/* spi */
#define HI_REG_BASE_SPI0                   0x10110000
#define HI_REG_IOSIZE_SPI0                 0x1000
#define HI_REG_BASE_SPI1                   0x10114000
#define HI_REG_IOSIZE_SPI1                 0x1000
#define HI_REG_BASE_SPI2                   0x10119000
#define HI_REG_IOSIZE_SPI2                 0x1000

/* i2c */
#define HI_REG_BASE_I2C0                   0x10111000
#define HI_REG_IOSIZE_I2C0                 0x1000
#define HI_REG_BASE_I2C1                   0x10112000
#define HI_REG_IOSIZE_I2C1                 0x1000
#define HI_REG_BASE_I2C2                   0x1011a000
#define HI_REG_IOSIZE_I2C2                 0x1000

/* sci */
#define HI_REG_BASE_SCI                    0x10113000
#define HI_REG_IOSIZE_SCI                  0x1000

/* pci */
#define HI_REG_BASE_PCIE0                  0x10160000
#define HI_REG_IOSIZE_PCIE0                0x4000
#define HI_REG_BASE_PCIE1                  0x101640000
#define HI_REG_IOSIZE_PCIE1                0x4000
#define HI_REG_BASE_MISC                   0x10161000
#define HI_REG_IOSIZE_MISC                 0x5000

/* ddrc */
#define HI_REG_BASE_DDRC                   0x10170000
#define HI_REG_IOSIZE_DDRC                 0x4000

/* A9 peripheral */
#define HI_REG_BASE_A9_PERI                0x10180000
#define HI_REG_IOSIZE_A9_PERI              0x2000
#define HI_REG_BASE_GIC_DIST               0x10181000
#define HI_REG_BASE_GIC_CPU                0x10180100

/* A9 APB slave */
#define HI_REG_BASE_A9_APB                 0x10200000
#define HI_REG_IOSIZE_A9_APB               0x200000

/* CORTTX-A9 MPCORE MEMORY REGION */
#define HI_REG_A9_PERI_SCU                 0x0000
#define HI_REG_A9_PERI_GIC_CPU             0x0100
#define HI_REG_A9_PERI_GLOBAL_TIMER        0x0200
#define HI_REG_A9_PERI_PRI_TIMER_WDT       0x0600
#define HI_REG_A9_PERI_GIC_DIST            0x1000
#define HI_REG_A9_SC_LOCAL_TIMER           0x600

/* L2 cache */
#define HI_REG_BASE_L2CACHE                0x10400000
#define HI_REG_HI5662Y_L2CACHE             0x7F000000
#define HI_REG_IOSIZE_L2CACHE              0x1000

/* FMC /SFC /NANDC */
#define HI_REG_BASE_FMC_MEM0               0x1c000000
#define HI_REG_IO_SIZE_FMC_MEM0            0x100000
#define HI_REG_BASE_FMC                    0x10A20000
#define HI_REG_IOSIZE_FMC                  0x10000
#define HI_REG_BASE_SFC                    0x10A20000
#define HI_REG_IOSIZE_SFC                  0x10000
#define HI_REG_BASE_NANDC                  0x10A30000
#define HI_REG_IOSIZE_NANDC                0x10000

/* usb xHCI */
#define HI_REG_BASE_XHCI                   0x10A50000
#define HI_REG_IO_SIZE_XHCI                0x10000
#define HI_REG_IRQ_NUM_XHCI                71

/* pie */
#define HI_REG_BASE_PIE                    0x10a70000
#define HI_REG_IO_SIZE_PIE                 0x10000

/* local bus */
#define HI_REG_BASE_LOCALBUS               0x10a80000
#define HI_REG_IO_SIZE_PIE                 0x10000

/* SATA */
#define HI_REG_BASE_SATA                   0x10ad0000
#define HI_REG_IO_SIZE_SATA                0x10000

/* SDIO */
#define HI_REG_BASE_SDIO                   0x10B00000
#define HI_REG_IO_SIZE_SDIO                0x10000

/* CRG */
#define HI_REG_BASE_CRG                    0x14880000
#define HI_REG_IOSIZE_CRG                  0x1000

/* MDIO */
#define HI_REG_BASE_MDIO0                  0x14600000
#define HI_REG_BASE_MDIO1                  0x14680000

/* IOMUX */
#define HI_REG_BASE_IOMUX                  0x14900000
#define HI_REG_IOSIZE_MUX                  0x1000
#define HI_REG_IOMUX_SEL0                  0x14900140
#define HI_REG_IOMUX_SEL1                  0x14900144
#define HI_REG_IOMUX_SEL2                  0x14900148
#define HI_REG_FUNCTION_LVL2_SEL_0         0x1490014c
#define HI_REG_FUNCTION_LVL2_SEL_1         0x14900150
#define HI_REG_FUNCTION_LVL2_SEL_2         0x14900154
#define HI_REG_FUNCTION_LVL3_SEL_0         0x14900158
#define HI_REG_FUNCTION_LVL3_SEL_1         0x1490015c
#define HI_REG_FUNCTION_LVL3_SEL_2         0x14900160

/* LSW */
#define HI_REG_BASE_GLB_BA                 0x1100001c
#define HI_REG_BASE_EQM                    0x11200000
#define HI_REG_BASE_OPP                    0x12400000
#define HI_REG_BASE_L2                     0x12180000
#define HI_REG_BASE_PUB                    0x12480000
#define HI_REG_BASE_MCC                    0x12380000

/* gic irq table */
#define HI_GIC_IRQ_START                   32
#define HI_GIC_IRQ_MAX                     1020

#define HI_GIC_NMI_TSENSOR                 HI_GIC_IRQ_START
#define HI_GIC_DYING_GASP                  (HI_GIC_IRQ_START + 1)
#define HI_GIC_NMI_WDG                     (HI_GIC_IRQ_START + 2)
#define HI_GIC_HW_MSIF                     (HI_GIC_IRQ_START + 11)
#define HI_A9_PARITY                       (HI_GIC_IRQ_START + 12)
#define HI_GIC_DDRC_ERR                    (HI_GIC_IRQ_START + 28)
#define HI_GIC_ZSP2ARM_INT1                (HI_GIC_IRQ_START + 29)
#define HI_GIC_ZSP2ARM_INT2                (HI_GIC_IRQ_START + 30)
#define HI_GIC_ZSP2ARM_INT3                (HI_GIC_IRQ_START + 31)
#define HI_GIC_COMMTX                      (HI_GIC_IRQ_START + 32)
#define HI_GIC_COMMRX                      (HI_GIC_IRQ_START + 33)
#define HI_L2_INT_COMB                     (HI_GIC_IRQ_START + 34)
#define HI_GIC_USB_OHCI                    (HI_GIC_IRQ_START + 35)
#define HI_GIC_USB_EHCI                    (HI_GIC_IRQ_START + 36)
#define HI_GIC_ZSP2ARM_INT0                (HI_GIC_IRQ_START + 37)
#define HI_GIC_USB3_XHCI                   (HI_GIC_IRQ_START + 39)
#define HI_GIC_FMC                         (HI_GIC_IRQ_START + 40)
#define HI_GIC_SFC                         (HI_GIC_IRQ_START + 40)
#define HI_GIC_NANDC_S                     (HI_GIC_IRQ_START + 41)
#define HI_GIC_SSI                         (HI_GIC_IRQ_START + 42)
#define HI_GIC_I2C1                        (HI_GIC_IRQ_START + 43)
#define HI_GIC_I2C0                        (HI_GIC_IRQ_START + 44)
#define HI_GIC_UART0                       (HI_GIC_IRQ_START + 45)
#define HI_GIC_UART1                       (HI_GIC_IRQ_START + 46)
#define HI_GIC_TIMER_0_1                   (HI_GIC_IRQ_START + 47)
#define HI_GIC_TIMER_2_3                   (HI_GIC_IRQ_START + 48)
#define HI_GIC_GPIO_0                      (HI_GIC_IRQ_START + 49)
#define HI_GIC_GPIO_1                      (HI_GIC_IRQ_START + 50)
#define HI_GIC_GPIO_2                      (HI_GIC_IRQ_START + 51)
#define HI_GIC_GPIO_3                      (HI_GIC_IRQ_START + 52)
#define HI_GIC_GPIO_4                      (HI_GIC_IRQ_START + 53)
#define HI_GIC_SDIO                        (HI_GIC_IRQ_START + 57)
#define HI_GIC_DMAC                        (HI_GIC_IRQ_START + 58)
#define HI_GIC_PCIE0_A                     (HI_GIC_IRQ_START + 59)
#define HI_GIC_PCIE0_B                     (HI_GIC_IRQ_START + 60)
#define HI_GIC_PCIE0_C                     (HI_GIC_IRQ_START + 61)
#define HI_GIC_PCIE0_D                     (HI_GIC_IRQ_START + 62)
#define HI_GIC_PCIE1_A                     (HI_GIC_IRQ_START + 63)
#define HI_GIC_PCIE1_B                     (HI_GIC_IRQ_START + 64)
#define HI_GIC_PCIE1_C                     (HI_GIC_IRQ_START + 65)
#define HI_GIC_PCIE1_D                     (HI_GIC_IRQ_START + 66)
#define HI_GIC_PMU                         (HI_GIC_IRQ_START + 67)
#define HI_GIC_SCI                         (HI_GIC_IRQ_START + 68)
#define HI_GIC_PCIE0_LINK_DOWN             (HI_GIC_IRQ_START + 69)
#define HI_GIC_PCIE1_LINK_DOWN             (HI_GIC_IRQ_START + 70)
#define HI_GIC_PCIE0_PM                    (HI_GIC_IRQ_START + 71)
#define HI_GIC_PCIE1_PM                    (HI_GIC_IRQ_START + 72)

#define HI_GIC_PCIE0_MSI_CTRL              (HI_GIC_IRQ_START + 73)
#define HI_GIC_PCIE1_MSI_CTRL              (HI_GIC_IRQ_START + 74)
#define HI_GIC_SSI1                        (HI_GIC_IRQ_START + 75)
#define HI_GIC_PMUIRQ1                     (HI_GIC_IRQ_START + 76)
#define HI_GIC_COMMTX1                     (HI_GIC_IRQ_START + 77)
#define HI_GIC_COMMRX1                     (HI_GIC_IRQ_START + 78)
#define HI_ARM_1MS                         (HI_GIC_IRQ_START + 79)
#define HI_ARM_10MS_03                     (HI_GIC_IRQ_START + 80)
#define HI_ARM_10MS_02                     (HI_GIC_IRQ_START + 81)
#define HI_ARM_10MS_01                     (HI_GIC_IRQ_START + 82)
#define HI_ARM_10MS_1                      (HI_GIC_IRQ_START + 83)
#define HI_ARM_10MS_0                      (HI_GIC_IRQ_START + 84)

#define HI_GIC_IPSEC                       (HI_GIC_IRQ_START + 86)
#define HI_GIC_PIE_INT0                    (HI_GIC_IRQ_START + 87)
#define HI_GIC_PIE_INT1                    (HI_GIC_IRQ_START + 88)
#define HI_GIC_PIE_INT2                    (HI_GIC_IRQ_START + 89)
#define HI_GIC_PIE_INT3                    (HI_GIC_IRQ_START + 90)
#define HI_GIC_PIE_INT4                    (HI_GIC_IRQ_START + 91)

#define HI_GIC_ZSI_INT                     (HI_GIC_IRQ_START + 100)
#define HI_GIC_EQM_INT                     (HI_GIC_IRQ_START + 101)
#define HI_GIC_FEMAC_INT                   (HI_GIC_IRQ_START + 102)
#define HI_GIC_GEMAC_INT                   (HI_GIC_IRQ_START + 103)
#define HI_GIC_L2                          (HI_GIC_IRQ_START + 104)

#define HI_GIC_MDIO0                       (HI_GIC_IRQ_START + 105)
#define HI_GIC_MDIO1                       (HI_GIC_IRQ_START + 106)
#define HI_GIC_PRBS_REC_ERROR              (HI_GIC_IRQ_START + 107)
#define HI_GIC_PRBS_CRC_ERROR              (HI_GIC_IRQ_START + 108)
#define HI_GIC_PRBS_SEQ                    (HI_GIC_IRQ_START + 109)
#define HI_GIC_PRBS_SEND_FINSH             (HI_GIC_IRQ_START + 110)

#define HI_GIC_EXT_INTSCR0                 (HI_GIC_IRQ_START + 114)
#define HI_GIC_EXT_INTSCR1                 (HI_GIC_IRQ_START + 115)
#define HI_GIC_EXT_INTSCR2                 (HI_GIC_IRQ_START + 116)
#define HI_GIC_EXT_INTSCR3                 (HI_GIC_IRQ_START + 117)

#define HI_GIC_DFE_IPC                     (HI_GIC_IRQ_START + 118)
#define HI_GIC_DFE_WDT                     (HI_GIC_IRQ_START + 119)
#define HI_GIC_TOP_IOMUX                   (HI_GIC_IRQ_START + 121)
#define HI_GIC_FEPHY_INT0                  (HI_GIC_IRQ_START + 122)
#define HI_GIC_FEPHY_INT1                  (HI_GIC_IRQ_START + 123)
#define HI_GIC_FEPHY_INT2                  (HI_GIC_IRQ_START + 124)
#define HI_GIC_FEPHY_INT3                  (HI_GIC_IRQ_START + 125)
#define HI_GIC_AVS                         (HI_GIC_IRQ_START + 126)
#define HI_GIC_IRQS                        (HI_GIC_IRQ_START + 128)

#endif /* __HI_MAP_H__ */
