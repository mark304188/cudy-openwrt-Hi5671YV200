/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: upg_pkger
 * Author: hsan
 * Create: 2024-03
 * History: 2024-03
 */

#include "hi_tools_util.h"
#include <getopt.h>
#include <openssl/rsa.h>
#include <openssl/sha.h>
#include <openssl/pem.h>

typedef struct hi_pkg_file_list_st
{
    hi_uint32                  ui_file_type;
    hi_uint32                  ui_file_len;
    const hi_char8             *pc_file_name;
    const hi_char8             *pc_version;
    struct hi_pkg_file_list_st *pst_next;
} HI_PKG_FILE_LIST;

static HI_PKG_FILE_LIST *g_pst_file_list = NULL;

/******************************************************************************
  函数名称  : hi_tools_pkger_all_file_destroy
  功能描述  : 释放打包过程穿件的临时内存块
******************************************************************************/
hi_void hi_tools_pkger_all_file_destroy(hi_void)
{
    HI_PKG_FILE_LIST *pst_sub;
    HI_PKG_FILE_LIST *pst_next;

    pst_sub = g_pst_file_list;
    g_pst_file_list = NULL;

    while (pst_sub != NULL) {
        pst_next = pst_sub->pst_next;
        if (pst_sub->pc_file_name != NULL) {
            free((hi_void *)pst_sub->pc_file_name);
        }
        if (pst_sub->pc_version != NULL) {
            free((hi_void *)pst_sub->pc_version);
        }
        free((hi_void *)pst_sub);

        pst_sub = pst_next;
    }
}

