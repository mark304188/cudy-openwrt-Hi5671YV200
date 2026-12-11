
ddr3_init_933m:

// ==============================================================================
//    17P 和17K的ddr初始化异同，下面为对应地址上17k初始化值:
// setmem /w 0x1017c074 = 0x40000000    // 17K
// setmem /w 0x1017c070 = 0x10200606    // 17K
// setmem /w 0x1017d208 = 0x2FF00       // 17K
// setmem /w 0x1017c084 = 0x2104100     // 17K
// setmem /w 0x1017d018 = 0xfff0140     // 17K
// setmem /w 0x1017d204 = 0x4801B005    // 17K
// ==============================================================================


// ==============================================================================
//    DDR3 type :  8Gbit512M16
//    DDR3 Width:  16bit
//    Work Freq :  DDRC clk freq =  333 MHz, prd = 3.003000 ns
//                 DDR  clk freq =  666 MHz, prd = 1.501500 ns
//                 APB  clk freq =  100 MHz, prd = 10.000000 ns
// ==============================================================================

// **************************     First, config MDDRC registers         **********************************

    ldr r2, =0x10170000
// *******************************************************************************************************
// *                                                                                                     *
// *                              Step1: Config AXI Registers                                            *
// *                                                                                                     *
// *******************************************************************************************************

