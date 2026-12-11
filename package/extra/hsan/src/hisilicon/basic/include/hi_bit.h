/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of bit definitions.
 * Author: HSAN
 * Create: 2021/12/20
*/

#ifndef HI_BIT_H
#define HI_BIT_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#define hi_bit(nr) (1UL << (nr))

#define HI_BIT31_1 hi_bit(31)
#define HI_BIT30_1 hi_bit(30)
#define HI_BIT29_1 hi_bit(29)
#define HI_BIT28_1 hi_bit(28)
#define HI_BIT27_1 hi_bit(27)
#define HI_BIT26_1 hi_bit(26)
#define HI_BIT25_1 hi_bit(25)
#define HI_BIT24_1 hi_bit(24)
#define HI_BIT23_1 hi_bit(23)
#define HI_BIT22_1 hi_bit(22)
#define HI_BIT21_1 hi_bit(21)
#define HI_BIT20_1 hi_bit(20)
#define HI_BIT19_1 hi_bit(19)
#define HI_BIT18_1 hi_bit(18)
#define HI_BIT17_1 hi_bit(17)
#define HI_BIT16_1 hi_bit(16)
#define HI_BIT15_1 hi_bit(15)
#define HI_BIT14_1 hi_bit(14)
#define HI_BIT13_1 hi_bit(13)
#define HI_BIT12_1 hi_bit(12)
#define HI_BIT11_1 hi_bit(11)
#define HI_BIT10_1 hi_bit(10)
#define HI_BIT09_1 hi_bit(9)
#define HI_BIT08_1 hi_bit(8)
#define HI_BIT07_1 hi_bit(7)
#define HI_BIT06_1 hi_bit(6)
#define HI_BIT05_1 hi_bit(5)
#define HI_BIT04_1 hi_bit(4)
#define HI_BIT03_1 hi_bit(3)
#define HI_BIT02_1 hi_bit(2)
#define HI_BIT01_1 hi_bit(1)
#define HI_BIT00_1 hi_bit(0)

#define HI_BIT31_0 (~HI_BIT31_1)
#define HI_BIT30_0 (~HI_BIT30_1)
#define HI_BIT29_0 (~HI_BIT29_1)
#define HI_BIT28_0 (~HI_BIT28_1)
#define HI_BIT27_0 (~HI_BIT27_1)
#define HI_BIT26_0 (~HI_BIT26_1)
#define HI_BIT25_0 (~HI_BIT25_1)
#define HI_BIT24_0 (~HI_BIT24_1)
#define HI_BIT23_0 (~HI_BIT23_1)
#define HI_BIT22_0 (~HI_BIT22_1)
#define HI_BIT21_0 (~HI_BIT21_1)
#define HI_BIT20_0 (~HI_BIT20_1)
#define HI_BIT19_0 (~HI_BIT19_1)
#define HI_BIT18_0 (~HI_BIT18_1)
#define HI_BIT17_0 (~HI_BIT17_1)
#define HI_BIT16_0 (~HI_BIT16_1)
#define HI_BIT15_0 (~HI_BIT15_1)
#define HI_BIT14_0 (~HI_BIT14_1)
#define HI_BIT13_0 (~HI_BIT13_1)
#define HI_BIT12_0 (~HI_BIT12_1)
#define HI_BIT11_0 (~HI_BIT11_1)
#define HI_BIT10_0 (~HI_BIT10_1)
#define HI_BIT09_0 (~HI_BIT09_1)
#define HI_BIT08_0 (~HI_BIT08_1)
#define HI_BIT07_0 (~HI_BIT07_1)
#define HI_BIT06_0 (~HI_BIT06_1)
#define HI_BIT05_0 (~HI_BIT05_1)
#define HI_BIT04_0 (~HI_BIT04_1)
#define HI_BIT03_0 (~HI_BIT03_1)
#define HI_BIT02_0 (~HI_BIT02_1)
#define HI_BIT01_0 (~HI_BIT01_1)
#define HI_BIT00_0 (~HI_BIT00_1)

#define HI_BITMASK_LOW01 0x00000001
#define HI_BITMASK_LOW02 0x00000003
#define HI_BITMASK_LOW03 0x00000007
#define HI_BITMASK_LOW04 0x0000000f
#define HI_BITMASK_LOW05 0x0000001f
#define HI_BITMASK_LOW06 0x0000003f
#define HI_BITMASK_LOW07 0x0000007f
#define HI_BITMASK_LOW08 0x000000ff
#define HI_BITMASK_LOW09 0x000001ff
#define HI_BITMASK_LOW10 0x000003ff
#define HI_BITMASK_LOW11 0x000007ff
#define HI_BITMASK_LOW12 0x00000fff
#define HI_BITMASK_LOW13 0x00001fff
#define HI_BITMASK_LOW14 0x00003fff
#define HI_BITMASK_LOW15 0x00007fff
#define HI_BITMASK_LOW16 0x0000ffff
#define HI_BITMASK_LOW18 0x0003ffff
#define HI_BITMASK_LOW20 0x000fffff
#define HI_BITMASK_LOW21 0x001fffff
#define HI_BITMASK_LOW22 0x003fffff
#define HI_BITMASK_LOW23 0x007fffff
#define HI_BITMASK_LOW24 0x00ffffff
#define HI_BITMASK_LOW25 0x01ffffff
#define HI_BITMASK_LOW26 0x03ffffff
#define HI_BITMASK_LOW28 0x0fffffff
#define HI_BITMASK_LOW30 0x3fffffff
#define HI_BITMASK_LOW31 0x7fffffff
#define HI_BITMASK_LOW32 0xffffffff

#define hi_bitmask_low(n) (hi_bit(n) - 1)

/* Non atomic bitops definition. */
#define hi_set_bit(var, bit_nr) ((var) |= (0x1 << (bit_nr)))
#define hi_clr_bit(var, bit_nr) ((var) &= (~(0x1 << (bit_nr))))
#define hi_test_bit(var, bit_nr) (0x1 & ((var) >> (bit_nr)))
#define hi_bit_mask(var, bit_nr) ((var) & ((1 << (bit_nr)) - 1))

#define hi_bit_get(var, bit_mask) ((((var) & (bit_mask)) == 0) ? 0 : 1)
#define hi_bit_set(var, bit_mask) ((var) |= (bit_mask))
#define hi_bit_clr(var, bit_mask) ((var) &= (~(bit_mask)))

#define hi_bit_all_mask(b) (0xffffffff >> (32 - (b)))
#define hi_bits_set(v, b, n, s) ((v) = ((v) & (~(hi_bit_all_mask(n) << (b)))) | (((s) & hi_bit_all_mask(n)) << (b)))
#define hi_bits_get(v, b, n) (((uint32_t)(v) >> (b)) & hi_bit_all_mask(n))

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_BIT_H */
