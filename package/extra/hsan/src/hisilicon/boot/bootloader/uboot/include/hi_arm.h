/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2021. All rights reserved.
 * Description: arm32 common define
 * Author: hsan
 */
#ifndef HI_ARM32_H
#define HI_ARM32_H

#define ARM32_CPSR_MODE_MASK 0x1F
#define ARM32_CPSR_MODE_USR 0x10
#define ARM32_CPSR_MODE_FIQ 0x11
#define ARM32_CPSR_MODE_IRQ 0x12
#define ARM32_CPSR_MODE_SVC 0x13
#define ARM32_CPSR_MODE_MON 0x16
#define ARM32_CPSR_MODE_ABT 0x17
#define ARM32_CPSR_MODE_UND 0x1b
#define ARM32_CPSR_MODE_SYS 0x1f
#define ARM32_CPSR_F (1 << 6)
#define ARM32_CPSR_I (1 << 7)

#define ARM32_SCR_NS        0x1
#define ARM32_SCR_IRQ       0x2
#define ARM32_SCR_FIQ       0x4

#define ARMV7_NSACR_CP10 (1 << 10)
#define ARMV7_NSACR_CP11 (1 << 11)
#define ARMV7_NSACR_PLE  (1 << 16)
#define ARMV7_NSACR_TL   (1 << 17)
#define ARMV7_NSACR_SMP  (1 << 18)
#define ARMV7_ACTLR_FW   (1 << 0)
#define ARMV7_ACTLR_SMP  (1 << 6)


#endif /* HI_ARM32_H */
