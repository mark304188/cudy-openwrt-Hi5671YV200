/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: upg_pkg_util
 * Author: hsan
 * Create: 2024-03
 * History: 2024-03
 */

#ifndef _HI_UPG_UTIL_H_
#define _HI_UPG_UTIL_H_

#include <stdio.h>
#include <getopt.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>

#ifndef hi_void
#define hi_void     void
#endif

#ifndef hi_uchar8
#define hi_uchar8   unsigned char
#endif

#ifndef hi_ushort16
#define hi_ushort16 unsigned short
#endif

#ifndef hi_uint32
#define hi_uint32   unsigned int
#endif

#ifndef hi_ulong32
#define hi_ulong32  unsigned long
#endif

#ifndef hi_uint64
#define hi_uint64   unsigned long long
#endif

#ifndef hi_char8
#define hi_char8    char
#endif

#ifndef hi_int32
#define hi_int32    int
#endif

#define HI_BHAL_BOOTLOADER_BASE_SIZE 0
#define HI_UPG_INI_SECTION_GLOBAL_NAME      "global"
#define HI_UPG_INI_GLOBAL_KEY_DOUBLE_SYSTEM "system_type"
#define HI_UPG_INI_GLOBAL_KEY_MULTIUPGTYPE  "multi_upg_start_type"
#define HI_UPG_INI_TYPE_KEY_MAIN_OFFSET     "main_offset"
#define HI_UPG_INI_TYPE_KEY_MAIN_LEN        "main_size"
#define HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET    "slave_offset"
#define HI_UPG_INI_TYPE_KEY_SLAVE_LEN       "slave_size"

#define HI_SEC_ALGID_SIGNATURE_MASK 0x00080000
#define PACK_CRC32_INIT_VALUE       (0xffffffff)

/* PKG magic number */
#define HI_UPG_MAGIC_NUM            (0x10325476)
#define HI_UPG_MAGIC_NUM_ONETRACK   (0x20547698)
/* kernel magic number */
#define HI_KERNEL_IMG_MAGIC_NUM     0x54781985

/* 支持的子文件个数 */
#define HI_MAX_LAYER_NUM            (16)
/* 升级镜像文件类型 */
#define HI_UPG_TYPE_IMAGE_FILE      0x00020000
/* 升级配置文件文件类型 */
#define HI_UPG_TYPE_CFG_FILE        0x00030000

#define HI_UPG_TYPE_IMAGE_FS        (HI_UPG_TYPE_IMAGE_FILE + 0X3)
#define HI_UPG_TYPE_IMAGE_KERNEL    (HI_UPG_TYPE_IMAGE_FILE + 0X2)
#define HI_UPG_TYPE_IMAGE_BOOT      (HI_UPG_TYPE_IMAGE_FILE + 0X1)
#define HI_UPG_TYPE_CFG_INI         (HI_UPG_TYPE_CFG_FILE + 1)
#define HI_UPG_TYPE_CFG_ERASE       (HI_UPG_TYPE_CFG_FILE + 2)

#define PACK_CRC_LEN                (4)
#define HI_UPG_STR_LEN              (64)
#define HI_UPG_DATE_LEN             (16)
#define HI_UPG_INT_LEN              (4)
#define HI_UPG_VER_LEN              (248)

#define HI_TAG_FLASH_MAX_INDEX      32
#define HI_CHIP_ID_LEN              8
#define HI_BOARD_ID_LEN             16

#define HI_TAG_BASIC_SIZE           61
#define HI_TAG_FLASH_SIZE           64

#define SYSTEM_TYPE                 1
#define MULTIUPG_TYPE               1

#define HI_SIGN_SHA256_SIZE         32
#define HI_SIGN_RSA_OUT_SIZE        384

/*
 * 打包签名信息
 */
typedef struct tagHI_UPG_SIGNINFO_ST
{
    hi_uchar8    uc_has_sign;    /*!< 是否签名 */
    hi_uchar8    uc_RSA_bits;    /*!< RSA位 */
    hi_uchar8    uc_hash_algo;   /*!< hash算法 */
    hi_uchar8    uc_reserved;    /*!< 保留 */
} HI_UPG_SIGNINFO_ST;

/*
 * 每个子文件的信息
 */
typedef struct tagHI_UPG_LAYER_ST
{
    hi_uchar8    auc_file_type[HI_UPG_INT_LEN];    /*!< 软件类型 */
    hi_uchar8    auc_file_offset[HI_UPG_INT_LEN];  /*!< 偏移地址 */
    hi_uchar8    auc_file_len[HI_UPG_INT_LEN];     /*!< 软件长度 */
    hi_uchar8    auc_soft_version[HI_UPG_STR_LEN]; /*!< 软件版本号 */
} HI_UPG_LAYER_ST;

/*
 * 打包文件头格式
 */
