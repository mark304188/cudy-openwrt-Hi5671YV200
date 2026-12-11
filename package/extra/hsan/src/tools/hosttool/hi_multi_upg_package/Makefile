#############################################################################
# (c) Copyright Hisilicon technology 2011
#############################################################################

CC=gcc

OUTPUT_BIN=hi_pkger hi_onetrack_pkger hi_multiupg_ini

all: clean build install

.PHONY: build
build:
	$(CC) hi_tools_pkger.c hi_tools_util.c -o hi_pkger -lcrypto
	$(CC) hi_tools_onetrack_pkger.c hi_tools_util.c -o hi_onetrack_pkger
	$(CC) hi_tools_multiupg_ini.c -o hi_multiupg_ini

.PHONY: install
install:
	@mv hi_pkger $(HI_TOOLS_DIR)/;
	@mv hi_onetrack_pkger $(HI_TOOLS_DIR)/;
	@mv hi_multiupg_ini $(HI_TOOLS_DIR)/;
	@cp -af hi_mk_upgpkg $(HI_TOOLS_DIR)/;
	@cp -af onetrack_sample $(HI_TOOLS_DIR)/;
	@cp -af privatekey.pem $(HI_TOOLS_DIR)/;
	@cp -af config_luofu.ini $(HI_TOOLS_DIR)/;
	@cp -af config_emei.ini $(HI_TOOLS_DIR)/;
	@cp -af config_xiling.ini $(HI_TOOLS_DIR)/;

.PHONY: clean
clean:
	@rm -f *.o;
	rm -f $(OUTPUT_BIN);
	cd $(HI_TOOLS_DIR); \
	rm -f $(OUTPUT_BIN);\
	rm -f hi_mk_upgpkg; \
	rm -f onetrack_sample; \
	rm -f privatekey.pem; \
	rm -f config_luofu.ini; \
	rm -f config_emei.ini; \
	rm -f config_xiling.ini; \
	cd -;
