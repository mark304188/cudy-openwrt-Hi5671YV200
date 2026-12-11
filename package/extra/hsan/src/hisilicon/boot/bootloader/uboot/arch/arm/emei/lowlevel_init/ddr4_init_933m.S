/*
 * Copyright (c) Huawei Technologies Co., Ltd. 2019-2019. All rights reserved.
 * Description: DDR 初始化配置
 * Author: hsan
 * Create: 2019-1-29
 * History: 2019-1-29 hsan code restyle
 */
//#include <hi_autoconf.h>
//#include <hi_map.h>

#define HI_REG_BASE_UART1                  0x1010F000
#define SD5117P_DDR4_333M_512MB 1

ddr4_init_933m:
/* set ldoc vcc, DDR3: 1.2V -> 1.5V, DDR4: 1.2V
 *  SD5117P 硬件指南：LDOC默认启动电压为1.2V, 当在1.5V应用场景（DDR3）下，需要启动时在uboot
 *  中进行调整，为了防止电压变化率太高，建议调整电压时每个step 20mV，每次调节间隔10ms，从1.2V
 *  多次调节到1.5V
 */
//==============================================================================
//   Project   :  SD5117P_ECS_ASIC
//   DDR3 type :  8Gbit512M16
//   DDR3 Width:  16bit
//   Work Freq :  DDR DataRate -- DDR FREQ -- DDRC FREQ -- APB FREQ
//                =  1333Mbps  -- 666MHz   -- 333MHz    -- 100MHz
//                =  1600Mbps  -- 800MHz   -- 400MHz    -- 100MHz
//==============================================================================

// **************************     First, config MDDRC registers         **********************************

    ldr r2, =0x10170000
// *******************************************************************************************************
// *                                                                                                     *
// *                              Step1: Config AXI Registers                                 *
// *                                                                                                     *
// *******************************************************************************************************

