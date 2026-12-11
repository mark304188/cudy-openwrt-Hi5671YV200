set(CPPFLAGS)

list(APPEND CPPFLAGS
 -Wall
 -Werror
 -Wstack-protector
 -Os
 -D__KERNEL__
 -D__UBOOT__
 -Wstrict-prototypes
 -fno-builtin
 -ffreestanding
 -std=gnu11
 -fshort-wchar
 -fno-strict-aliasing
 -fno-PIE
 -g
 -fstack-usage
 -Werror=date-time
 -D__ARM__
 -marm
 -mno-thumb-interwork
 -mabi=aapcs-linux
 -mword-relocations
 -fno-pic
 -mno-unaligned-access
 -ffunction-sections
 -fdata-sections
 -fno-common
 -ffixed-r9
 -msoft-float
 -pipe
 -march=armv7-a
 -D__LINUX_ARM_ARCH__=7
 -mtune=generic-armv7-a
)

set(CLIB  ${CPPFLAGS})
set(ASMLIB ${CPPFLAGS})
