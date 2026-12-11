#############################################################################
# (c) Copyright Hisilicon technology 2011
#############################################################################
include $(HI_CONFIG)

CC=gcc -g

HI_CFLAGS  := -DCONFIG_HI_PRODUCT_VERSION=\"$(HI_PRODUCT_VERSION)\" -DHI_VERSION_RELEASE=1
HI_CFLAGS += -I$(HI_HISI_LINUX_DIR)/basic/common
HI_CFLAGS += -I$(HI_HISI_LINUX_DIR)/basic/include
HI_CFLAGS += -DCONFIG_HI_PROJECT_DIR=\"$(HI_ROOT_DIR)\"

HOST_TOOLS-y +=  boot_pack
HOST_TOOLS-y +=  rsa_gen rsa_sign rand_gen os_enc sec_boot_img_pack
HOST_TOOLS-y +=  os_enc_tee
HOST_TOOLS-y +=  uimage_addsize
HOST_TOOLS-y +=  clitrans fileaddcrc

HOST_TOOLS = $(HOST_TOOLS-y)

all: $(HOST_TOOLS)

clitrans: hi_tools_cli.o
	$(CC) -o $@ $?

fileaddcrc: hi_tools_file_add_crc32.o
	$(CC) -o $@ $?

rsa_gen: hi_rsa_gen.o
	$(CC) -o $@ $?

rsa_sign: hi_rsa_sign.o
	$(CC) -o $@ $?

rand_gen: hi_rand_gen.o
	$(CC) -o $@ $?

os_enc: hi_os_encrypt.o
	$(CC) -o $@ $?

os_enc_tee: hi_os_encrypt_tee.o
	$(CC) -o $@ $?

boot_pack: hi_boot_multi.o
	$(CC) -o $@ $?

sec_boot_img_pack: hi_rsa_gen_image.o
	$(CC) -o $@ $?

uimage_addsize: hi_tools_uimage_addsize.o
	$(CC) -o $@ $?

.PHONY: install
install:
	@mv $(HOST_TOOLS) $(HI_TOOLS_DIR)/

.PHONY: clean
clean:
	@rm -f *.o;
	rm -f $(HOST_TOOLS);
	cd $(HI_TOOLS_DIR)/;rm -f $(HOST_TOOLS);

%.o: %.c
	$(CC) $(HI_CFLAGS) -c $^ -o $@
