/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2024. All rights reserved.
 * Description: emei ddr_init
 * Author: hsan
 */

#include "hi_ddr_config.h"

#ifndef DEFAULT_DDRFREQ
#define DEFAULT_DDRFREQ 0xdfdf0781
#endif

#define TESTREG_DDRFREQ 0x10100C14

//#define CONFIG_DDR4

.globl ddr_init
ddr_init:
    mov r8, lr
    b main

table_ddr_cfg:
	/* PPL_CTRL0|PPL_CTRL1|FNPLL_CFG0 */
	.word 0xdfdf0333, 0x010285C4, 0x19000000, 0x0
	.word 0xdfdf0667, 0x010505C4, 0x19000000, 0x0
	.word 0xdfdf0781, 0x0105D5C4, 0x19000000, 0x0
	.word 0xdfdf0800, 0x010605C4, 0x19000000, 0x0
	.word 0xdfdf0850, 0x010665C4, 0x19000000, 0x0
	.word 0xdfdf0933, 0x0106F5C4, 0x19F5C28F, 0x0
	.word 0x0, 0x0, 0x0, 0x0

main:
    bl ldoc_init
#ifdef CONFIG_DDR_DEBUG
    ldr r1, =TESTREG_DDRFREQ
    ldr r6, [r1]
    cmp r6, #0
    bne table_cmp
#endif
    ldr r6, =DEFAULT_DDRFREQ // default 781.25M
#ifdef CONFIG_DDR_DEBUG
    str r6, [r1]
#endif

table_cmp:
    adr r4, table_ddr_cfg
1:
    ldr r2, [r4]
    cmp r2, #0
    bxeq lr //return
    cmp r2, r6
    beq table_cmp_done
    add r4, r4, #16
    b 1b

table_cmp_done:
    ldr r1, [r4, #0x4]
    ldr r2, [r4, #0x8]
    ldr r3, [r4, #0xc]

    bl ddr_pll_init
    bl ddrc_clken_unreset
    bl ddrc_init
    mov lr, r8
    bx lr
.ltorg

ldoc_init:
    ldr r1, =0x6
    ldr r2, =0x14900614
    ldr r4, =0x10100800
set_ldoc_vcc:
    ldr r3, [r2, #0]
    bic r3, r3, #0x1F800
    orr r3, r3, r1, LSL #11
    str r3, [r2, #0]

    ldr r3, =0x1046B
ldoc_delay_10ms:
    ldr r5, [r4, #0]
    subs r3, r3, #1
    cmp r3, #0
    bne ldoc_delay_10ms

    add r1, r1, #1
    cmp r1, #0x15
    bne set_ldoc_vcc
    bx lr

/*
 r1:ctrl0,r2:ctrl1,r3:fnpll cfg
 */
ddr_pll_init:
    ldr r0, =0x14880000
set_ddr_pll:
    str r1, [r0, #0x74]
    str r2, [r0, #0x78]

/* 等待10us */
    ldr r3, =0x20000

pll_wait_10us:
    sub r3, r3, #1
    cmp r3, #0
    bne pll_wait_10us

/* power up */
    ldr r1, [r0, #0x74]
    bic r1, r1, #0x1<<7
    str r1, [r0, #0x74]

    ldr r2, =0x1
    str r2, [r0, #0x1C8]
    ldr r2, =0x0
    str r2, [r0, #0x138]

counter_init:
    ldr r3, = 0x0           // PLL锁定防抖动读取次数
    ldr r4, = 0x0           // PLL等待锁定读取总次数

/* bne:为假；beq：为真 */
wait_pll_lock:
    ldr r1, = 0x14880090
    ldr r2, [r1]
    and r2, r2,#0x1<<27     // 读取0x1488_0090【27】至r2
    add r4, r4, #1          // 总读取次数 +1
    cmp r4, #0x800
    beq ddr_pll_error       // r4 == 2048，则保持在slow_mode
    cmp r2, #0x1<<27        // 0x1488_0090【27】== 0x1
    bne clear_count         // !=0x1则将r3计数器清0
    add r3, r3, #1          // ==0x1则将r3计数器 +1
    cmp r3, #0xa
    bxeq lr          // 若连续10次读取都为0x1，则进行模式切换
    b   wait_pll_lock       // 否则继续下一次轮回

clear_count:
    ldr r3, = 0x0
    b   wait_pll_lock

ddr_pll_error:
    ldr r1, = 0x10100c08
    ldr r2, = 0xdead0003
    str r2, [r1]
    b   .                   // PLL锁定失败则软件停留原处

ddrc_clken_unreset:
    ldr r2, =0x148a0000
    ldr r1, [r2, #0x14]
    orr r1, r1, #0x30
    str r1, [r2, #0x14]

    ldr r1, [r2, #0x34]
    and r3, r1, #0x3
    cmp r3, #0x3
    bne 2f
    bic r1, r1, #0x3
    str r1, [r2, #0x34]
/* delay 10ms */
    ldr r3, =0x1046B
1:
    subs r3, r3, #1
    cmp r3, #0
    bne 1b
2:
    ldr r1, [r2, #0x34]
    orr r1, r1, #0x3
    str r1, [r2, #0x34]

sd5117p_ddr_wait_unreset_done:
    ldr r1, [r2, #0x34]
    and r1, r1, #0x3
    cmp r1, #0x3
    bne sd5117p_ddr_wait_unreset_done
    bx lr

/*
 parm1(r6):freq
 */
#ifdef CONFIG_DDR4
init_table:
    .word 0xdfdf0933
    b ddr4_init_933m
    .word 0
#else
init_table:
    .word 0xdfdf0667
    b ddr3_init_667m
    .word 0xdfdf0800
    b ddr3_init_800m
    .word 0xdfdf0933
    b ddr3_init_933m
    .word 0
#endif

ddrc_init:
    mov r9, lr
    adr r3, init_table
1:
    ldr r2, [r3]
    cmp r2, #0
    bxeq r9
    cmp r2, r6
    bcc 2f
    add r3, r3, #4
    mov pc, r3
2:
    add r3, r3, #8
    b 1b

#ifdef CONFIG_DDR4
#include "ddr4_init_933m.S"
#else
#include "ddr3_init_667m.S"
#include "ddr3_init_800m.S"
#include "ddr3_init_933m.S"
#endif
