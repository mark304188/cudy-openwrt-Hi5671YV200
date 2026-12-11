#############################################################################
# Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
#############################################################################
#
HI_CURRENT_DIR =$(shell pwd)
HI_TOOLS=
HI_TOOLS+=$(HI_CURRENT_DIR)/addecc
HI_TOOLS+=$(HI_CURRENT_DIR)/page_reverse

all: build install

.PHONY: build
build:
	@for subdir in $(HI_TOOLS); do \
			if [ -f $$subdir/Makefile ] ; then \
				make -C $$subdir || exit 1; \
			fi;\
	done;

.PHONY: install
install:
	@if [ ! -d $(HI_TOOLS_DIR)/hi_makeimage ];then \
		mkdir -p $(HI_TOOLS_DIR)/hi_makeimage; \
	fi;
	@cp -af $(HI_CURRENT_DIR)/addecc/hi_addecc $(HI_TOOLS_DIR)/hi_makeimage
	@cp -af $(HI_CURRENT_DIR)/page_reverse/hi_page_reverse $(HI_TOOLS_DIR)/hi_makeimage
	@cp -af mkp $(HI_TOOLS_DIR)/hi_makeimage

.PHONY: clean
clean:
	rm $(HI_TOOLS_DIR)/hi_makeimage/hi_addecc
	rm $(HI_TOOLS_DIR)/hi_makeimage/hi_page_reverse
	rm -rf $(HI_TOOLS_DIR)/hi_makeimage
	@for subdir in $(HI_TOOLS); do \
			if [ -f $$subdir/Makefile ] ; then \
				make clean -C $$subdir || exit 1; \
			fi;\
	done;