typedef struct tagHI_UPG_FILE_HADER_ST
{
    hi_uchar8            auc_magic_num[HI_UPG_INT_LEN];        /*!< 魔鬼数字 */
    hi_uchar8            auc_product_name[HI_UPG_STR_LEN];     /*!< 产品名称 */
    hi_uchar8            auc_soft_version[HI_UPG_STR_LEN];     /*!< 软件版本信息 */
    hi_uchar8            auc_vendor_id[HI_UPG_DATE_LEN];       /*!< 厂商信息 */
    hi_uchar8            auc_chip_version[HI_UPG_DATE_LEN];    /*!< 芯片版本信息 */
    hi_uint32            auc_test_flag[HI_UPG_DATE_LEN];       /*!< 特殊流程flag */
    HI_UPG_SIGNINFO_ST   st_sign_info;                         /*!< 签名信息 */
    hi_uchar8            auc_reserved[HI_UPG_INT_LEN];         /*!< 保留，其中第一个字节版本类型 0:squashfs 1:jffs2 */
    hi_uchar8            auc_pkg_num[HI_UPG_INT_LEN];          /*!< 子文件数 */
    HI_UPG_LAYER_ST      ast_layout[HI_MAX_LAYER_NUM];         /*!< 每个子文件头信息 */
    hi_uchar8            auc_pkg_total_length[HI_UPG_INT_LEN]; /*!< 升级包整包长度 */
    hi_uchar8            auc_head_crc[HI_UPG_INT_LEN];         /*!< CRC */
} HI_UPG_FILE_HADER_ST;

/*
 * 解析后的子文件结构体
 */
typedef struct tagHI_UPG_SUBFILE_ST
{
    hi_uint32                      ui_pkg_type;    /*!< 解析后的PkgType */
    hi_uint32                      ui_pkg_offset;  /*!< 解析后的PkgOffset */
    hi_uint32                      ui_pkg_len;     /*!< 解析后的PkgLen */
    hi_char8                       *pc_version;    /*!< 软件版本号 */
    hi_char8                       *pc_url;        /*!< 下载URL */
    hi_uchar8                      uc_need_update; /*!< 是否需要升级 0：需要；1：不需要 */
    hi_void                        *pv_arg;        /*!< 扩展指针 */
    struct tagHI_UPG_FILE_ST       *pst_parent;    /*!< 父结构指针 */
    struct tagHI_UPG_SUBFILE_ST    *pst_next;      /*!< 下一个子文件指针 */
} HI_UPG_SUBFILE_ST;

/* onetrack打包头 */
typedef struct
{
    hi_uchar8    auc_sub_file_type[HI_UPG_INT_LEN];
    hi_uchar8    auc_sub_file_offset[HI_UPG_INT_LEN];
    hi_uchar8    auc_sub_file_len[HI_UPG_INT_LEN];
    hi_uchar8    auc_sub_file_name[HI_UPG_STR_LEN];
    hi_uchar8    auc_sub_chip_version[HI_UPG_VER_LEN];
} HI_UPG_SUB_LAYER_ST;

typedef struct
{
    hi_uchar8             auc_sub_file_type[HI_UPG_INT_LEN];
    hi_uchar8             auc_reserved[HI_UPG_INT_LEN];
    hi_uchar8             auc_sub_pkg_num[HI_UPG_INT_LEN];
    HI_UPG_SUB_LAYER_ST   ast_sub_layout[HI_MAX_LAYER_NUM];
    hi_uchar8             auc_sub_pkg_len[HI_UPG_INT_LEN];
} HI_UPG_SUBFILE_HADER_ST;

/*
 * 解析后的多系统文件结构体
 */
typedef struct tagHI_UPG_FILE_ST
{
    hi_char8              *pc_version;       /*!< 软件版本号 */
    hi_char8              *pc_product_info;  /*!< 产品名称 */
    hi_char8              *pc_status_url;    /*!< 状态URL */
    hi_uint32             ui_unknown_format; /*!< 打包格式是否支持 */
    HI_UPG_SIGNINFO_ST    st_sign_info;
    hi_void               *pv_arg;           /*!< 扩展指针 */
    HI_UPG_SUBFILE_ST     *pst_sub_files;    /*!< 子文件列表 */
} HI_UPG_FILE_ST;

/*
 * 打在包尾的签名数据结构
 */
typedef struct tagHI_UPG_SIGNATURE_ST
{
    hi_uchar8    auc_not_before[HI_UPG_DATE_LEN]; /*!< not before utc yyyyMMddhhmmss */
    hi_uchar8    auc_not_after[HI_UPG_DATE_LEN];  /*!< not after utc yyyyMMddhhmmss */
    hi_uchar8    auc_issuer[HI_UPG_STR_LEN];      /*!< issuer */
    hi_uchar8    *puc_signature;                  /*!< 签名数据 */
} HI_UPG_SIGNATURE_ST;

/*
 * image flash address & len
 */
typedef struct tagHI_UPG_TAG_FLASH_PAIR_ST
{
    hi_uint32 ui_address;
    hi_uint32 ui_len;
} HI_UPG_TAG_FLASH_PAIR_ST;

