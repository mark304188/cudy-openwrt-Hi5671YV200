#############################################################################
# Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#############################################################################

CC=gcc

HI_CFLAGS := -I./include -w

HOST_TOOLS-y += hi_page_reverse

HOST_TOOLS = $(HOST_TOOLS-y)

all: $(HOST_TOOLS) install

hi_page_reverse: page_reverse.o
	$(CC) -o $@ $?

.PHONY: install
install:

.PHONY: clean
clean:
	@rm -f *.o;
	rm -f $(HOST_TOOLS);

%.o: %.c
	$(CC) $(HI_CFLAGS) -c $^ -o $@