// AXI_ACTION
// [19:8]  wr_rcv_mode      = 0x0
// [2]     ecc_rmw_en       = 0x0
// [1]     rd_wrap_split_en = 0x0
// [0]     exclusive_en     = 0x1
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
    ldr r1, =0x1600
    str r1, [r2, #0x100]

// setmem /w 0x10170110 = 0x1680
    ldr r1, =0x1680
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
// setmem /w 0x10170104 = 0x50004
    ldr r1, =0x50004
    str r1, [r2, #0x104]

// setmem /w 0x10170114 = 0x50004
    ldr r3, = 0x10100800 // V500: E536E100
    ldr r4, [r3]
    ldr r3, = 0x51176100
    cmp r4, r3
    beq 1f // v_axi_region_attrib
    ldr r1, =0x54004
    b   2f // set_axi_region_attrib
1: // v_axi_region_attrib:
   ldr r1, =0x50004
2: // set_axi_region_attrib:
    str r1, [r2, #0x114]

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step2: Config QOSBUF Registers                                          *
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
// *                             Step3: Config DMC Registers                                             *
// *                                                                                                     *
// *******************************************************************************************************

    ldr r2, =0x10178000
// DDRC_CFG_SREF.
// [31:16] asref_en          = 0x0
// [15:12] sref_arefnum      = 0x8
// [8]     clk_switch        = 0x1
// [4]     sref_odis         = 0x1
// [1]     asref_fast_wakeup = 0x1
// [0]     sref_cc           = 0x0
// initial value     = 0x0000_0008
// setmem /w 0x10178020 = 0x8112
// ldr r1, =0x8112
// str r1, [r2, #0x20]

// DDRC_CFG_INIT.
// [8]   wrlvl_en       = 0x0
// [7:0] init_arefnum   = 0x3
//       initial value  = 0x0000_0000
// setmem /w 0x10178024 = 0x3
// ldr r1, =0x3
// str r1, [r2, #0x24]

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
// [11:10] addr_mode     = 0x0(2'h0: 归1； 2'h1: 保持；2'h2：取反; 修改为0x1,尽量少翻转，节省功耗)
// [9]     intlv_en      = 0x0(只在DDR4场景有用)
// [8]     wrap_en       = 0x0(Wrap命令优化处理enable)
// [5]     exmbist_clkon = 0x1(0 - closed olmbist clk)
// [4]     apre_en       = 0x1(auto precharge 使能)
// [3]     func_clkon    = 0x0(0 - internal automatic control clock)
// [2]     data_clkon    = 0x0(0 - internal automatic control clock)
// [1]     cmd_clkon     = 0x0(0 - internal automatic control clock)
// [0]     clk_ratio     = 0x1(1 - 1:2 mode)
//         initial value = 0x0000_0020
// setmem /w 0x10178040 = 0x2511
    ldr r1, =0x2511
    str r1, [r2, #0x40]

// DDRC_CFG_DDRMODE.
// [30:28] bank_mode    = 0x7
// [25:24] bank_xor     = 0x0
// [23]    asref_zqc_en = 0x0(asref退出时是，SDRAM ZQ不使能)
// [22]    sref_zqc_en  = 0x0
// [21:20] rank         = 0x0(0:单rank模式)
// [19:18] rank_mode    = 0x0
// [17]    odt_on       = 0x0(0:auto control by ddrc; 1:always on)
// [16]    zqc_en       = 0x0
// [15]    crc_en       = 0x0
// [14]    scramb_en    = 0x0(根据实际情况确定是否需要使用)
// [13]    dbi_en       = 0x0(only_use in DDR4)
// [12]    bc_en        = 0x0(DDR3 Burst chop模式disable)
// [11]    cmd_2t_en    = 0x0
// [10]    rd_2t_pre    = 0x0(当使用DDR4的2T PREAMBLE时才需要打开)
// [9]     wr_2t_pre    = 0x0
// [8]     brstlen      = 0x0
// [7]     brstlen2     = 0x0
// [5:4]   mem_width    = 0x1(0x1: DDR 16bit; 0x2: DDR 32bit)
// [3:0]   dram_type    = 0x6(6:DDR3;7:DDR4)
//         initial value= 0x0000_0000
// setmem /w 0x10178050 = 0x70000216
    ldr r1, =0x70000216
    str r1, [r2, #0x50]

// DDRC_RNKCFG.
// [16]    mem_x4        = 0x0
// [13:12] mem_map       = 0x0
// [11:10] mem_bankgroup = 0x0(uesd in DDR4)
// [9:8]   mem_bank      = 0x1(0--4bank;1---8bank,2--16bank)
// [6:4]   mem_row       = 0x5(当前颗粒行位宽：16=mem_row+11)
// [2:0]   mem_col       = 0x2(当前颗粒列位宽：10=mem_col+8)
//         initial value = 0x0000_0022
    ldr r1, =0x152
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
//   CAS Latency = 0xa
//   WR          = 0xa
// DDR_MR1.
// Output Driver    = 0x1
// Rtt_Nom          = 0x1
// Additive Latency = 0x0
// setmem /w 0x101780f0  = 0x61b60
// ldr r1, =0x61b60
// str r1, [r2, #0xf0]

// DDRC_CFG_EMRS23.
// [31:16] emrs3=0x0
// [15:0]  emrs2=0x10
// DDR_MR2.
//   CAS write Latency = 0x7
// setmem /w 0x101780f4 = 0x10
// ldr r1, =0x10
// str r1, [r2, #0xf4]

// DDRC_CFG_TIMING0.
// [31:28]  tmrd     = 0x2
// [27:24]  trrd     = 0x3
// [23:19]  trp      = 0x5
// [18:14]  trcd     = 0x5
// [13:8]   trc      = 0x11
// [5:0]    tras     = 0xc
// initial value     = 0xffff_ff3f
// setmem /w 0x10178100 = 0x2329510c
    ldr r1, =0x2339D710
    str r1, [r2, #0x100]

// DDRC_CFG_TIMING1.
// [31:24]  tsre     = 0x40
// [23:20]  trtw     = 0x2
// [19:15]  twl      = 0x7
// [14:10]  tcl      = 0xa
// [8:0]    trfc     = 0x75
// initial value     = 0xff22_15ff
// setmem /w 0x10178104 = 0x4023a875
    ldr r1, =0x4044b48c
    str r1, [r2, #0x104]

// DDRC_CFG_TIMING2.
// [31:28]  tcke     = 0x7
// [27:24]  twtr     = 0x3
// [17:12]  tfaw     = 0xf
// [10:0]   taref    = 0x00
//   initial value   = 0xf303_f000
// setmem /w 0x10178108 = 0x7300f000
    ldr r1, =0xf4011000
    str r1, [r2, #0x108]

// DDRC_CFG_TIMING3.
// [31:22]  tzq_prd  = 0x3ff
// [21:13]  tzqinit  = 0x1ff
// [12:8]   taond    = 0x5(twl-2)
// [7:4]    txard    = 0xf
// [3:0]    trtp     = 0x3
//   initial value   = 0xffff_e0f2
// setmem /w 0x1017810c = 0xffffe5f3
    ldr r1, =0xffffe7f4
    str r1, [r2, #0x10c]

// DDRC_CFG_TIMING4.
// [30:28] trodt_ext = 0x0
// [24:20] tmod      = 0x6
// [19:16] twlo      = 0xf
// [13:8]  twldqsen  = 0x20
// [5:0]   twlmrd    = 0x0
//     initial value = 0x11ff_2000
// setmem /w 0x10178110 = 0x6f2000
    ldr r1, =0x7f2000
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
    ldr r1, =0x1307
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
    ldr r1, =0x55
    str r1, [r2, #0x118]

// DDRC_CFG_TIMING7.(only for multi-rank)

// DDRC_CFG_CRC.
// [20]   crc_pipe_bypass = 0x1(when DDR is DDR4 ,Please configure 0)
// [17:0] device_x8_x4    = 0x0(0:X8/X16 ;1:X4)
//        initial value   = 0x0000_0000
// setmem /w 0x10178198 = 0x100000
    ldr r1, =0x100000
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
// *           read 0x10178000+0x294,   until bit[0]=0x0, indicate DMC0 has exit self-refresh.           *
// *******************************************************************************************************
1: // sd5117p_wait_exit_selfrefresh:
    ldr r1, [r2, #0x294]
    and r1, r1, #0x1
    cmp r1, #0
    bne 1b // sd5117p_wait_exit_selfrefresh

// **************************** DDRC registers config completed ******************************************

// ********** Second, config DDRPHY registers and start DDR initialization/training **********************

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step4: Config DDRPHY Registers                                          *
// *                                                                                                     *
// *******************************************************************************************************
    ldr r2, =0x1017c000
// rnk2rnk
// [31:29] dfi2iomap      = 0x3
//         initial value  = 0x0000_0000
// setmem /w 0x1017c074 = 0x60000000
//setmem /w 0x1017c074 = 0x40000000  17k
    ldr r1, =0x60000000
    str r1, [r2, #0x74]

// assert pll power down
// PLLCTRL(??DX????2?bytelane).
// [31:28] dx_pll_powerdown_47 = 0xf
// [25:24] dx_pll_powerdown_23 = 0x3
// [9]     ac_pll_en_cal       = 0x1
// [8]     ac_pll_enphsel      = 0x1
// [2:0]   pll_pwdn            = 0x7(AC PLL/DX1/DX0)
//         initial value       = 0x0000_0300
// setmem /w 0x1017c018 = 0xf3000307
    ldr r1, =0xf3000307
    str r1, [r2, #0x18]

//wait 2us(pll power down time,??????1us)
    ldr r1, =10
    ldr r3, =0x10100800
1: // delay_10us:
    ldr r4, [r3, #0]
    subs r1, r1, #1
    cmp r1, #0
    bne 1b // delay_10us

// deassert pll power down
// setmem /w 0x1017c018 = 0xf3000302
    ldr r1, =0xf3000302
    str r1, [r2, #0x18]

// PHYTIMER0.
// [31:12] t_dram_cke_high(tXPR) = 0x36 (tRFC+10ns,,????,?540ns?)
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
    ldr r1, =0x4e200080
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
    ldr r1, =0x1c0c22
    str r1, [r2, #0x2c]

// ADDRPHBOUND.
// [20:16]addrph_a       = 0x0(??cmd2t,??????0)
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
    ldr r1, =0x3ccb3331
    str r1, [r2, #0x30]

// DRAMTIMER1(tCK is DDR period).
// [29:25] t_rtw = 0xc(unit:1tCK)
// [24:16] t_rfc = 0x75(unit:2tck)
// [14:9]  t_faw = 0x8(unit:4tCK)
// [8:4]   t_mod = 0x6(unit:2tCK)
// [3:0]   t_mrd = 0x4(Not use in current design)
// initial value  = 0x0000_0000
// setmem /w 0x1017c034 = 0x18751064
    ldr r1, =0x2cd218c4
    str r1, [r2, #0x34]

// DRAMTIMER2(tCK is DDR period).
// [31]    t_ccd  = 0x0(unit:1tCK)
// [29:20] t_dllk = 0x200(unit:1tCK,ues value 512nCK)
// [19:16] t_cke  = 0x2(unit:4tCK)
// [14:10] t_xp   = 0x2(unit:2tCK)
// [9:0]   t_xs   = 0x80(unit:1tCK,phy????xs_req,???????)
// initial value   = 0x0000_0000
// setmem /w 0x1017c038 = 0x20020880
    ldr r1, =0x3ff21080
    str r1, [r2, #0x38]

// DRAMTIMER3(tCK is DDR period).
// [31:28] t_wr      = 0x3(unit:4tCK)
// [27:24] tdshtrain = 0x2(ues in LPDDR4)
// [23:10] t_init5   = 0x400(ues in LPDDR4)
// [9:0]   t_zcal    = 0x100(unit:2tCK,max(640ns,512CK))
//    initial value  = 0x0210_0200
// setmem /w 0x1017c03c = 0x32100100
    ldr r1, =0x50100200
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
    ldr r1, =0x603464b0
    str r1, [r2, #0x40]

// DRAMTIMER5(tCK is DDR period).
// [11:8] t_odton_h = 0x0(unit:1tCK)
// [7:0]  t_wl      = 0x7(unit:1tCK)
//   initial value  = 0x0000_0000
// setmem /w 0x1017c0bc = 0x7
    ldr r1, =0x9
    str r1, [r2, #0xbc]

// MODEREG01.
// [31:16] mr1 = 0x40(DRV:40ohm,ODT120ohm)
// [15:0]  mr0 = 0x1b60
// setmem /w 0x1017c064 = 0x401b60
    ldr r1, =0x401f14
    str r1, [r2, #0x64]

// MODEREG23.
// [31:16] mr3 = 0x0
// [15:0]  mr2 = 0x10
// setmem /w 0x1017c068 = 0x10
    ldr r1, =0x20
    str r1, [r2, #0x68]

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
// [3:0  ] rs_rstcont_passthrough    = 0x1(?????????)
//    initial value  = 0x0000_0000
// setmem /w 0x1017c0b0 = 0x1
    ldr r1, =0x1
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
// [5]     dynamic_dqsen        = 0x1(????????????,?????????)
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
    ldr r1, =0xca020000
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
    ldr r1, =0x60cc8080
    str r1, [r2, #0x48]

// TRAINCTRL4.
// setmem /w 0x1017c114 = 0x28066100
    ldr r1, =0x28066100
    str r1, [r2, #0x114]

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
// [25] ynatrk_rdqs_cnt_clr_en  = 0x1
// [24] ynatrk_rdqsg_cnt_clr_en = 0x1
// [22] wdqsX_just_one_rank     = 0x1
// [21] wl_wren_one_rank_handle = 0x1
// [7]  gdsrt_mrank_en          = 0x0
// [4]  dlymeas_upd_rdqsbdl_en  = 0x1
//      initial value           = 0x0360_0090
// setmem /w 0x1017c11c = 0x3600010
    ldr r3, = 0x10100800
    ldr r4, [r3]
    ldr r3, = 0x51176100
    cmp r4, r3
    beq 1f // v_ddr_ctrl7
    ldr r1, =0xB600010
    b   2f // set_diff_ctrl7
1: // v_ddr_ctrl7:
    ldr r1, =0x3600010
2: // set_diff_ctrl7:
    str r1, [r2, #0x11c]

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
// setmem /w 0x1017c070 = 0x10200606  17k
    ldr r1, =0x1a300908     // 17p
    str r1, [r2, #0x70]

    ldr r2, =0x1017d000
// DQSSEL.
// [17:16] dxctl_dmswap_sel = 0x1
// [15:0]  dxctl_dqswap_sel = 0xd1e2
//     initial value  = 0x0002_ff00
// setmem /w 0x1017d208 = 0x1d1e2
//setmem /w 0x1017d208 = 0x2FF00 17k
    ldr r1, =0x1d1e2        // 17p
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
//setmem /w 0x1017c084 = 0x2104100 17k
    ldr r1, =0x3104100      // 17p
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
// Bit[31:29] : RONSEL for CK2.
// Bit[28:26] : RONSEL for CK1.
// Bit[25:23] : RONSEL for CK0.
// Bit[22:0]: Reserved registers for the future.
// initial value  = 0xffff_0000
// setmem /w 0x1017d078 = 0xffff0000
    ldr r1, =0xffff0000
    str r1, [r2, #0x78]

// IOCTL(AC_Static_Reg_DDR4).
// [28]    zcal_mode_sel                     = 0x0
// [27:16] ck_ioctl_ronsel                   = 0xfff(DRV:34 ohm)
// [14:12] acctl_ioctl_odtsel                = 0x0
// [11:9 ] ac2t_ioctl_ronsel                 = 0x4(2T DRV:60 ohm)
// [ 8:6 ] ac1t_ioctl_ronsel                 = 0x5(1T DRV:48 ohm)
// [5]     ioctl_odtpu                       = 0x0(DDR4?LPDDR3=>set to 0x1)
// [4]     acctl_zcal_vomsel                 = 0x0
// [3]     acctl_ioctl_genvref_dram_refsel_0 = 0x0
// [2]     acctl_ioctl_genvref_dram_refsel_1 = 0x0
// [1]     acctl_ioctl_genvref_dram_refsel_2 = 0x0
// [0]     acctl_ioctl_aciopldn              = 0x0
//         initial value                     = 0x0fff_0fe0
// setmem /w 0x1017d018 = 0xfff0940
// setmem /w 0x1017d018 = 0xfff0140 17k
    ldr r1, =0xfff0940      // 17p
    str  r1, [r2, #0x18]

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
// setmem /w 0x1017d204 = 0x4801B005 17k
    ldr r1, =0x48012005     // 17p
    str r1, [r2, #0x204]

// DTOCTL(AC_Static_Reg_DDR4).
// [11]    acctl_ioctl_ten_oe = 0x6
//         initial value      = 0x0000_0000
// setmem /w 0x1017d0d0 = 0x0
    ldr r1, =0x0
    str r1, [r2, #0xd0]

    ldr r2, =0x1017c000
// DVREF_STATUS.
// [17:12] vrftres_dvref_ub(read only)
// [11:6]  vrftres_dvref_lb(read only)
// [5:0]   vrftres_dvref  = 0x8(same with MR6[5:0])
//         initial value  = 0x0000_0008
// setmem /w 0x1017c270 = 0x8
// ldr r1, =0x8
// str r1, [r2, #0x270]

// setmem /w 0x1017c2f0 = 0x8
// ldr r1, =0x8
// str r1, [r2, #0x2f0]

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
// setmem /w 0x1017c208 = 0x2f80000
    ldr r1, =0x2f80000
    str r1, [r2, #0x208]

// setmem /w 0x1017c288 = 0x2f80000
    ldr r1, =0x2f80000
    str r1, [r2, #0x288]

// *******************************************************************************************************
// *                                                                                                     *
// *                             Step5: Start DDRPHY init, and check result                              *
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
    ldr r1, =0x17ff
    str r1, [r2, #0x4]

// *******************************************************************************************************
// *    read 0x1017c000+0x0004, until all bit =0x0, indicate DDRPHY init complete.                       *
// *    read 0x1017c000+0x0008, check error during DDRPHY init(all bit is 0: init pass, other is fail).  *
// *                                                                                                     *
// *******************************************************************************************************
1: // wait_ddrphy_init_done:
    ldr r1, [r2, #4]
    cmp r1, #0
    bne 1b // wait_ddrphy_init_done

1: // check_ddrphy_error:
    ldr r1, [r2, #8]
    cmp r1, #0
    bne 1b // check_ddrphy_error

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
// [5]     dynamic_dqsen       = 0x0(????????????,?????????)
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
// *                             Step6: Config DMC Registers                                             *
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
// ldr r1, =0x401
// str r1, [r2, #0x28]

// DDRC_CFG_TIMING2. config taref,enable auto-refresh
// [31:28]  tcke   = 0x7
// [27:24]  twtr   = 0x3
// [17:12]  tfaw   = 0xf
// [10:0]   taref  = 0x051(3.90 us)
//   initial value = 0xf3ff_f000
// setmem /w 0x10178108 = 0x7300f051
    ldr r1, =0xf4011071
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
// * MDDRC/DDRPHY/DDR initialization has been completed. That's Over!                                    *
// *                                                                                                     *
// *******************************************************************************************************
    bx r9