/*
 * flash layout
 */
typedef struct tagHI_UPG_TAG_FlashLayout_ST
{
    HI_UPG_TAG_FLASH_PAIR_ST ast_flash_info[HI_TAG_FLASH_MAX_INDEX];
} HI_UPG_TAG_FlashLayout_ST;

/*
 *  basic info
 */
typedef struct tagHI_UPG_TAG_BASIC_ST
{
    hi_uint32           ui_magic_number;
    hi_uchar8           auc_chip_id[HI_CHIP_ID_LEN];
    hi_uchar8           auc_board_id[HI_BOARD_ID_LEN];
    hi_uchar8           auc_voice_board_id[HI_BOARD_ID_LEN];
    hi_uint32           ui_big_endian;
    HI_UPG_SIGNINFO_ST  st_signature;
    hi_uint32           ui_sign_len;
    hi_uint32           ui_system_type;
    hi_uint32           ui_fs_len;
    hi_uint32           ui_kernel_len;
} HI_UPG_TAG_BASIC_ST;

/*
 * image tag define
 */
typedef struct tagHI_UPG_Tag_ST
{
    union {
        HI_UPG_TAG_BASIC_ST st_basic_info;
        hi_uint32 aui_basic_info[HI_TAG_BASIC_SIZE];
    } basic;

    union {
        HI_UPG_TAG_FlashLayout_ST st_flash_layout_info;
        hi_uint32 aui_flash_info[HI_TAG_FLASH_SIZE];
    } flash_layout;

    hi_uchar8   auc_image_validation_fs_crc[PACK_CRC_LEN];        /* fs的crc校验值，HI_CRC_LEN = 4 */
    hi_uchar8   auc_image_validation_kernel_crc[PACK_CRC_LEN];    /* Kernel的crc校验值 */
    hi_uchar8   auc_head_crc[PACK_CRC_LEN];
} HI_UPG_Tag_ST,*PHI_UPG_Tag_ST;

typedef enum
{
    HI_ERR_UPG_INVALID_PARA            = 0x1a00000,
    HI_ERR_UPG_INVALID_URL,
    HI_ERR_UPG_ITEM_NOT_FOUND,
    HI_ERR_UPG_SUBFILE_NOT_FOUND,
    HI_ERR_UPG_PRO_NOT_SPT,
    HI_ERR_UPG_NOT_AVAILABLE,
    HI_ERR_UPG_CMD_TOO_LONG,
    HI_ERR_UPG_SYSTEM,
    HI_ERR_UPG_MEMORY,
    HI_ERR_UPG_FORMAT_ERROR,
    HI_ERR_UPG_FILE_NOT_FOUND,
    HI_ERR_UPG_FILE_TOO_SHORT,
    HI_ERR_UPG_FILE_READ,
    HI_ERR_UPG_INVALID_INIFILE,
    HI_ERR_UPG_INVALID_SIGNATURE,
    HI_ERR_UPG_INVALID_KEY,
    HI_ERR_UPG_ALG_NOT_SUPPORT,
    HI_ERR_UPG_HEAD,
    HI_ERR_UPG_CRC,
    HI_ERR_UPG_INVALID_PRODUCTCLASS,
    HI_ERR_UPG_DECODE,

    // Transport Error
    HI_ERR_UPG_TRANS_AUTH,
    HI_ERR_UPG_TRANS_FILE,
    HI_ERR_UPG_TRANS_SYSTEM,
    HI_ERR_UPG_TRANS_TIMEOUT,
    HI_ERR_UPG_TRANS_UNKNOWN,

    // Upg return code
    HI_ERR_UPG_SKIP_CUR_PROC
} HI_UPG_ERR_CODE_EN;

/* 主机序到网络序转换 */
#define HOST_INT_TO_NETWORK(x, buf) {hi_uint32 ui_temp; ui_temp = htonl(x);\
             memcpy((hi_void *)(buf), (hi_void *)(&ui_temp), sizeof(hi_uint32));}

int hi_tools_util_crc_checksum_calc(const hi_uchar8 *puc_src_buf, hi_uint32 ui_src_len,
                                    hi_uchar8 *puc_dst_buf, hi_uint32 ui_dst_len);
hi_uint32 hi_tools_util_get_file_to_buffer(const hi_char8 *pc_file_name, hi_uchar8 **ppuc_file_buf,
                                           hi_uint32 *pui_file_len);
int hi_tools_util_crc_checksum_loopcalc(const hi_uchar8 *puc_src_buf, hi_uint32 ui_src_len,
                                        hi_uchar8 *puc_dst_buf, hi_uint32 ui_dst_len);
hi_uint32 hi_tools_util_pkgfile_header_parase(const hi_uchar8 *puc_buf, hi_uint32 ui_buf_len,
                                              HI_UPG_FILE_ST **ppst_upg_file);

#endif    /* _HI_UPG_UTIL_H_ */
