## CC
ifeq ($(HI_PRODUCT_CHIP_NAME), jiuzhai)
HI_PAD_TO_ADDR = 0x11841000
HI_TEXT_ADDR = 0x11840000
endif
ifeq ($(HI_PRODUCT_CHIP_NAME), xiling)
HI_PAD_TO_ADDR = 0x1c001000
HI_TEXT_ADDR = 0x1c000000
endif

HI_OBJCFLAGS := --pad-to=$(HI_PAD_TO_ADDR) --gap-fill=0x00
HI_LDFLAGS   := -Bstatic -T l-loader.lds -Ttext $(HI_TEXT_ADDR)
RAM_OBJS     := rmr_switch.o
CFLAGS       := -march=armv8-a

all: rmr_switch.bin

rmr_switch.bin: $(RAM_OBJS)
	$(LD) $(HI_LDFLAGS) $(RAM_OBJS) -Map rmr_switch.map -o rmr_switch.elf
	@$(OBJCOPY) ${HI_OBJCFLAGS} -O binary rmr_switch.elf rmr_switch.bin;


%.o: %.S
	$(CC) $(CFLAGS) -c -o $@ $<


clean:
	rm -f *.o *.map *.elf rmr_switch.bin
