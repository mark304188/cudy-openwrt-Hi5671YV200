#############################################################################
# (c) Copyright Hisilicon technology 2011
#############################################################################

CC=gcc

HOST_TOOLS-y += hi_shardingimage

HOST_TOOLS = $(HOST_TOOLS-y)

HI_CFLAGS := -w
all: $(HOST_TOOLS) install

hi_shardingimage: hi_shardingimage.o
	$(CC) -o $@ $?

.PHONY: install
install:
	@mv hi_shardingimage $(HI_TOOLS_DIR)/;

.PHONY: clean
clean:
	@rm -f *.o;
	rm -f $(HOST_TOOLS);
	cd $(HI_TOOLS_DIR)/;rm -f $(HOST_TOOLS);cd -;

%.o: %.c
	$(CC) $(HI_CFLAGS) -c $^ -o $@
