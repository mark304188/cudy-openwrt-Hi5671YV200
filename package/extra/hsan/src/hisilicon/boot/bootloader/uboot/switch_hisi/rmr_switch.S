#define HI_SYSCTRL_REG_BASE		0x10100000
#define HI_REG_SC_CHIP_ID		0x0800
#define HI_CHIP_ID_MASK			0xffffff00
#define HI_CHIP_ID_XILING		0x51820100
#define HI_ESBC_ADDR_XILING	0x1c001000

.global	_start
_start:
	ldr r2, =HI_SYSCTRL_REG_BASE				@ 获取芯片ID
	ldr r1, [r2 , #HI_REG_SC_CHIP_ID]
	ldr r3, =HI_CHIP_ID_MASK
	and r1, r1, r3

	ldr r4, =HI_CHIP_ID_XILING					@ if chipid is XINLING V100
	cmp r1, r4
	bne go_to_esbc_jiuzhai
	ldr r1, =HI_ESBC_ADDR_XILING
	mov pc, r1

go_to_esbc_jiuzhai:
	ldr	r1, =0x101000A8							@ MMIO mapped RVBAR[0] register
	ldr	r0, =0x11841000							@ start address, to be replaced
	str	r0, [r1]
	dsb	sy
	isb	sy

	@ execute warm reset to switch aarch64
	mrc	p15, 0, r2, c12, c0, 2					@ read RMR register
	orr	r2, r2, #3 								@ request reset in AArch64
	mcr	p15, 0, r2, c12, c0, 2					@ write RMR register
	isb	sy

1:	wfi
	b	1b