// AXI_ACTION
// [19:8]  wr_rcv_mode      = 0x0(所有端口防死锁模式关闭)
// [2]     ecc_rmw_en       = 0x0(ecc读改写disable)
// [1]     rd_wrap_split_en = 0x0(wrap读命令不拆分，由DMC完成卷绕)
// [0]     exclusive_en     = 0x1(exclusive 使能)
// initial value    = 0x0000_0005
// setmem /w 0x10170020 = 0x1
    ldr r1, =0x1
    str r1, [r2, #0x20]

// AXI_REGION_MAP
// [12]    rgn_en           = 0x1
// [10:8]  rgn_size         = 0x0
// [7:0]   rgn_base_addr    = 0x0
// initial value     = 0x0000_0000
// setmem /w 0x10170100 = 0x1600
// setmem /w 0x10170110 = 0x1680

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x1600
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x1700
#endif
    str r1, [r2, #0x100]

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x1680
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x1780
#endif
    str r1, [r2, #0x110]

// AXI_REGION_ATTRIB
// [30:28] bnk_mode        = 0x0
// [25:24] rnk_mode        = 0x0
// [20]    ecc_byp         = 0x0
// [18:16] addr_aligned    = 0x0
// [15:8]  ch_offset       = 0x0
// [5:4]   ch_intlv        = 0x0
// [3:2]   ch_mode         = 0x0
// [1:0]   ch_start        = 0x0
// initial value   = 0x0001_0004
// setmem /w 0x10170104 = 0x50004  ----------------->需要修改配置为0x50004  -20171020

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x50004
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x7050004  /* DDR3配置修正处 */
#endif
    str r1, [r2, #0x104]

// setmem /w 0x10170114 = 0x50004  ----------------->需要修改配置为0x54004? -20171020
#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x54004
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x7058004  /* DDR3配置修正处 */
#endif
    str r1, [r2, #0x114]

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step2: Config QOSBUF Registers                           *
// *                                                                                                     *
// *******************************************************************************************************

    ldr r2, =0x10174000
// QOSB_BUF_BYP
// [1:0] qos_buf_byp = 0x1(2'b00/2'b10: no bypass;  2'b01: auto bypass; 2'b11: bypass)
// initial value    = 0x0000_0000
// setmem /w 0x10174088 = 0x1
    ldr r1, =0x1
    str r1, [r2, #0x88]

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step3: Config DMC Registers                                *
// *                                                                                                     *
// *******************************************************************************************************

    ldr r2, =0x10178000
// DDRC_CFG_SREF.
// [31:16] asref_en          = 0x0(DRAM自动进入selfrefresh 模式disable)
// [15:12] sref_arefnum      = 0x8(退出自刷新后，需要发送的刷新命令个数)
// [8]     clk_switch        = 0x1(DDRC低功耗时钟切换控制，是否反压接口命令)
// [4]     sref_odis         = 0x1(自刷新模式，是否关断DDR命令和数据的IO输出)
// [1]     asref_fast_wakeup = 0x1(auto self refresh 迅速唤醒模式)
// [0]     sref_cc           = 0x0(自刷新模式,DDR时钟不关断)
// initial value     = 0x0000_0008
// setmem /w 0x10178020 = 0x8112         -------------------------->直接disable，不配置了。  -20171020

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    // ldr r1, =0x8112
    // str r1, [r2, #0x20]
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x8112  /* DDR3配置修正处 */
    str r1, [r2, #0x20]
#endif

// DDRC_CFG_INIT.
// [8]   wrlvl_en       = 0x0(DDR初始化过程中，WL禁止)
// [7:0] init_arefnum   = 0x3(DDR初始化过程，发送自动刷新命令的个数）
//       initial value  = 0x0000_0000
// setmem /w 0x10178024 = 0x3(只在DDR4场景有用)

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    // ldr r1, =0x3
    // str r1, [r2, #0x24]
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x3  /* DDR3配置修正处 */
    str r1, [r2, #0x24]
#endif

// DDRC_CFG_PD.
// [31:20] asref_prd = 0x0
// [19:16] t_clk_cke = 0x0
// [15:4]  pd_prd    = 0x40
// [2]     pd_cc     = 0x0
// [1]     pd_ac     = 0x0
// [0]     pd_en     = 0x0
//   initial value   = 0x0000_0000
// setmem /w 0x10178028 = 0x400
    ldr r1, =0x400
    str r1, [r2, #0x28]

// DDRC_CFG_AREF.
// [15:8]   aref_alarm_num  = 0x0(配置当无法发（num+1）个auto refresh命令后，则上报中断)
// [6:5]    pstpnd_level    = 0x0
// [4]      aref_alarm_en   = 0x1(0 - disable 丢auto-refresh进self-refresh功能)
// [3]      aref_dual_rank  = 0x0(0 - 每次只向一个rank发送REF命令)
// [2]      aref_opt        = 0x0(0 - disable the aref optimization)
// [1:0]    aref_mode       = 0x0(0 - 每1个tREFI周期执行1次自动刷新操作)
//          initial value   = 0x0008_0000
// setmem /w 0x1017802c = 0x10
    ldr r1, =0x10
    str r1, [r2, #0x2c]

// DDRC_CFG_WORKMODE.
// [28]    wr_rcv_mode   = 0x0(not uesd)
// [24]    exclu_en      = 0x1
// [20]    reorder_en    = 0x0
// [16]    dual_ch       = 0x0
// [15]    clk_ratio2    = 0x0(0:基本模式)
// [13]    hdr_mode      = 0x1
// [12]    read_mode     = 0x0(控制器根据PHY返回的读数据有效信号完成读数据采样)
// [11:10] addr_mode     = 0x0(2'h0: 归1； 2'h1: 保持；2'h2：取反)  //修改为0x1,尽量少翻转，节省功耗
// [9]     intlv_en      = 0x0(只在DDR4场景有用)
// [8]     wrap_en       = 0x0
// [5]     exmbist_clkon = 0x1(0 - closed olmbist clk)
// [4]     apre_en       = 0x1
// [3]     func_clkon    = 0x0(0 - internal automatic control clock)
// [2]     data_clkon    = 0x0(0 - internal automatic control clock)
// [1]     cmd_clkon     = 0x0(0 - internal automatic control clock)
// [0]     clk_ratio     = 0x1(1 - 1:2 mode)
//         initial value = 0x0000_0020
// setmem /w 0x10178040 = 0x2511

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x2511
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x1002031  /* DDR3配置修正处 */
#endif
    str r1, [r2, #0x40]
#if SD5117P_DDR4_400M_512MB
// CA校验
and r4, r6, #0x40000
cmp r4, #0

// DDRC_CFG_WORKMODE3
ldrne r1,[r2,#0x48]
orrne r1, r1,#0x40
strne r1,[r2,#0x48]

// DDRC_CFG_DIMM
ldrne r1,[r2,#0x54]
orrne r1, r1,#0x10
strne r1,[r2,#0x54]
#endif

// DDRC_CFG_DDRMODE.
// [30:28] bank_mode    = 0x7
// [25:24] bank_xor     = 0x0
// [23]    asref_zqc_en = 0x0(asref退出时是，SDRAM ZQ不使能)
// [22]    sref_zqc_en  = 0x0
// [21:20] rank         = 0x0(0:单rank模式)
// [19:18] rank_mode    = 0x0
// [17]    odt_on       = 0x0(0:auto control by ddrc; 1:always on)
// [16]    zqc_en       = 0x0(aref模块的ZQ不使能)
// [15]    crc_en       = 0x0
// [14]    scramb_en    = 0x0(根据实际情况确定是否需要使用)
// [13]    dbi_en       = 0x0(only_use in DDR4)
// [12]    bc_en        = 0x0(DDR3 Burst chop模式disable)
// [11]    cmd_2t_en    = 0x0
// [10]    rd_2t_pre    = 0x0(当使用DDR4的2T PREAMBLE时才需要打开)
// [9]     wr_2t_pre    = 0x1
// [8]     brstlen      = 0x0
// [7]     brstlen2     = 0x0
// [5:4]   mem_width    = 0x1(0x1: DDR 16bit; 0x2: DDR 32bit)
// [3:0]   dram_type    = 0x6(6:DDR3；7:DDR4)
//         initial value= 0x0000_0000
// setmem /w 0x10178050 = 0x70000216

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x70000216
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x70000017
#endif
    str r1, [r2, #0x50]

// DDRC_CFG_SCRAMB.
#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0x60000
    strne r1, [r2, #0x58]
#endif

// DDRC_RNKCFG.
// [16]    mem_x4        = 0x0
// [13:12] mem_map       = 0x0
// [11:10] mem_bankgroup = 0x0(uesd in DDR4)
// [9:8]   mem_bank      = 0x1(0--4bank;1---8bank,2--16bank)
// [6:4]   mem_row       = 0x5(当前颗粒行位宽：16=mem_row+11)
// [2:0]   mem_col       = 0x2(当前颗粒列位宽：10=mem_col+8)
//         initial value = 0x0000_0022
// setmem /w 0x10178060 = 0x152

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x152
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x552
#endif
    str r1, [r2, #0x60]

// DDRC_CFG_ODT.
// [31:16]  rodt = 0x0
// [15:0]   wodt = 0x1
// initial value = 0x0000_0000
// setmem /w 0x101780a0 = 0x1
    ldr r1, =0x1
    str r1, [r2, #0xa0]

// DDRC_CFG_EMRS01.
// [31:16] emrs1 = 0x6
// [15:0]  emrs0 = 0x1b60
// DDR_MR0.
// 	 CAS Latency = 0xa
// 	 WR          = 0xa
// DDR_MR1.
// 	 Output Driver    = 0x1
// 	 Rtt_Nom          = 0x1
//	 Additive Latency = 0x0
// setmem /w 0x101780f0  = 0x61b60    --------------------------->直接disable，不配置了  -20171020

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
// ldr r1, =0x61b60
// str r1, [r2, #0xf0]
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x1030114
    str r1, [r2, #0xf0]
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x1030314
    str r1, [r2, #0xf0]
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x1030514
    str r1, [r2, #0xf0]
#endif

// DDRC_CFG_EMRS23.
// [31:16] emrs3=0x0
// [15:0]  emrs2=0x10
// DDR_MR2.
//   CAS write Latency = 0x7
// setmem /w 0x101780f4 = 0x10    --------------------------->直接disable，不配置了  -20171020

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
// ldr r1, =0x10
// str r1, [r2, #0xf4]
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0x0
    str r1, [r2, #0xf4]
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x8
    str r1, [r2, #0xf4]
#endif

#if SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
// DDRC_CFG_EMRS45.
// [31:16] emrs5=0x400
// [15:0]  emrs4=0x0
// DDR_MR5.
//     Parity Latency:0x0(000:disable; 001=4nCK(1600/1866/2133); 010=5nCK(2400))
//     CA parity persistenc error(when enable CA parity, should set to 1)
//     RTT_PARK,  (000:disable; 001=RZQ/4; 010=RZQ/2; 011=RZQ/6......)
//     Data Mask:0x1,(0:disable; 1: enable)
//     Write DBI:0x0,(0:disable; 1: enable)
//     Read  DBI:0x0,(0:disable; 1: enable)
// setmem /w 0x101780f8 = 0x4000000
    ldr r1, =0x4000000
#if SD5117P_DDR4_400M_512MB
    // CA校验
    and r4, r6, #0x40000
    cmp r4, #0
    orrne r1, r1, #0x10000
    orrne r1, r1, #0x2000000
#endif
    str r1, [r2, #0xf8]

// DDRC_CFG_EMRS67.
// [31:16] emrs7=0x0
// [15:0]  emrs6=0x0
// setmem /w 0x101780fc = 0x0
    ldr r1, =0x0
    str r1, [r2, #0xfc]
#endif

// DDRC_CFG_TIMING0.
// [31:28]  tmrd     = 0x2
// [27:24]  trrd     = 0x3
// [23:19]  trp      = 0x5
// [18:14]  trcd     = 0x5
// [13:8]   trc      = 0x11
// [5:0]    tras     = 0xc
// initial value     = 0xffff_ff3f
// setmem /w 0x10178100 = 0x2329510c

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x2329510c
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x2331940e
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x4229510c
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x4331940e
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x4339d50f
#endif
    str r1, [r2, #0x100]

// DDRC_CFG_TIMING1.
// [31:24]  tsre     = 0x40
// [23:20]  trtw     = 0x2
// [19:15]  twl      = 0x7
// [14:10]  tcl      = 0xa
// [8:0]    trfc     = 0x75
// initial value     = 0xff22_15ff
// setmem /w 0x10178104 = 0x4023a875

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x4023a875
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x40442c79
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x4024b0b8
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x4024b0d0
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0x4024b8d0
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x402530db
#endif
    str r1, [r2, #0x104]

// DDRC_CFG_TIMING2.
// [31:28]  tcke     = 0x7
// [27:24]  twtr     = 0x3
// [17:12]  tfaw     = 0xf
// [10:0]   taref    = 0x00
//   initial value   = 0xf303_f000
// setmem /w 0x10178108 = 0x7300f000

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x7300f000
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x73010000
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x7200c000
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x7200e000
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x8200d000
#endif
    str r1, [r2, #0x108]

// DDRC_CFG_TIMING3.
// [31:22]  tzq_prd  = 0x3ff
// [21:13]  tzqinit  = 0x1ff
// [12:8]   taond    = 0x5(twl-2)
// [7:4]    txard    = 0xf
// [3:0]    trtp     = 0x3
//   initial value   = 0xffff_e0f2
// setmem /w 0x1017810c = 0xffffe5f3

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0xffffe5f3
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0xffffe6f3
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0xffffe7f3
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0xffffe8f4
#endif
    str r1, [r2, #0x10c]

// DDRC_CFG_TIMING4.
// [30:28] trodt_ext = 0x0
// [24:20] tmod      = 0x6
// [19:16] twlo      = 0xf
// [13:8]  twldqsen  = 0x20
// [5:0]   twlmrd    = 0x0
//     initial value = 0x11ff_2000
// setmem /w 0x10178110 = 0x6f2000

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x6f2000
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xcf2000
#endif
    str r1, [r2, #0x110]

// DDRC_CFG_TIMING5.
// [30:28] todt_ext  = 0x0(Only use in LPDDR3)
// [26:24] tdqsckmax = 0x0(Only use in LPDDRX)
// [22:20] tdqsck    = 0x0(Only use in LPDDRX)
// [19:16] trnk2rnk  = 0x1
// [15:8]  tzqcs     = 0x40
// [4:0]   twr       = 0x5
//     initial value = 0x1113_ff1f
// setmem /w 0x10178114 = 0x14005

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR4_333M_512MB
    ldr r1, =0x14005
#elif SD5117P_DDR4_400M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x14006
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x14407
#endif
    str r1, [r2, #0x114]

// DDRC_CFG_TIMING6.
// [31:28] tccd_nsw  = 0x0
// [27:24] tccd_nsr  = 0x0
// [23:20] trrd_l    = 0x0
// [19:16] twtr_l    = 0x0
// [15:12] tccd_l    = 0x0
// [11:18] todt_sft  = 0x0
// [7:4]   tcksrx    = 0x4
// [3:0]   tcksre    = 0x4
//    initial value  = 0x0000_00ff
// setmem /w 0x10178118 = 0x44

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x44
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0x333044
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x343055
#endif
    str r1, [r2, #0x118]

// DDRC_CFG_TIMING7.(only for multi-rank)

// DDRC_CFG_CRC.
// [20]   crc_pipe_bypass = 0x1(when DDR is DDR4 ,Please configure 0)
// [17:0] device_x8_x4    = 0x0(0:X8/X16 ;1:X4)
//        initial value   = 0x0000_0000
// setmem /w 0x10178198 = 0x100000

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x100000
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x0
#endif
    str r1, [r2, #0x198]

// DDRC_CFG_DDRPHY.
// [29:28] phyupd_n_pre_type = 0x1
// [24]    phyupd_n_pre      = 0x0
// [12]    phy_upden         = 0x1(1:enable phyupd,support retrain)
// [11:8]  trdlat            = 0x5
// [4]     phy_zqen          = 0x0
// [0]     rcv_pdr           = 0x0
//         initial value     = 0x103f_1000
// setmem /w 0x10178200 = 0x101f1500
    ldr r1, =0x101f1500
    str r1, [r2, #0x200]

// DDRC_CFG_QOS.
// [7:4]  priadpt = 0x0
// [3:0]  ageprd  = 0x0
// initial value  = 0x0000_0000
// setmem /w 0x10178154 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x154]

//===>>> Make DDRC exit self-refresh. Config ddrc_ctrl_sref register
// [1]  sref_done= 0x1
// [0]  sref_req = 0x0(0: exit sref; 1:enter sref)
// initial value = 0x0000_0001
// setmem /w 0x10178000 = 0x2
    ldr r1, =0x2
    str r1, [r2, #0x0]

// *******************************************************************************************************
// *           read 0x10178000+0x294,   until bit[0]=0x0, indicate DMC0 has exit self-refresh.               *
// *******************************************************************************************************
sd5117p_wait_exit_selfrefresh_v500:
    ldr r1, [r2, #0x294]
    and r1, r1, #0x1
    cmp r1, #0
    bne sd5117p_wait_exit_selfrefresh_v500

// **************************** DDRC registers config completed ******************************************

// ********** Second, config DDRPHY registers and start DDR initialization/training **********************

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step4: Config DDRPHY Registers                           *
// *                                                                                                     *
// *******************************************************************************************************
    ldr r2, =0x1017c000

// rnk2rnk
// [31:29] dfi2iomap      = 0x3
//         initial value  = 0x0000_0000
// setmem /w 0x1017c074 = 0x60000000

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB

#if SD5117P_MCM
    ldr r1, =0x40000000
#else
    ldr r1, =0x60000000
    ldr r5, =0x40000000
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
    movne r1, r5
#endif

#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x80000000
#endif
    str r1, [r2, #0x74]

// assert pll power down
// PLLCTRL(每个DX对应的是2个bytelane).
// [31:28] dx_pll_powerdown_47 = 0xf
// [25:24] dx_pll_powerdown_23 = 0x3
// [9]     ac_pll_en_cal       = 0x1
// [8]     ac_pll_enphsel      = 0x1
// [2:0]   pll_pwdn            = 0x7(AC PLL/DX1/DX0)
//         initial value       = 0x0000_0300
// setmem /w 0x1017c018 = 0xf3000307
    ldr r1, =0xf3000307
    str r1, [r2, #0x18]

//wait 2us(pll power down time,台研建议大于1us)
    ldr r1, =10
    ldr r3, =0x10100800
sd5117p_delay_10us:
    ldr r4, [r3, #0]
    subs r1, r1, #1
    cmp r1, #0
    bne sd5117p_delay_10us

// deassert pll power down
// setmem /w 0x1017c018 = 0xf3000302

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0xf3000302
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x0
#endif
    str r1, [r2, #0x18]

// PHYTIMER0.
// [31:12] t_dram_cke_high(tXPR) = 0x36 (tRFC+10ns,,配置宽松，按540ns配)
// [7:0]   t_dram_reset          = 0xff
//         initial value         = 0x2710_000f
// setmem /w 0x1017c010 = 0x360ff
    ldr r1, =0x360ff
    str r1, [r2, #0x10]

// PHYTIMER1.
// [31:28]tckelck        = 0x2
// [19:0] t_dram_cke_low = 0x28(0xc544(505us)--for chip,0x28--for simulation)
//        initial value  = 0x2000_2000
// setmem /w 0x1017c014 = 0x2000c544
    ldr r1, =0x2000c544
    str r1, [r2, #0x14]

// PLLTIMER.
// [31:16] t_pll_lock = 0x4e20
// [7:0]   t_pll_rst  = 0x32
//     initial value  = 0x4e20_0080
// setmem /w 0x1017c01c = 0x4e200080

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x4e200080
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x3e80030
#endif
    str r1, [r2, #0x1c]

// DRAMCFG.
// [21]    a11_a13_mir_en       = 0x0
// [20:19] cfg_ch_en            = 0x3
// [18:16] cfg_tppd             = 0x4
// [15]    bg_mir_en            = 0x0
// [14]    mrs_seq_prog_en      = 0x0
// [13]    ddr4par_en           = 0x0
// [11]    lpddr23_mrw_rst_ca3t = 0x1
// [10]    lpddr23_zqc_en       = 0x1
// [5]     ma2t                 = 0x1
// [3]     dram_type_exd        = 0x0([3:0]:0x2--DDR3;0xa-DDR4)
// [2:0]   dram_type            = 0x2
//         initial value        = 0x001c_0c0a
// setmem /w 0x1017c02c = 0x1c0c22

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x1c0c22
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x1c0c2a
#if SD5117P_DDR4_400M_512MB
    // CA校验
    and r4, r6, #0x40000
    cmp r4, #0
    ldrne r1, =0x1c2c2a
#endif
#endif
    str r1, [r2, #0x2c]

// ADDRPHBOUND.
// [20:16]addrph_a       = 0x0(使用cmd2t,则需要配置为0)
//        initial value  = 0x0008_0000
// setmem /w 0x1017c1d4 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x1d4]

// DRAMTIMER0(tCK is DDR period).
// [31:26] t_rc      = 0x9(unit:4tCK)
// [25:22] t_rrd     = 0x2(unit:4tCK)
// [21:16] t_ras     = 0x6(unit:4tCK)
// [15:12] t_rcd     = 0x2(unit:8tCK)
// [11:8]  t_rp      = 0x2(unit:8tCK)
// [7:4]   t_wtr     = 0x2(unit:4tCK)
// [3:0]   t_rtp     = 0x1(unit:16tCK)
//     initial value = 0x0000_0000
// setmem /w 0x1017c030 = 0x24862221

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR4_333M_512MB
    ldr r1, =0x24862221
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x28872221
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x28872221
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x2c882221
#endif
    str r1, [r2, #0x30]

// DRAMTIMER1(tCK is DDR period).
// [29:25] t_rtw = 0xc(unit:1tCK)
// [24:16] t_rfc = 0x75(unit:2tck)
// [14:9]  t_faw = 0x8(unit:4tCK)
// [8:4]   t_mod = 0x6(unit:2tCK)
// [3:0]   t_mrd = 0x4(Not use in current design)
// initial value  = 0x0000_0000
// setmem /w 0x1017c034 = 0x18751064

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x18751064
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x188c1064
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x18b80cc8
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x18dc0ec8
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0x1cdc0ec8
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x18e80ec8
#endif
    str r1, [r2, #0x34]

// DRAMTIMER2(tCK is DDR period).
// [31]    t_ccd  = 0x0(unit:1tCK)
// [29:20] t_dllk = 0x200(unit:1tCK,ues value 512nCK)
// [19:16] t_cke  = 0x2(unit:4tCK)
// [14:10] t_xp   = 0x2(unit:2tCK)
// [9:0]   t_xs   = 0x80(unit:1tCK, phy不会发起xs_req, 这个参数用不到)
// initial value   = 0x0000_0000
// setmem /w 0x1017c038 = 0x20020880

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x20020880
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x20020c80
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x3ff20880
#endif
    str r1, [r2, #0x38]

// DRAMTIMER3(tCK is DDR period).
// [31:28] t_wr      = 0x3(unit:4tCK)
// [27:24] tdshtrain = 0x2(ues in LPDDR4)
// [23:10] t_init5   = 0x400(ues in LPDDR4)
// [9:0]   t_zcal    = 0x100(unit:2tCK,max(640ns,512CK))
//    initial value  = 0x0210_0200
// setmem /w 0x1017c03c = 0x32100100

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x32100100
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0x32100200
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x42100200
#endif
    str r1, [r2, #0x3c]

// DRAMTIMER4(tCK is DDR period).
// [31:28] t_ccd_ddr4 = 0x4(unit:1tCK)
// [27:24] t_odton    = 0x0(unit:1tCK)
// [22:20] t_vref     = 0x3(unit:1tdfi_clk)
// [19:16] t_ccd_s    = 0x4(unit:1tCK)
// [15:12] t_odt      = 0x6(unit:1tCK)
// [11:7]  t_wlo      = 0x9(unit:4tCK)
// [6]     t_wr_ext   = 0x0(unit:1tCK)
// [5:0]   t_wlmrd    = 0x28(unit:1tCK)
//     initial value  = 0x5034_0000
// setmem /w 0x1017c040 = 0x403464a8

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x403464a8
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x503464a8
#endif
    str r1, [r2, #0x40]

// DRAMTIMER5(tCK is DDR period).
// [11:8] t_odton_h = 0x0(unit:1tCK)
// [7:0]  t_wl      = 0x7(unit:1tCK)
//   initial value  = 0x0000_0000
// setmem /w 0x1017c0bc = 0x7

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x7
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x8
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x9
#endif
    str r1, [r2, #0xbc]

// MODEREG01.
// [31:16] mr1 = 0x40( DDR3 DRV:40ohm,ODT120ohm; DDR4 ODT 60ohm DRV34ohm--17P DDR4 已经同SI同事肖芳确认 20191022)
// [15:0]  mr0 = 0x1b60
// setmem /w 0x1017c064 = 0x401b60

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x401b60
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x41d70
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x1030114
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x1030314
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0x1030324
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x1030514
#endif
    str r1, [r2, #0x64]

// MODEREG23.
// [31:16] mr3 = 0x0
// [15:0]  mr2 = 0x10
// setmem /w 0x1017c068 = 0x10

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x10
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x18
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0x0
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x8
#endif
    str r1, [r2, #0x68]

// MODEREG45.
// [31:16] mr5 = 0x400
// [15:0]  mr4 = 0x0
// setmem /w 0x1017c0e0 = 0x4000000

#if SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x4000000
#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    orrne r1, r1, #0x10000000

    // CA校验
    and r4, r6, #0x40000
    cmp r4, #0
    orrne r1, r1, #0x10000
    orrne r1, r1, #0x2000000
#endif
    str r1, [r2, #0xe0]
#endif

// MODEREG67.
// [31:16] mr7 = 0x0
// [15:0]  mr6 = 0x17(DDR4vref 推荐75%VDDIO 20191022)
// setmem /w 0x1017c0e4 = 0x17

#if SD5117P_DDR4_333M_512MB
    ldr r1, =0x17
    str r1, [r2, #0xe4]
#elif SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x417
    str r1, [r2, #0xe4]
#endif

// ODTCR.
// [15:12] wodt_rank3 = 0x0
// [11:8]  wodt_rank2 = 0x0
// [7:4]   wodt_rank1 = 0x0
// [3:0]   wodt_rank0 = 0xf
//     initial value  = 0x0000_0000
// setmem /w 0x1017c044 = 0xf
    ldr r1, =0xf
    str r1, [r2, #0x44]

// PHYRSCTRL.
// [31   ] rx_rsneg_passthrough      = 0x0
// [30   ] rsneg_passthrough         = 0x0
// [29   ] rsneg_rst_passthrough     = 0x0
// [28   ] rsneg_rstcont_passthrough = 0x0
// [21:18] rs_rs_passthrough         = 0x0
// [15:12] rs_passthrough            = 0x0
// [9:6  ] rs_rst_passthrough        = 0x0
// [3:0  ] rs_rstcont_passthrough    = 0x1(按照后端的约束配置)
//    initial value  = 0x0000_0000
// setmem /w 0x1017c0b0 = 0x1

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x1
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x0
#endif
    str r1, [r2, #0xb0]

// DLYMEASCTRL.
// [31:30] rdqsg_mondly_type    = 0x0
// [29:26] dlytrack_cyc_tap     = 0x3
// [25:24] dlytrack_dqs_tap     = 0x0
// [23:22] dlytrack_dqsg_tap    = 0x0
// [21:20] dlytrack_dqsth       = 0x0
// [16]    dynamic_dqsg_ph_dis  = 0x0
// [14:8]  dly_track_limit      = 0x4
// [7]     dly_meas_type_2T     = 0x0
// [6]     phy_autoref_en       = 0x0
// [5]     dynamic_dqsen        = 0x1(台研建议初始化的时候打开，初始化完成之后关闭)
// [4]     dynamic_dqsgen       = 0x0
// [3:2]   dlytrack_dqsgth      = 0x0
// [1]     dly_track_type       = 0x0
// [0]     dly_meas_type        = 0x1
//         initial value        = 0x0410_0471
// setmem /w 0x1017c020 = 0xc000421
    ldr r1, =0xc000421
    str r1, [r2, #0x20]

// TRAINCTRL3.
// [31]    exd_gtres_en      = 0x1
// [30]    rdet_fcomp_en     = 0x1
// [29]    cfg_upd_scandq_en = 0x0
// [28:24] fast_gt_cnt       = 0xa
// [23]    wdet_method_sel   = 0x0
// [22]    rpt_mode_en       = 0x0(Read Preamble Train Mode,DDR4 only)
// [21]    cat_pat_toggle_en = 0x0(set 0x1 in lpddr4)
// [20]    rdet_dbi_en       = 0x0
// [19]    rdet_rank_en      = 0x0
// [18:16] gdsrt_backtap     = 0x2
// [15]    nopre4wrdet       = 0x0
// [14]    wrenrkswen        = 0x0
// [13]    wdet_rank_en      = 0x0
// [12]    wderten           = 0x0
// [11]    rdert_mpcfifo     = 0x0
// [10]    mpcfifo_only_read_repeat = 0x0
// [9]     chk_step_margin   = 0x0
// [8]     chk_step_adj      = 0x0
// [7]     cfg_wdet2pat_en   = 0x0
// [0]     ex_ecc_bl_dbi_dis = 0x0
//         initial value     = 0xca62_0000
// setmem /w 0x1017c0dc = 0xca020000

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0xca020000
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xca420000
#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0xca520000
#endif
#endif
    str r1, [r2, #0xdc]

// TRAINCTRL0.
// [31]    detskipeyop = 0x0
// [30]    dtrerrstop  = 0x1
// [29:24] gtdsdly     = 0x20
// [23]    gdsrten     = 0x1
// [22]    gtfback_en  = 0x1
// [21:16] wl_ph_delta = 0xc
// [15:12] busy_en_cnt = 0x8
// [11:4]  dqsgsl_mrgn = 0x8(DDR3:0x8,DDR4:0x9)
// [3:0]   dtr_rank    = 0x0
//      initial value  = 0x60cc_8080
// setmem /w 0x1017c048 = 0x60cc8080

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x60cc8080
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x60cc8090
#endif
    str r1, [r2, #0x48]

// TRAINCTRL5.
// [31   ] wdert_bdl_mode     =  0x0
// [29:27] dmyrd_onetime      =  0x5
// [26:24] cal_alt_num        =  0x2
// [23:20] wdet_mpc_cnt       =  0x0
// [19   ] trainctl_nopostpre =  0x0
// [18   ] wldqsen            =  0x1(DDR3 ?DDR4????1)
// [17   ] tdvalid_pol_en     =  0x0(for lpddr4)
// [16:12] tdvalid_wt         =  0x6
// [11:8 ] rdet_open_jstep    =  0x2
// [7:6  ] rdet_ph_step       =  0x0
// [5:4  ] rdet_bdl_step      =  0x0
// [3:0  ] dlym_dummyrd_cnt   =  0x3(for lpddr4)
//         initial value   = 0x2a00_6203
// setmem /w 0x1017c118 = 0x2a046203
    ldr r1, =0x2a046203
    str r1, [r2, #0x118]

// TRAINCTRL7.
// [31] info_full_tccd_sel      = 0x0(use tccd_l when info fifo full should be set as 0x1 for DDR4 2tCK Read Preamble)
// [27] wl_wdqdmbdl_dis         = 0x1(WriteLeveling training wdqnbdl/wdmbdl tuning disable） ---20211030 update
// [25] ynatrk_rdqs_cnt_clr_en  = 0x1
// [24] ynatrk_rdqsg_cnt_clr_en = 0x1
// [22] wdqsX_just_one_rank     = 0x1
// [21] wl_wren_one_rank_handle = 0x1
// [7]  gdsrt_mrank_en          = 0x0
// [4]  dlymeas_upd_rdqsbdl_en  = 0x1
//      initial value           = 0x0360_0090
// setmem /w 0x1017c11c = 0xB600010
#if SD5117P_DDR3_333M_512MB || SD5117P_DDR4_333M_512MB
    ldr r1, =0xB600010
#elif SD5117P_DDR4_420M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x3600010
#endif
#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    ldrne r1, =0x3600253
#endif
    str r1, [r2, #0x11c]

//TRAINCTRL4
// setmem /w 0x1017c114 = 0x28066100
    ldr r1, =0x28066100
    str r1, [r2, #0x114]

    ldr r2, =0x1017d000
// IOCTL3(DX_Static_Reg_DDR4) .
// [25:22] dxctl_odt_ioctl_tdsel_n = 0x0
// [21:18] dxctl_odt_ioctl_tdsel_p = 0x0
// [8]     dxctl_ioctl_pupdmode    = 0x0
// [7:6]   dxctl_ioctl_alert_oe    = 0x0
// [5:4]   dxctl_ioctl_alert_ie    = 0x0
// [3:2]   dxctl_io_alert_odten    = 0x0
// [1:0]   dxctl_io_alert_pldn     = 0x0
//         initial value           = 0x0000_0000
// setmem /w 0x1017d25c = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x25c]

    ldr r2, =0x1017c000
// RETCTRL0.
// [31:16] retrain_thrd = 0x1fff
// [15]    rderten      = 0x1
// [14]    gtrten       = 0x1
// [13]    retrain_en   = 0x0
// [12:0]  phyupd_resp  = 0x3ff
//       initial value  = 0x0001_0400
// setmem /w 0x1017c080 = 0x1fffc3ff
    ldr r1, =0x1fffc3ff
    str r1, [r2, #0x80]

// PHYCTRL0.
// [13]   resetoen          = 0x1(move to AC_Static_Reg)
// [12]   csoen             = 0x1(move to AC_Static_Reg)
// [11]   ckeoen            = 0x1(move to AC_Static_Reg)
// [10:8] ckoen             = 0x1(move to AC_Static_Reg)
// [7]    cmdoen            = 0x1(move to AC_Static_Reg)
// [4:3]  lp_ck_sel         = 0x0
// [2]    sel_pos_rx        = 0x1
// [1]    reg_sel_dficlk_rx = 0x0
//        initial value     = 0x0000_3180
// setmem /w 0x1017c078 = 0x3984
    ldr r1, =0x3984
    str r1, [r2, #0x78]

// MISC.
// [29:27] swapwl_en   = 0x3
// [26:25] swapdm_en   = 0x1
// [22:20] swap_en     = 0x3
// [19]    cfg_dlyupd  = 0x0
// [18]    addr_delay  = 0x0
// [17]    addr_toggle = 0x0
// [16]    scramb_en   = 0x0
// [15:8]  cfg_rl      = 0x6(CAL+AL-4)
// [7:0]   cfg_wl      = 0x6(CWL+AL-tphy_wrdata(0x1))
//      initial value  = 0x0814_0000
// setmem /w 0x1017c070 = 0x1a300606

#if SD5117P_DDR3_333M_512MB
#if SD5117P_MCM
    ldr r1, =0x10200606
#else
    ldr r1, =0x1a300606
    ldr r5, =0x10200606
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
    movne r1, r5
#endif
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x1a300707
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB
    ldr r1, =0x22400808
#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
    orrne r1, r1, #0x200

    // CA校验
    and r4, r6, #0x40000
    cmp r4, #0
    orrne r1, r1, #0x4
    orrne r1, r1, #0x400
#endif
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x22400809
#endif
    str r1, [r2, #0x70]

    ldr r2, =0x1017d000
// DQSSEL.
// [17:16] dxctl_dmswap_sel = 0x1
// [15:0]  dxctl_dqswap_sel = 0xd1e2
//     initial value  = 0x0002_ff00
// setmem /w 0x1017d208 = 0x1d1e2

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
#if SD5117P_MCM
    ldr r1, =0x2FF00
#else
    ldr r1, =0x1d1e2
    ldr r5, =0x2FF00
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
    movne r1, r5
#endif
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x159e2
#endif
    str r1, [r2, #0x208]

    ldr r2, =0x1017c000
// DMSEL.
// [31:30] tphy_wrdata_ext   = 0x0
// [29:27] swapaddr_en       = 0x0
// [26:24] swapdfibyte_en    = 0x3
// [23]    bl32atonthefly    = 0x0
// [22]    wlexitmode        = 0x0
// [21:20] pllphsel          = 0x1(12?Phase/30?)
// [19]    pllphhalfbdlen    = 0x0
// [18]    packdbgout        = 0x0
// [17:16] phyupd_type_pre   = 0x0
// [15:14] phyupd_type_nopre = 0x1
// [13]    phystop_en        = 0x0
// [9]     ddr4_dm_inv_en    = 0x0
// [8]     tphy_wrdata       = 0x1(wr_2t_pre)
// [7:6]   wlpulsecnt        = 0x0
// [5]     fast_wl2_en       = 0x0
// [4]     rt_onebyone       = 0x0
// [3:0]   dxctl_dmswap_sel  = 0x0
//         initial value     = 0x0078_420a
// setmem /w 0x1017c084 = 0x3104100

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB

#if SD5117P_MCM
    ldr r1, =0x2104100
#else
    ldr r1, =0x3104100
    ldr r5, =0x2104100
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
    movne r1, r5
#endif

#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x4104100
#endif
    str r1, [r2, #0x84]

    ldr r2, =0x1017d000
// DXNMISCCTRL2(DX_Static_Reg_DDR4).
// [27] dxctl_byp_clk_gated_dis            = 0x0(Not used)
// [26] dxctl_WREN_rank_in                 = 0x0(Not used)
// [24] dxctl_reg_post_gateden             = 0x0(Not used)
// [23] dxctl_reg_sel_combout              = 0x0(Not used)
// [22] dxctl_reg_tspc_sel                 = 0x0(Not used)
// [21] dxctl_reset_n_phyupdate_req        = 0x1
// [20] dxctl_reg_PN_dlyen                 = 0x1
// [19] dxctl_reg_pre_margin_GATED_0       = 0x0(Not used)
// [18] dxctl_reg_pre_margin_GATED_1       = 0x0(Not used)
// [17] dxctl_reg_post_margin_GATED_0      = 0x0(Not used)
// [16] dxctl_reg_post_margin_GATED_1      = 0x0(Not used)
// [15] dxctl_reg_dqsgdly_demux_GATED_0    = 0x0(Not used)
// [14] dxctl_reg_dqsdly_demux_GATED_1     = 0x0(Not used)
// [13] dxctl_reg_phy_dqsg_stop_enable     = 0x1
// [12] dxctl_reg_phy_dqsdly_stop_enable   = 0x1
// [11] dxctl_reg_perbit_mode_en           = 0x0
// [10:0] dxctl_misc2_config               = 0x65a
// [10]: reg_OE_extend1T_en           = 0x1
// [9] : reg_dqsg_TX_2path            = 0x1
// [8] : reg_squeach_en               = 0x0
// [7] : reg_dqsglat1T_en             = 0x0
// [6] : reg_sel_halfT_gated_16b      = 0x1
// [5] : reg_dynamic_PUPDEN_16b       = 0x0
// [4] : reg_dummypad_use             = 0x1
// [3] : reg_ODTEN_gated              = 0x1(0x0--for chip,0x1--for simulation)
// [2] : reg_GDS_r1T_sel_16b          = 0x0
// [1] : BUFRESETCONTN_gated_TDC      = 0x1
// [0] : BUFRESETCNTN_gated_DQSGERROR = 0x0
// initial value  = 0x0030_326e
// setmem /w 0x1017d248 = 0x30365a
    ldr r1, =0x303652
    str r1, [r2, #0x248]

// setmem /w 0x1017d2c8 = 0x303652
    ldr r1, =0x303652
    str r1, [r2, #0x2c8]

//(1) DDRPHY IO ODT config: DX/AC_Static_Reg_DDR4.IOCTL
// ----------------------------------------------------------------
// ODTSEL[2:0]    | 0x0 | 0x1 | 0x2 | 0x3 | 0x4 | 0x5 | 0x6 | 0x7 |
// ---------------|-----------|-----|-----|-----|-----|-----|-----|
// DDR3/DDR3L(ohm)| OFF | 120 | 60  | 40  | 40  | 30  | 24  | 20  |
// ---------------|-----|-----|-----|-----|-----|-----|-----|-----|
// DDR4           | OFF | 240 | 120 | 80  | 80  | 60  | 48  | 40  |
// ----------------------------------------------------------------
//(3) DDRPHY IO RONSEL config: DX/AC_Static_Reg_DDR4.IOCTL
// ----------------------------------------------------------------
// RONSEL[2:0]    | 0x0 | 0x1 | 0x2 | 0x3 | 0x4 | 0x5 | 0x6 | 0x7 |
// ---------------|-----------|-----|-----|-----|-----|-----|-----|
// DDR3/DDR3L/    | 240 | 120 | 80  | 60  | 60  | 48  | 40  | 34  |
// DDR4(ohm)      |     |     |     |     |     |     |     |     |
// ----------------------------------------------------------------
// ACPHYRSVDC.
//Bit[31:29] : RONSEL for CK2.
//Bit[28:26] : RONSEL for CK1.
//Bit[25:23] : RONSEL for CK0.
//Bit[22:0]: Reserved registers for the future.
//initial value  = 0xffff_0000
//setmem /w 0x1017d078 = 0xffff0000
    ldr r1, =0xffff0000
    str r1, [r2, #0x78]

// IOCTL(AC_Static_Reg_DDR4).
// [28]    zcal_mode_sel                     = 0x0
// [27:16] ck_ioctl_ronsel                   = 0xfff(DRV:34 ohm)
// [14:12] acctl_ioctl_odtsel                = 0x0
// [11:9 ] ac2t_ioctl_ronsel                 = 0x4(2T DRV:60 ohm)
// [ 8:6 ] ac1t_ioctl_ronsel                 = 0x5(1T DRV:48 ohm)
// [5]     ioctl_odtpu                       = 0x0(DDR4、LPDDR3=>set to 0x1)
// [4]     acctl_zcal_vomsel                 = 0x0
// [3]     acctl_ioctl_genvref_dram_refsel_0 = 0x0
// [2]     acctl_ioctl_genvref_dram_refsel_1 = 0x0
// [1]     acctl_ioctl_genvref_dram_refsel_2 = 0x0
// [0]     acctl_ioctl_aciopldn              = 0x0
//         initial value                     = 0x0fff_0fe0
// setmem /w 0x1017d018 = 0xfff0940

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB

#if SD5117P_MCM
    ldr r1, =0xfff0140
#else
    ldr r1, =0xfff0940
    ldr r5, =0xfff0140
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
#endif

#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xfff2520
#endif
    str r1, [r2, #0x18]

// IOCTL(DX_Static_Reg_DDR4).
// [31:29] dx_ioctl_odtsel                   = 0x2(ODT:60 ohm)
// [28:26] dqs_ioctl_odtsel                  = 0x2(ODT:60 ohm)
// [16:14] dqs_ioctl_ronsel                  = 0x4(DRV:60 ohm)
// [13:11] dx_ioctl_ronsel                   = 0x4(DRV:60 ohm)
// [9]     dxctl_ioctl_genvref_dram_pd       = 0x0
// [7]     dxctl_ioctl_genvref_dram_refsel_0 = 0x0
// [5]     dxctl_ioctl_genvref_dram_refsel_1 = 0x0
// [3]     dxctl_ioctl_genvref_dram_refsel_2 = 0x0
// [2]     top_ioctl_odt_oe                  = 0x1
// [1]     dxctl_ioctl_dxiopldn              = 0x0
// [0]     dxctl_ioctl_diffdqs_en            = 0x1
//         initial value                     = 0x0001_f805
// setmem /w 0x1017d204 = 0x48012005

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB

#if SD5117P_MCM
    ldr r1, =0x4801B005
#else
    ldr r1, =0x48012005
    ldr r5, =0x4801B005
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
#endif

#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x2401b005
#endif
    str r1, [r2, #0x204]

// DTOCTL(AC_Static_Reg_DDR4).
// [11]   acctl_ioctl_ten_oe       = 0x6
//         initial value           = 0x0000_0000
// setmem /w 0x1017d0d0 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0xd0]

    ldr r2, =0x1017c000

// DVREF_STATUS.
// [17:12] vrftres_dvref_ub(read only)
// [11:6]  vrftres_dvref_lb(read only)
// [5:0]   vrftres_dvref  = 0x8(same with MR6[5:0])
//         initial value  = 0x0000_0008

#if SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
// setmem /w 0x1017c270 = 0x8
    ldr r1, =0x8
    str r1, [r2, #0x270]

// setmem /w 0x1017c2f0 = 0x8
    ldr r1, =0x8
    str r1, [r2, #0x2f0]
#endif

// HVREF_STATUS.
// [23:21] vrftres_hub_status(read only)
// [20:18] vrftres_hlb_status(read only)
// [17:12] vrftres_hvref_ub(read only)
// [11:6]  vrftres_hvref_lb(read only)
// [5:0]   vrftres_hvref  = 0x8
//         initial value  = 0x0000_0008
// setmem /w 0x1017c274 = 0x8
    ldr r1, =0x8
    str r1, [r2, #0x274]

// setmem /w 0x1017c2f4 = 0x8
    ldr r1, =0x8
    str r1, [r2, #0x2f4]

// DXNCTRL.
// [25]    wl_falledge_pre_bdl_r = 0x1
// [24]    wl_falledge_adj_en_r  = 0x0
// [23:16] wdbi_mask_data        = 0xf8
// [15]    wdbi_mask_en          = 0x0(for lpddr4)
// [14]    dbi_polarity          = 0x0(set 0x1 in lpddr4)
// [13:12] dbi_write_en          = 0x0
// [11:10] dbi_read_en           = 0x0
// [9:8]   dbi_write_mode        = 0x0
// [7]     gck_dbi_autoen        = 0x0
// [1]     dm_dis                = 0x0
// [0]     bl_dis                = 0x0
//         initial value         = 0x0002_ff00

#if SD5117P_DDR4_400M_512MB
    // 读DBI功能
    and r4, r6, #0x80000
    cmp r4, #0
// setmem /w 0x1017c208 = 0x2f80400
    ldrne r1, =0x2f80400
    strne r1, [r2, #0x208]

// setmem /w 0x1017c288 = 0x2f80400
    ldrne r1, =0x2f80400
    strne r1, [r2, #0x288]

    bne ddr4_800m_no_dbi
#endif

// setmem /w 0x1017c208 = 0x2f80000
    ldr r1, =0x2f80000
    str r1, [r2, #0x208]

// setmem /w 0x1017c288 = 0x2f80000
    ldr r1, =0x2f80000
    str r1, [r2, #0x288]

#if SD5117P_DDR4_400M_512MB
ddr4_800m_no_dbi:
#endif

#if SD5117P_DDR4_400M_512MB
// IOCTRL6.
    // CA校验
    and r4, r6, #0x40000
    cmp r4, #0
    ldrne r2, =0x1017d000
    ldrne r1, =0x00ffff00
    strne r1, [r2,#0xcc]
    ldrne r2, =0x1017c000
#endif

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
// 5117P need to adjust ac2t signal drv
// 5117K don't need to adjust ac2t signal drv
    ldr r3, =0x14900310
    ldr r4, [r3, #0]
    and r4, r4, #0x70000
    cmp r4, #0
    beq adjust_ac2t_signal_drv
    b   start_ddrphy_init

adjust_ac2t_signal_drv:
    // setmem /w 0x1017c004 = 0x8000
    ldr r1, =0x8000
    str r1, [r2, #0x4]

    ldr r2, =0x1017d000
    // [14:12] acctl_ck3p_cmd1t = 0x4
    // [8:6]    acctl_ck1p_dclk0 = 0x4
    // setmem /w 0x1017d070 = 0x804100
    ldr r1, =0x804100
    str r1, [r2, #0x70]

    ldr r2, =0x1017c000
    // [19] cfg_dlyupd = 0x1
    ldr r1, [r2, #0x70]
    orr r1, r1, #0x80000
    str r1, [r2, #0x70]

    // [19] cfg_dlyupd = 0x0
    ldr r1, [r2, #0x70]
    bic r1, r1, #0x80000
    str r1, [r2, #0x70]

    // setmem /w 0x1017c004 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x4]
#endif

start_ddrphy_init:
// *******************************************************************************************************
// *                                                                                                     *
// *                             Step5: Start DDRPHY init, and check result             *
// *                                                                                                     *
// *******************************************************************************************************

// PHYINITCTRL.
// [31] ctl_cke_bypass
// [21] acdvrefs_en(DRAM VREF(AC) synchronize)
// [20] achvreft_en(Host VREF(AC) Training enable)
// [19] acdvreft_en(DRAM VREF(AC) Training enable)
// [18] dxdvrefs_en(DRAM VREF(DQ) synchronize)
// [17] hvreft_en  (Host VREF(DQ) Training enable)
// [16] dvreft_en  (DRAM VREF(DQ) Training enable)
// [15] phyconn_rst
// [14] pack_rst
// [13] phy_rst
// [12] dram_rst; [11] cat_en; [10] dram_init_en; [9]  wdet;_en;    [8]  rdet_en;     [7]  wl2_en; [6]  gdst_en
// [5]  gt_en;    [4]  wl_en;   [3] zcal_en;      [2]  dlymeas_en;  [1]  pll_init_en; [0]  init_en
// initial value  = 0x0000_000e
// setmem /w 0x1017c004 = 0x17ff

#if SD5117P_DDR3_333M_512MB || SD5117P_DDR3_400M_512MB
    ldr r1, =0x17ff
#elif SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x140f
#endif
    str r1, [r2, #0x4]

// *******************************************************************************************************
// *            read 0x1017c000+0x0004, until all bit =0x0, indicate DDRPHY init complete.                           *
// *            read 0x1017c000+0x0008, check error during DDRPHY init(all bit is 0: init pass, other is fail).   *
// *                                                                                                     *
// *******************************************************************************************************
sd5117p_wait_ddrphy_init_done:
    ldr r1, [r2, #4]
    cmp r1, #0
    bne sd5117p_wait_ddrphy_init_done

sd5117p_check_ddrphy_error:
    ldr r1, [r2, #8]
    cmp r1, #0
    bne sd5117p_check_ddrphy_error

#if SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r2, =0x10178000

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step6: DDR4 VREF Configure by SFC                                       *
// *                                                                                                     *
// *******************************************************************************************************

// DDRC_CFG_SFC
// [31]     wauit_en    = 0x1；
// [30]     pre_dis     = 0x1；
// [24:20]  等于MR6【12:8】
// [19]     vref_enable = 0x1,使能VREF training
// [18]     vref_range  = 0
// [17:12]  vref_value  = 0x17
// [3:0]    LDMR命令
// setmem /w 0x10178210= 0xC0097002

#if SD5117P_DDR4_333M_512MB
    ldr r1, =0xC0097002
#elif SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xC0497002
#endif
    str r1, [r2, #0x210]

// DDRC_CFG_SFC_ADDR1(该寄存器DDR4 X16、X8场景下的配置值不同，二选一即可，请注意)
// [31:16]  sfc_rank = 0x1；
// [3:0]    sfc_bank = 0x5(X16配置0x5,X8配置0x9);
// setmem /w 0x10178218= 0x00010005   <------DDR4_X16
    ldr r1, =0x00010005
    str r1, [r2, #0x218]

// setmem /w 0x10178218= 0x00010009   <------DDR4_X8

// DDRC_CFG_SFC_TIM
// [15:0] wait_time = 0x5A;
// setmem /w 0x1017820c= 0x5A;
    ldr r1, =0x5A
    str r1, [r2, #0x20c]

// DDRC_CTRL_SFC
// [0] cmd_req = 1'b1;
// setmem /w 0x1017800C= 0x1
    ldr r1, =0x1
    str r1, [r2, #0x00c]

// *******************************************************************************************************
// *                                                                                                     *
// *   read 0x1017800C, until bit[0] =0x0, indicate SFC configure complete.                              *
// *                                                                                                     *
// *******************************************************************************************************
sd5117p_ddr4_wait_SFC_cfg_done_0:
    ldr r1, [r2, #0xc]
    and r1, r1, #0x1
    cmp r1, #0
    bne sd5117p_ddr4_wait_SFC_cfg_done_0

// DDRC_CFG_SFC
// [31]     wauit_en    = 0x1；
// [30]     pre_dis     = 0x1；
// [24:20]  等于MR6【12:8】
// [19]     vref_enable = 0x1,使能VREF training
// [18]     vref_range  = 0
// [17:12]  vref_value  = 0x17
// [3:0]    LDMR命令
// setmem /w 0x10178210= 0xC0097002

#if SD5117P_DDR4_333M_512MB
    ldr r1, =0xC0097002
#elif SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xC0497002
#endif
    str r1, [r2, #0x210]

// DDRC_CFG_SFC_ADDR1(该寄存器DDR4 X16、X8场景下的配置值不同，请注意)
// [31:16]  sfc_rank = 0x1；
// [3:0]    sfc_bank = 0x5(X16配置0x5,X8配置0x9);
// setmem /w 0x10178218= 0x00010005   <------DDR4_X16
    ldr r1, =0x00010005
    str r1, [r2, #0x218]

// setmem /w 0x10178218= 0x00010009   <------DDR4_X8

// DDRC_CFG_SFC_TIM
// [15:0] wait_time = 0x5A;
// setmem /w 0x1017820c= 0x5A
    ldr r1, =0x5A
    str r1, [r2, #0x20c]

// DDRC_CTRL_SFC
// [0] cmd_req = 1'b1;
// setmem /w 0x1017800C= 0x1
    ldr r1, =0x1
    str r1, [r2, #0xc]

// *******************************************************************************************************
// *                                                                                                     *
// *   read 0x1017800C, until bit[0] =0x0, indicate SFC configure complete.                              *
// *                                                                                                     *
// *******************************************************************************************************
sd5117p_ddr4_wait_SFC_cfg_done_1:
    ldr r1, [r2, #0xc]
    and r1, r1, #0x1
    cmp r1, #0
    bne sd5117p_ddr4_wait_SFC_cfg_done_1

// DDRC_CFG_SFC
// [31]     wauit_en    = 0x1；
// [30]     pre_dis     = 0x1；
// [24:20]  等于MR6【12:8】
// [19]     vref_enable = 0x0,退出VREF training
// [18]     vref_range  = 0
// [17:12]  vref_value  = 0x17
// [3:0]    LDMR命令
// setmem /w 0x10178210= 0xC0017002

#if SD5117P_DDR4_333M_512MB
    ldr r1, =0xC0017002
#elif SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0xC0417002
#endif
    str r1, [r2, #0x210]

// DDRC_CFG_SFC_ADDR1(该寄存器DDR4 X16、X8场景下的配置值不同，请注意)
// [31:16]  sfc_rank = 0x1；
// [3:0]    sfc_bank = 0x5(X16配置0x5,X8配置0x9);
// setmem /w 0x10178218= 0x00010005   <------DDR4_X16
    ldr r1, =0x00010005
    str r1, [r2, #0x218]

// setmem /w 0x10178218= 0x00010009   <------DDR4_X8

// DDRC_CFG_SFC_TIM
// [15:0] wait_time = 0x5A;
// setmem /w 0x1017820c= 0x5A
    ldr r1, =0x5A
    str r1, [r2, #0x20c]

// DDRC_CTRL_SFC
// [0] cmd_req = 1'b1;
// setmem /w 0x1017800C= 0x1
    ldr r1, =0x1
    str r1, [r2, #0xc]

// *******************************************************************************************************
// *                                                                                                     *
// *   read 0x1017800C until bit[0] =0x0, indicate SFC configure complete.                              *
// *                                                                                                     *
// *******************************************************************************************************
sd5117p_ddr4_wait_SFC_cfg_done_2:
    ldr r1, [r2, #0xc]
    and r1, r1, #0x1
    cmp r1, #0
    bne sd5117p_ddr4_wait_SFC_cfg_done_2

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step5_1: Start DDRPHY init, and check result                              *
// *                                                                                                     *
// *******************************************************************************************************

    ldr r2,=0x1017c000

// PHYINITCTRL.
// [31] ctl_cke_bypass
// [21] acdvrefs_en(DRAM VREF(AC) synchronize)
// [20] achvreft_en(Host VREF(AC) Training enable)
// [19] acdvreft_en(DRAM VREF(AC) Training enable)
// [18] dxdvrefs_en(DRAM VREF(DQ) synchronize)
// [17] hvreft_en  (Host VREF(DQ) Training enable)
// [16] dvreft_en  (DRAM VREF(DQ) Training enable)
// [15] phyconn_rst
// [14] pack_rst
// [13] phy_rst
// [12] dram_rst; [11] cat_en; [10] dram_init_en; [9]  wdet;_en;    [8]  rdet_en;     [7]  wl2_en; [6]  gdst_en
// [5]  gt_en;    [4]  wl_en;   [3] zcal_en;      [2]  dlymeas_en;  [1]  pll_init_en; [0]  init_en
// initial value  = 0x0000_000e
// setmem /w 0x1017c004 = 0x3F1
    /* 读取hi_bootenv，判断是否要做vref_training */
    and r4, r6, #0x10000
    cmp r4, #0
    ldreq r1, =0x3F1
    streq r1, [r2, #0x4]
    beq sd5117p_ddr4_wait_ddrphy_init_done

    ldr r1, =0x00000f1
    str r1, [r2, #0x004]

DDRPHY_init_complete:
    ldr r1, [r2, #0x004]
    cmp r1, #0x0
    bne DDRPHY_init_complete

    //启动RDET&WDET
    ldr r2, =0x1017C000
    ldr r1, =0x00000301
    str r1, [r2, #0x004]

DDRPHY_init_complete_1:
    ldr r1, [r2, #0x004]
    cmp r1, #0x0
    bne DDRPHY_init_complete_1

    ldr r2,=0x1017c000

// *******************************************************************************************************
// *   read 0x1017c000+0x0004, until all bit =0x0, indicate DDRPHY init complete.                        *
// *   read 0x1017c000+0x0008, check error during DDRPHY init(all bit is 0: init pass, other is fail).   *
// *******************************************************************************************************
sd5117p_ddr4_wait_ddrphy_init_done:
    ldr r1, [r2, #0x4]
    cmp r1, #0
    bne sd5117p_ddr4_wait_ddrphy_init_done

sd5117p_ddr4_check_ddrphy_error:
    ldr r1, [r2, #0x8]
    cmp r1, #0
    bne .       //if init error, stop here

#endif

// DLYMEASCTRL.
// [31:30] rdqsg_mondly_type   = 0x0
// [29:26] dlytrack_cyc_tap    = 0x3
// [25:24] dlytrack_dqs_tap    = 0x0
// [23:22] dlytrack_dqsg_tap   = 0x0
// [21:20] dlytrack_dqsth      = 0x0
// [16]    dynamic_dqsg_ph_dis = 0x0
// [14:8]  dly_track_limit     = 0x4
// [7]     dly_meas_type_2T    = 0x0
// [6]     phy_autoref_en      = 0x0
// [5]     dynamic_dqsen       = 0x0(台研建议初始化的时候打开，初始化完成之后关闭)
// [4]     dynamic_dqsgen      = 0x0
// [3:2]   dlytrack_dqsgth     = 0x0
// [1]     dly_track_type      = 0x0
// [0]     dly_meas_type       = 0x1
//         initial value       = 0x0410_0471
// setmem /w 0x1017c020 = 0xc000401
    ldr r1, =0xc000401
    str r1, [r2, #0x20]

// ********** DDRPHY and DDR initialization/training completed *******************************************

// ********** Finally, recovery  DMC0 config (PD/AREF/Interrupt info)      *******************************

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step6: Config DMC Registers                                *
// *                                                                                                     *
// *******************************************************************************************************

    ldr r2, =0x10178000
// DDRC_CFG_PD.enbale power down
// [31:20] asref_prd = 0x0
// [19:16] t_clk_cke = 0x0
// [15:4]  pd_prd    = 0x40
// [2]     pd_cc     = 0x0
// [1]     pd_ac     = 0x0
// [0]     pd_en     = 0x1
// initial value      = 0x0000_0000
// setmem /w 0x10178028 = 0x401

#if SD5117P_DDR4_333M_512MB || SD5117P_DDR4_400M_512MB || SD5117P_DDR4_420M_512MB
    ldr r1, =0x401
    str r1, [r2, #0x28]
#endif

// DDRC_CFG_TIMING2. config taref,enable auto-refresh
// [31:28]  tcke   = 0x7
// [27:24]  twtr   = 0x3
// [17:12]  tfaw   = 0xf
// [10:0]   taref  = 0x051(3.90 us)
//   initial value = 0xf3ff_f000
// setmem /w 0x10178108 = 0x7300f051

#if SD5117P_DDR3_333M_512MB
    ldr r1, =0x7300f051
#elif SD5117P_DDR3_400M_512MB
    ldr r1, =0x73010061
#elif SD5117P_DDR4_333M_512MB
    ldr r1, =0x7200c051
#elif SD5117P_DDR4_400M_512MB
    ldr r1, =0x7200e061
#elif SD5117P_DDR4_420M_512MB
    ldr r1, =0x8200d066
#endif
    str r1, [r2, #0x108]

//clear interrupt info of MDDRC
//clear DMC interrupt info
//setmem /w 0x10178284 = 0xffffffff
    ldr r1, =0xffffffff
    str r1, [r2, #0x284]

    ldr r2, =0x10174000
 //clear QOSBUF interrupt info
 //setmem /w 0x10174174 = 0x7f
    ldr r1, =0x7f
    str r1, [r2, #0x174]

    ldr r2, =0x10178000
//clear interrupt mask info
//clear DMC interrupt  mask info
//setmem /w 0x10178280 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x280]

    ldr r2, =0x10174000
//clear QOSBUF interrupt mask info
//setmem /w 0x10174170 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0x170]

// *******************************************************************************************************
// *                                                                                                     *
// * MDDRC/DDRPHY/DDR initialization has been completed. That's Over!   *
// *                                                                                                     *
// *******************************************************************************************************

    mov pc, lr


.globl dbg_uart1_init
dbg_uart1_init:
    ldr     r3, =HI_REG_BASE_UART1
    ldr     r4,[r3,#0x0c]
    orr     r4,r4,#0x80         // (0x1 << 7) | [r1]
    str     r4,[r3,#0x0c]
    ldr     r4,=0x0
    str     r4,[r3,#0x0]        // write: 0x0 => HI_REG_BASE_UART1 + 0x0
    str     r4,[r3,#0x04]       // write: 0x0 => HI_REG_BASE_UART1 + 0x04
    ldr     r4,[r3,#0x0c]
    orr     r4,r4,#0x80         // (0x1 << 7) | [r3+0x0]
    str     r4,[r3,#0x0c]
    ldr     r4, =0xFF00
    and     r4,r4,#0x36         // 波特率为115200 ，100*1000*1000/(16*115200)=54(0x36)
    str     r4,[r3,#0x04]       // write: 0x0 => HI_REG_BASE_UART1 + 0x4
    ldr     r4, =0xFF
    and     r4,r4,#0x36         // 波特率为115200 ，100*1000*1000/(16*115200)=54(0x36)
    str     r4,[r3,#0x0]
    // set line control register value
    ldr     r4,=0x3
    str     r4,[r3,#0x0c]       // write: 0x3 => HI_REG_BASE_UART1 + 0x0c
    // set modem control register
    str     r4,[r3,#0x10]       // write: ((0x1 << 1) |（0x1 << 0)) => HI_REG_BASE_UART1 + 0x08
    //set fifo control register value
    ldr     r4,=0x7             // write: ((0x1 << 2)|(0x1 << 1)|(0x1 << 0))  => HI_REG_BASE_UART1 + 0x08
    str     r4,[r3,#0x08]
    // set interrupt enable register value　
    ldr     r4,=0x0
    str     r4,[r3,#0x04]
    mov     pc, lr

/*
 * 在汇编中打印寄存器值使用举例:
 * 注意最好在跳转c 语言之前打印寄存器值
 *    eg: 打印寄存器0x1017c22c的值
 *    ldr     r6, =0x1017c22c
 *    bl      print_reg_hex_val
 * 调用打印寄存器的值时注意上下文中CPU寄存器r3,r4,r5,r6的使用
 * 其中r5 是uart1的基地址，如果用其他串口，需要对应修改
 * 其中r6 是要打印的寄存器的地址
 */
print_reg_hex_val:
    ldr     r5,=HI_REG_BASE_UART1
    ldr     r3,='/'
wait_txbuf_1:
    ldr     r4, [r5,#0x14]
    and     r4,r4,#0x20
    cmp     r4,#0
    beq     wait_txbuf_1
    str     r3,[r5,#0x0]
    ldr     r4,='0'
    str     r4, [r5,#0x0]
    ldr     r4,='X'
    str     r4, [r5,#0x0]

    ldr     r3, =0x20
loop_print1:
    sub     r3, r3, #0x4         // 右移8 次
    wait_tx_reg_epmty1:          // Transmit Holding Register Empty bit
    ldr     r4, [r5,#0x14]
    and     r4,r4,#0x20
    cmp     r4,#0
    beq wait_tx_reg_epmty1
    ldr     r4,[r6]              // 要打印的寄存器地址
    lsr     r4,r4,r3             // 右移r3位
    and     r4,r4,#0xf
    cmp     r4,#0xa
    blt     print_0_9
    b       print_A_F
print_0_9:
    add     r4,r4,#0x30
    b       send_val_buff
print_A_F:
    add     r4,r4,#0x37
send_val_buff:
    str     r4, [r5,#0x0]       // 发送到uart1发送数据缓存寄存器
    cmp     r3, #0
    bne     loop_print1
    mov     pc, lr

/*
 * 用于定位程序跑到哪里，可单独发送字参考如下:
 * 将要打印的字符存入 r6，再调用dbg_putchar
 *   ldr     r6, ='A'
 *   bl      dbg_putchar
 * 注意上下文中 r4,r5,r6的值
 */
dbg_putchar:
    ldr     r5, =HI_REG_BASE_UART1
wait_putchar_tx_buf_empty:
    ldr     r4, [r5,#0x14]      // r5 uart1 base addr
    and     r4, r4,#(0x1<<5)
    cmp     r4, #0
    beq     wait_putchar_tx_buf_empty
    str     r6, [r5,#0x0]
wait_putchar_tx_buf_empty2:
    ldr     r4, [r5,#0x14]      // r5 uart1 base addr
    and     r4, r4,#(0x1<<5)
    cmp     r4, #0
    beq     wait_putchar_tx_buf_empty2
    mov     pc, lr
