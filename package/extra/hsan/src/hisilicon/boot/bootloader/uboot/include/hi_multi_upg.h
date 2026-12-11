/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description:
 * Author: hsan
 * Create: 2023-03
 */

#ifndef __HI_MULTI_UPG_H__
#define __HI_MULTI_UPG_H__

#include <hi_types.h>

/* sub file max num */
#define HI_MAX_LAYER_NUM     16
#define HI_UPG_INT_LEN       4
#define HI_UPG_STR_LEN       64
#define HI_UPG_DATE_LEN      16
#define HI_UPG_INI_KEY_LEN   32
#define HI_UPG_INI_VALUE_LEN 32
#define HI_UPG_INI_LINE_LEN 128

#define HI_UPG_MAX_NUMLEN   20
#define HI_UPG_MAX_FILENAME 256

enum hi_mupg_status_e {
	HI_MUPG_IDLE = 0,
	HI_MUPG_RUNNING,
	HI_MUPG_DONE,
};

enum hi_boot_part_e {
	HI_BOOT_MAIN = 0,
	HI_BOOT_SLAVE,
};

enum hi_boot_multi_e {
	HI_BOOT_MULTI_MAIN = 1,
	HI_BOOT_MULTI_SLAVE,
};

/* subfile info */
struct hi_upg_layer_st {
	uchar file_type[HI_UPG_INT_LEN];
	uchar file_offset[HI_UPG_INT_LEN];
	uchar file_len[HI_UPG_INT_LEN];
	uchar soft_version[HI_UPG_STR_LEN];
};

/* pkt signature info */
struct hi_upg_signinfo_st {
	uchar has_sign;
	uchar rsa_bits;
	uchar hash_algo;
	uchar reserved;
};

#define ATP_UPG_SIGNATURE_ISSUER_SIZE (HI_UPG_DATE_LEN + HI_UPG_DATE_LEN + HI_UPG_STR_LEN)

/* signature data at the end of pkt */
struct hi_upg_signature_st {
	uchar not_before[HI_UPG_DATE_LEN];
	uchar not_after[HI_UPG_DATE_LEN];
	uchar issuer[HI_UPG_STR_LEN];
	uchar *signature;
};

/* pkt header format */
struct hi_upg_file_header_st {
	uchar magic_num[HI_UPG_INT_LEN];
	uchar product_name[HI_UPG_STR_LEN];
	uchar soft_version[HI_UPG_STR_LEN];
	uchar vendor_id[HI_UPG_DATE_LEN];
	uchar chip_version[HI_UPG_DATE_LEN];
	uint32_t test_flag[HI_UPG_DATE_LEN];
	struct hi_upg_signinfo_st sign_info;
	uchar reserved[HI_UPG_INT_LEN];
	uchar pkg_num[HI_UPG_INT_LEN];
	struct hi_upg_layer_st layout[HI_MAX_LAYER_NUM];
	uchar pkg_total_length[HI_UPG_INT_LEN];
	uchar head_crc[HI_UPG_INT_LEN];
};

/* parsed subfile structure */
struct hi_upg_subfile_st {
	uint32_t pkg_type;
	uint32_t pkg_offset;
	uint32_t pkg_len;
	char  *version;
	char  *url;
	uchar need_update;
	void   *arg;
	struct hi_upg_file_st *parent;
	struct hi_upg_subfile_st *next;
};

/* parsed multi-system file structure */
struct hi_upg_file_st {
	char *version;
	char *product_info;
	char *status_url;
	uint32_t b_unknown_format;
	struct hi_upg_signinfo_st sign_info;
	void *arg;
	struct hi_upg_subfile_st  *sub_files;
};

struct hi_upg_ini_item_st {
	char cfg[HI_UPG_INI_KEY_LEN];
	char value[HI_UPG_INI_VALUE_LEN];
	struct hi_upg_ini_item_st *next;
	struct hi_upg_ini_section_st *parent;
};

struct hi_upg_ini_section_st {
	uint32_t type;
	uint32_t item_num;
	struct hi_upg_ini_item_st *item_list;
	struct hi_upg_ini_section_st *next;
};

struct hi_upg_ini_file_st {
	uint32_t section_num;
	struct hi_upg_ini_section_st *section_list;
};

struct hi_upg_ctx_st {
	struct hi_upg_file_st	    *pkg_list;
	struct hi_upg_ini_section_st *ini_section;
	uchar *image_buff;
	uint32_t len;
	const char *cfg_tool;
	const char *version;
};

struct hi_upg_info_s {
	char  file[HI_UPG_MAX_FILENAME];
	char  addr_data[HI_UPG_MAX_NUMLEN];
	uint32_t addr;
	uint32_t fsize;
	char  len_data[HI_UPG_MAX_NUMLEN];
	uint32_t len;
};

uint32_t hi_mupg_reset(void);
void multiupg_start(void);

#endif /* __HI_MULTI_UPG_H__ */