/******************************************************************************
  函数名称  : hi_tools_pkger_subfile_add
  功能描述  : 打包子文件信息入链表
  输入参数  : 1. ui_file_type : 文件类型
              2. pc_version   : 文件版本
              3. pc_file_name : 文件路径/名称
******************************************************************************/
hi_uint32 hi_tools_pkger_subfile_add(hi_uint32 ui_file_type, const hi_char8	*pc_version, const hi_char8	*pc_file_name)
{
    hi_int32         i_file_len;
    FILE             *pf_src;
    HI_PKG_FILE_LIST **ppst_iter;
    HI_PKG_FILE_LIST *pst_new;
    printf("add file : %s %s\n", pc_version, pc_file_name);

    if ((pc_version == NULL) || (pc_file_name == NULL)) {
        return 1;
    }

    if (strlen(pc_version) >= HI_UPG_STR_LEN) {
        return 1;
    }

    // 获取文件长度
    pf_src = fopen(pc_file_name, "rb");
    if (pf_src == NULL) {
        return 1;
    }

    fseek(pf_src, 0, SEEK_END);
    i_file_len = ftell(pf_src);
    fclose(pf_src);
    if (i_file_len <= 0) {
        return 1;
    }
    printf("file len : %d\n", i_file_len);

    // 分配结构体
    pst_new = (HI_PKG_FILE_LIST *)malloc(sizeof(HI_PKG_FILE_LIST));
    if (pst_new == NULL) {
        return 1;
    }
    memset((hi_void *)pst_new, 0, sizeof(HI_PKG_FILE_LIST));

    // 拷贝输入值
    pst_new->pc_file_name = strdup(pc_file_name);
    if (pst_new->pc_file_name == NULL) {
        free((hi_void *)pst_new);
    }

    pst_new->pc_version = strdup(pc_version);

    if (pst_new->pc_version == NULL) {
        free((hi_void *)pst_new->pc_file_name);
        free((hi_void *)pst_new);
    }

    pst_new->ui_file_len  = (hi_uint32)i_file_len;
    pst_new->ui_file_type = ui_file_type;

    // 添加到队列末尾
    ppst_iter = &g_pst_file_list;

    while ((*ppst_iter) != NULL) {
        // 如果已经注册了相同的，则覆盖
        if (ui_file_type == (*ppst_iter)->ui_file_type) {
            pst_new->pst_next = (*ppst_iter)->pst_next;

            // 释放原来注册的相同的子文件
            free((hi_void *)((*ppst_iter)->pc_file_name));
            free((hi_void *)((*ppst_iter)->pc_version));
            free((hi_void *)(*ppst_iter));

            // 用新的子文件替换
            (*ppst_iter) = pst_new;
            return 0;
        }
        ppst_iter = &((*ppst_iter)->pst_next);
    }
    (*ppst_iter) = pst_new;

    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_pkger_header_generate
  功能描述  : 产生image头部信息
  输入参数  : 1. pc_product_name : 产品名称
              2. pc_version      : 版本信息
              3. pst_sign_info   : 数字签名信息
              4. puc_buf         : 临时存放image头的buffer
******************************************************************************/
static hi_void hi_tools_pkger_header_generate(const hi_char8 *pc_product_name, const hi_char8 *pc_version,
											  HI_UPG_SIGNINFO_ST *pst_sign_info, hi_uchar8 *puc_buf,
											  const hi_char8 *pc_vendor, const hi_char8 *pc_chip,
											  const hi_char8  *pc_test_flag, const hi_char8 *pc_file_system)
{
    hi_int32             ui_value;
    hi_int32             ui_package_length = 0;
    HI_PKG_FILE_LIST     *pst_add_file;
    HI_UPG_LAYER_ST      *pst_layer;
    HI_UPG_FILE_HADER_ST *pst_header;

    // 构造文件头
    memset((hi_void *)puc_buf, 0, sizeof(HI_UPG_FILE_HADER_ST));
    pst_header = (HI_UPG_FILE_HADER_ST *)puc_buf;

    // Magic Number
    if (strcmp((hi_char8  *)pst_header->auc_chip_version, "one_track") == 0) {
        ui_value = HI_UPG_MAGIC_NUM_ONETRACK;
    } else {
        ui_value = HI_UPG_MAGIC_NUM;
    }

    HOST_INT_TO_NETWORK(ui_value, pst_header->auc_magic_num);

    // ProductName
    memcpy((hi_void *)(pst_header->auc_product_name), pc_product_name, strlen(pc_product_name));

    // SoftwareVersion
    memcpy((hi_void *)(pst_header->auc_soft_version), pc_version, strlen(pc_version));

    // sign info
    memcpy((hi_void *)(&pst_header->st_sign_info), pst_sign_info, sizeof(HI_UPG_SIGNINFO_ST));

    // vendor
    memcpy((hi_void *)(pst_header->auc_vendor_id), pc_vendor, strlen(pc_vendor));

    // chip
    memcpy((hi_void *)(pst_header->auc_chip_version), pc_chip, strlen(pc_chip));

    // test_flag
    memcpy((hi_void *)(pst_header->auc_test_flag), pc_test_flag, strlen(pc_test_flag));

    // file system flag
    if (strcmp(pc_file_system, "") == 0) {
        pst_header->auc_reserved[0] = 0;
    } else if (strcmp(pc_file_system, "squashfs") == 0) {
        pst_header->auc_reserved[0] = 0;
    } else if (strcmp(pc_file_system, "jffs2") == 0) {
        pst_header->auc_reserved[0] = 1;
    }

    // Sub File Number
    ui_value = 0;
    pst_add_file = g_pst_file_list;

    while (pst_add_file != NULL) {
        ui_value++;
        pst_add_file = pst_add_file->pst_next;
    }

    HOST_INT_TO_NETWORK(ui_value, pst_header->auc_pkg_num);

    pst_layer = (HI_UPG_LAYER_ST *)pst_header->ast_layout;
    pst_add_file = g_pst_file_list;
    ui_value = sizeof(HI_UPG_FILE_HADER_ST);

    while (pst_add_file != NULL) {
        // FileType
        HOST_INT_TO_NETWORK(pst_add_file->ui_file_type, pst_layer->auc_file_type);

        // FileOffset
        HOST_INT_TO_NETWORK(ui_value, pst_layer->auc_file_offset);

        // Increase file offset
        ui_value += pst_add_file->ui_file_len;

        ui_package_length += pst_add_file->ui_file_len;

        // FileLen
        HOST_INT_TO_NETWORK(pst_add_file->ui_file_len, pst_layer->auc_file_len);

        // Version
        memcpy((hi_void *)(pst_layer->auc_soft_version),
           pst_add_file->pc_version, strlen(pst_add_file->pc_version));

        // Loop to the next layer
        pst_add_file = pst_add_file->pst_next;
        pst_layer += 1;
    }

    // package total length
    ui_package_length += sizeof(HI_UPG_FILE_HADER_ST);
    if (pst_sign_info->uc_has_sign == 1) {
        ui_package_length += HI_SIGN_RSA_OUT_SIZE;
    } else {
        ui_package_length += 4;
    }
    HOST_INT_TO_NETWORK(ui_package_length, pst_header->auc_pkg_total_length);

    // Calc CRC
    hi_tools_util_crc_checksum_calc(puc_buf, (sizeof(HI_UPG_FILE_HADER_ST) - HI_UPG_INT_LEN), (hi_uchar8 *)(&ui_value), sizeof(ui_value));

    // Fill CRC
    HOST_INT_TO_NETWORK(ui_value, pst_header->auc_head_crc);
}

/******************************************************************************
  函数名称  : hi_tools_pkger_sha256
  功能描述  : 分块计算SHA256摘要
  输入参数  : 1. pc_plaintx 明文
              2. ui_len 明文长度
              3. pc_sha256 输出摘要
******************************************************************************/
static hi_int32 hi_tools_pkger_sha256(const hi_char8 *pc_plaintx, const hi_uint32 ui_len, const hi_uchar8 *pc_sha256)
{
    hi_uchar8 *pc_block_hash = NULL, *pc_data = NULL, *pc_hash = NULL;
    hi_uchar8 auc_hash[HI_SIGN_SHA256_SIZE] = {0};
    hi_uint32 ui_block = 0, ui_res = 0, ui_block_size = 0;

    ui_block_size = 1024 * 1024;
    ui_block = ui_len / ui_block_size;
    ui_block++;
    ui_res = ui_len % ui_block_size;

    pc_block_hash = (hi_uchar8*)malloc(HI_SIGN_SHA256_SIZE*ui_block);
    if (pc_block_hash == NULL) {
        return -1;
    }

    pc_data = (hi_uchar8*)pc_plaintx;
    pc_hash = pc_block_hash;
    while (ui_block != 0) {
        ui_block--;
        if (ui_block != 0) {
            SHA256(pc_data, ui_block_size, auc_hash);
        } else {
            SHA256(pc_data, ui_res, auc_hash);
        }

        memcpy(pc_hash, auc_hash, HI_SIGN_SHA256_SIZE);
        pc_data += ui_block_size;
        pc_hash += HI_SIGN_SHA256_SIZE;
    }

    ui_block = ui_len/ui_block_size;
    ui_block++;
    SHA256(pc_block_hash, HI_SIGN_SHA256_SIZE*ui_block, (hi_uchar8 *)pc_sha256);

    free(pc_block_hash);
    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_pkger_rsa_sign
  功能描述  : 计算签名信息
  输入参数  : 1. pc_plaintx 摘要
              2. ui_len 摘要长度
              3. pc_sign_file_name 签名密钥文件
              4. pc_rsa 签名结果
              5. rsa_len 签名结果长度
******************************************************************************/
hi_int32 hi_tools_pkger_rsa_sign(const hi_char8 *pc_plaintx, const hi_uint32  ui_len, const hi_char8 *pc_sign_file_name, const hi_uchar8 *pc_rsa)
{
    hi_uchar8 auc_hash[HI_SIGN_SHA256_SIZE] = {0};
    BIO *BIO_prv = NULL;
    RSA *RSA_prv = NULL;

    if (pc_sign_file_name == NULL || pc_plaintx == NULL) {
        return HI_ERR_UPG_NOT_AVAILABLE;
    }

    if(hi_tools_pkger_sha256(pc_plaintx, ui_len, auc_hash)) {
        return HI_ERR_UPG_SYSTEM;
    }

    BIO_prv = BIO_new_file(pc_sign_file_name, "r");

    if(BIO_prv == NULL) {
        return HI_ERR_UPG_INVALID_KEY;
    }

    PEM_read_bio_RSAPrivateKey(BIO_prv, &RSA_prv, NULL, NULL);
    if (RSA_prv == NULL) {
        BIO_free(BIO_prv);
        return HI_ERR_UPG_INVALID_KEY;
    }

    if (RSA_private_encrypt(HI_SIGN_SHA256_SIZE, auc_hash, (hi_uchar8 *)pc_rsa, RSA_prv, RSA_PKCS1_PADDING) <= 0) {
        BIO_free(BIO_prv);
        RSA_free(RSA_prv);
        return HI_ERR_UPG_INVALID_SIGNATURE;
    }

    BIO_free(BIO_prv);
    RSA_free(RSA_prv);
    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_pkger_pkgfile_generate
  功能描述  : 产生image头临时文件
  输入参数  : 1. pc_product_name : 产品名称
              2. pc_version      : 版本信息
              3. pst_sign_info   : 数字签名信息
              4. pc_file_name    : 临时文件名称
******************************************************************************/
hi_uint32 hi_tools_pkger_pkgfile_generate(const hi_char8 *pc_product_name, const hi_char8 *pc_version, HI_UPG_SIGNINFO_ST *pst_sign_info,
										  const hi_char8 *pc_sign_file_name, const hi_char8 *pc_file_name, const hi_char8 *pc_vendor,
										  const hi_char8 *pc_chip, const hi_char8 *pc_test_flag, const hi_char8 *pc_file_system, const hi_uint32 ui_align)
{
    hi_int32         i_file_len;
    FILE             *pf_dst;
    FILE             *pf_dst_temp;
    hi_uchar8        *puc_sub_file;
    HI_PKG_FILE_LIST *pst_add_file;
    hi_uchar8        auc_file_header[sizeof(HI_UPG_FILE_HADER_ST)];
    hi_uchar8        auc_rsa[HI_SIGN_RSA_OUT_SIZE] = {0};
    hi_uint32        ui_package_crc = 0;
    hi_uchar8        *pac_file_crc_buffer = NULL;
    hi_int32         i_result;
    hi_uchar8        *puc_pad = 0;
    hi_uint32        ui_pad_len = 0;

    // 判断输入参数的有效性
    if ((pc_file_name == NULL) || (pc_product_name == NULL) || (pc_version == NULL) || (pst_sign_info == NULL)) {
        return 1;
    }

    if ((strlen(pc_product_name) >= HI_UPG_STR_LEN) || (strlen(pc_version) >= HI_UPG_STR_LEN)) {
        return 1;
    }

    // 打开目的文件,只写打开或建立一个二进制文件 只允许写数据
    pf_dst = fopen(pc_file_name, "wb");
    if (pf_dst == NULL) {
        return 1;
    }

    // 产生文件头 auc_file_header
    hi_tools_pkger_header_generate(pc_product_name, pc_version, pst_sign_info, auc_file_header, pc_vendor, pc_chip, pc_test_flag, pc_file_system);

    // 写文件头
    fwrite((hi_void *)auc_file_header, sizeof(HI_UPG_FILE_HADER_ST), 1, pf_dst);

    // 拼装每一个文件
    pst_add_file = g_pst_file_list;
    while (pst_add_file != NULL) {
        // 读取文件
        if (hi_tools_util_get_file_to_buffer(pst_add_file->pc_file_name, &puc_sub_file, (hi_uint32 *)(&i_file_len)) != 0) {
            fclose(pf_dst);
            return 1;
        }
        // 写子文件
        fwrite((hi_void *)puc_sub_file, i_file_len, 1, pf_dst);
        // 释放内容
        free((hi_void *)puc_sub_file);
        pst_add_file = pst_add_file->pst_next;
    }
    fclose(pf_dst);

    pf_dst_temp = fopen(pc_file_name, "ab+"); // 读写打开一个二进制文件 允许读或在文件末追加数据
    if (pf_dst_temp == NULL) {
        return 1;
    }

    //添加整包校验 Get file length
    fseek(pf_dst_temp, 0, SEEK_END);
    i_file_len = ftell(pf_dst_temp);
    if (i_file_len <= 0) {
        fclose(pf_dst_temp);
        return HI_ERR_UPG_FILE_TOO_SHORT;
    }

    // Malloc output memory
    pac_file_crc_buffer = (hi_uchar8 *)malloc((hi_uint32)i_file_len);
    if (pac_file_crc_buffer == NULL) {
        fclose(pf_dst_temp);
        return HI_ERR_UPG_MEMORY;
    }

    fseek(pf_dst_temp, 0, SEEK_SET); // 文件开头

    // Read data from file to buffer
    fread(pac_file_crc_buffer, 1, i_file_len, pf_dst_temp);
    fseek(pf_dst_temp, 0, SEEK_END);

    if (pst_sign_info->uc_has_sign == 1) {
        i_result = hi_tools_pkger_rsa_sign((hi_char8 *)pac_file_crc_buffer, i_file_len, pc_sign_file_name, auc_rsa);
        if (i_result != 0) {
            fprintf(stderr, "Add signature info failed!ret = %d\n", i_result);
            fclose(pf_dst_temp);
            free(pac_file_crc_buffer);
            return HI_ERR_UPG_INVALID_SIGNATURE;
        }
        fwrite(auc_rsa, HI_SIGN_RSA_OUT_SIZE, 1, pf_dst_temp);
    } else {
        hi_tools_util_crc_checksum_loopcalc(pac_file_crc_buffer, i_file_len, (hi_uchar8 *)(&ui_package_crc), sizeof(ui_package_crc));
        fwrite(&ui_package_crc, sizeof(ui_package_crc), 1, pf_dst_temp);
    }

    if((ui_align) && (0x80000 != (0xfffff & (i_file_len += sizeof(ui_package_crc))))) {
        // 镜像文件补齐到长度为整数MB+512KB字节
        ui_pad_len = ((0x80000 & i_file_len) ? 0x100000 : 0x80000) - (0x7ffff & i_file_len);
        puc_pad = (hi_uchar8*)malloc(ui_pad_len);
        memset(puc_pad, 0, ui_pad_len);
        fseek(pf_dst_temp, 0, SEEK_END);
        fwrite(puc_pad, ui_pad_len, 1, pf_dst_temp);
    }

    free(pac_file_crc_buffer);
    fclose(pf_dst_temp);
    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_pkger_write_buffer_to_file
  功能描述  : 将内存buffer内容写入输出文件
  输入参数  : 1. pc_buff     : 临时buffer
              2. ui_len      : 写入长度
              3. pc_out_file : 写入文件名
******************************************************************************/
static hi_void hi_tools_pkger_write_buffer_to_file(hi_uchar8 *pc_buff, hi_uint32 ui_len, hi_char8 *pc_out_file)
{
    FILE *pf_file = NULL;
    if (pc_buff == NULL || pc_out_file == NULL) {
        return;
    }

    pf_file = fopen(pc_out_file, "wb");
    if (pf_file == NULL) {
        return ;
    }

    fwrite(pc_buff, 1, ui_len, pf_file);
    fclose(pf_file);
}

/******************************************************************************
  函数名称  : hi_tools_pkger_file_unpack
  功能描述  : image包分解处理
  输入参数  : 1. pc_input_file_name : 输入的image文件名称
              2. pc_output_dir      : 文件输出根目录
******************************************************************************/
hi_int32 hi_tools_pkger_file_unpack(hi_char8* pc_input_file_name, hi_char8* pc_output_dir)
{
    FILE *pf_file = NULL;
    hi_uchar8 *pc_buff = NULL;
    hi_uint32 ui_len = 0;
    hi_uint32 ui_rtn;
    hi_char8 auc_sub_file_name[128] = {0};
    hi_char8 auc_imginfo_file[128] = {0};
    HI_UPG_FILE_ST *pst_upg_file = NULL;
    HI_UPG_SUBFILE_ST *pst_sub_file = NULL;

    ui_rtn = hi_tools_util_get_file_to_buffer(pc_input_file_name, &pc_buff, &ui_len);
    if (ui_rtn != 0) {
        printf("hi_pkg_unpack_file %x\n", ui_rtn);
        return -1;
    }

    ui_rtn = hi_tools_util_pkgfile_header_parase(pc_buff, ui_len, &pst_upg_file);
    if (ui_rtn != 0) {
        printf("hi_pkg_unpack_file %x\n", ui_rtn);
        free(pc_buff);
        return -2;
    }

    snprintf(auc_imginfo_file, sizeof(auc_imginfo_file), "%simageinfo.txt", pc_output_dir);
    pf_file = fopen(auc_imginfo_file, "wb");
    if (pf_file == NULL) {
        free(pc_buff);
        free(pst_upg_file);
        return -3;
    }
    fprintf(pf_file, "Version\t\t\t\t: %s\n", pst_upg_file->pc_version);
    fprintf(pf_file, "Product Class\t\t: %s \n", pst_upg_file->pc_product_info);

    // 处理子文件升级
    pst_sub_file = pst_upg_file->pst_sub_files;
    while (pst_sub_file != NULL) {
        fprintf(pf_file, "Sub File type %x version %s offset 0x%x len 0x%x \n",
                pst_sub_file->ui_pkg_type, pst_sub_file->pc_version,
                pst_sub_file->ui_pkg_offset, pst_sub_file->ui_pkg_len);

        snprintf(auc_sub_file_name, sizeof(auc_sub_file_name), "%s/%x.bin", pc_output_dir, pst_sub_file->ui_pkg_type);
        hi_tools_pkger_write_buffer_to_file(pc_buff + pst_sub_file->ui_pkg_offset, pst_sub_file->ui_pkg_len, auc_sub_file_name);

        pst_sub_file = pst_sub_file->pst_next;
    }

    fclose(pf_file);
    free(pc_buff);
    free(pst_upg_file);
    return 0;
}

hi_int32 main(hi_int32 argc, hi_char8 *argv[])
{
    hi_int32     i_opt;
    hi_char8    *pc_product_name = NULL;
    hi_char8    *pc_version = NULL;
    hi_char8    *pc_dst_file_name = NULL;
    hi_char8    *pc_input_file_name = NULL;
    hi_char8    *pc_dir = NULL;
	hi_char8    *pc_vendor = NULL;
	hi_char8    *pc_chip = NULL;
	hi_char8    *pc_test_flag = NULL;
    hi_char8    *pc_file_system = NULL;
    hi_char8    *pc_sign_file_name = NULL;
    hi_uint32    ui_mode = 0; /* 0 pack ,1 unpack */
    hi_uint32    ui_file_type;
    hi_uint32    ui_align = 0;
    HI_UPG_SIGNINFO_ST st_sign_info;

    memset(&st_sign_info, 0, sizeof(HI_UPG_SIGNINFO_ST));

    static struct option long_options[] = {
        {"pkgfile",     required_argument,       0, 't'},
        {"outputfile",  required_argument,       0, 'o'},
        {"inputfile",   required_argument,       0, 'i'},
        {"product",     required_argument,       0, 'p'},
        {"version",     required_argument,       0, 'v'},
        {"sign",        no_argument,             0, 's'},
        {"key file",    required_argument,       0, 'k'},
        {"RSA bits",    required_argument,       0, 'r'},
        {"hash algo",   required_argument,       0, 'h'},
        {"unpack",      no_argument,             0, 'u'},
        {"dir",         required_argument,       0, 'd'},
        {"vendor",      required_argument,       0, 'f'},
        {"chip",        required_argument,       0, 'c'},
        {"test",        required_argument,       0, 'z'},
        {"file system", required_argument,       0, 'y'},
        {"align",       required_argument,       0, 'a'},
    };

    while (1) {
        hi_int32 i_option_index = 0;
        i_opt = getopt_long(argc, argv, "sk:t:o:p:v:r:h:i:u:d:f:c:z:y:a", long_options, &i_option_index);
        if (-1 == i_opt) {
            break;
        }

        switch (i_opt) {
            case 'u':
                ui_mode = 1;
                break;
            case 's':
                st_sign_info.uc_has_sign = 1;
                break;
            case 'k':
                pc_sign_file_name = optarg;
                break;

            case 'o':
                pc_dst_file_name = optarg;
                break;

            case 'i':
                pc_input_file_name = optarg;
                break;

            case 'd':
                pc_dir = optarg;
                break;

            case 'v':
                pc_version = optarg;
                break;

            case 'f':
                pc_vendor = optarg;
                break;

            case 'c':
                pc_chip = optarg;
                break;

            case 'z':
                pc_test_flag = optarg;
                break;

            case 'y':
                pc_file_system = optarg;
                break;

            case 'p':
                pc_product_name = optarg;
                break;

            case 'r':
                st_sign_info.uc_RSA_bits = atoi(optarg)/64;
                break;

            case 'h':
                st_sign_info.uc_hash_algo = (strtoul(optarg, NULL, 16) & (~HI_SEC_ALGID_SIGNATURE_MASK));
                break;

            case 't':
                ui_file_type = strtol(optarg, NULL, 16);
                if (hi_tools_pkger_subfile_add(ui_file_type, argv[optind], argv[optind + 1]) != 0) {
                    fprintf(stderr, "Add file %x %s with version %s failed!\n", ui_file_type, argv[optind+1], argv[optind]);
                    hi_tools_pkger_all_file_destroy();
                    return 1;
                }
                printf("package file %s\n", argv[optind+1]);

                break;

            case 'a':
                ui_align = 1;
                break;
        }
    }

    if (ui_mode == 1) {
        return hi_tools_pkger_file_unpack(pc_input_file_name, pc_dir);
    }

    if (hi_tools_pkger_pkgfile_generate(pc_product_name, pc_version, &st_sign_info, pc_sign_file_name, pc_dst_file_name, pc_vendor, pc_chip, pc_test_flag, pc_file_system, ui_align) != 0) {
        fprintf(stderr, "Generating file %s failed!\n", pc_dst_file_name);
        hi_tools_pkger_all_file_destroy();

        return 1;
    }

    hi_tools_pkger_all_file_destroy();

    printf("pc_file_name %s pc_file_system %s pc_product_name %s pc_version %s\n", pc_dst_file_name, pc_file_system, pc_product_name, pc_version);

    return 0;
}
