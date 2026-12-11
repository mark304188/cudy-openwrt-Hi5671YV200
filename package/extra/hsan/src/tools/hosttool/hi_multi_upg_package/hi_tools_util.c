/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2020-2022. All rights reserved.
 * Description: upg_pkg_util
 * Author: hsan
 * Create: 2023-01
 * History: 2023-01
 */

#include "hi_tools_util.h"

/*
 *  从src地址获取一个INT值，并由网络序改为主机序
 */
#define HI_GET_HOST_INT(src, dst) {memcpy((hi_void *)(&(dst)), (hi_void *)(src), sizeof(hi_uint32)); \
                               (dst) = ntohl(dst);}

/*
 * 打包过程中的CRC算法
 */
static hi_uint32 g_aui_crc32_table[256] =
{
    0x00000000, 0x77073096, 0xEE0E612C, 0x990951BA,
    0x076DC419, 0x706AF48F, 0xE963A535, 0x9E6495A3,
    0x0EDB8832, 0x79DCB8A4, 0xE0D5E91E, 0x97D2D988,
    0x09B64C2B, 0x7EB17CBD, 0xE7B82D07, 0x90BF1D91,
    0x1DB71064, 0x6AB020F2, 0xF3B97148, 0x84BE41DE,
    0x1ADAD47D, 0x6DDDE4EB, 0xF4D4B551, 0x83D385C7,
    0x136C9856, 0x646BA8C0, 0xFD62F97A, 0x8A65C9EC,
    0x14015C4F, 0x63066CD9, 0xFA0F3D63, 0x8D080DF5,
    0x3B6E20C8, 0x4C69105E, 0xD56041E4, 0xA2677172,
    0x3C03E4D1, 0x4B04D447, 0xD20D85FD, 0xA50AB56B,
    0x35B5A8FA, 0x42B2986C, 0xDBBBC9D6, 0xACBCF940,
    0x32D86CE3, 0x45DF5C75, 0xDCD60DCF, 0xABD13D59,
    0x26D930AC, 0x51DE003A, 0xC8D75180, 0xBFD06116,
    0x21B4F4B5, 0x56B3C423, 0xCFBA9599, 0xB8BDA50F,
    0x2802B89E, 0x5F058808, 0xC60CD9B2, 0xB10BE924,
    0x2F6F7C87, 0x58684C11, 0xC1611DAB, 0xB6662D3D,

    0x76DC4190, 0x01DB7106, 0x98D220BC, 0xEFD5102A,
    0x71B18589, 0x06B6B51F, 0x9FBFE4A5, 0xE8B8D433,
    0x7807C9A2, 0x0F00F934, 0x9609A88E, 0xE10E9818,
    0x7F6A0DBB, 0x086D3D2D, 0x91646C97, 0xE6635C01,
    0x6B6B51F4, 0x1C6C6162, 0x856530D8, 0xF262004E,
    0x6C0695ED, 0x1B01A57B, 0x8208F4C1, 0xF50FC457,
    0x65B0D9C6, 0x12B7E950, 0x8BBEB8EA, 0xFCB9887C,
    0x62DD1DDF, 0x15DA2D49, 0x8CD37CF3, 0xFBD44C65,
    0x4DB26158, 0x3AB551CE, 0xA3BC0074, 0xD4BB30E2,
    0x4ADFA541, 0x3DD895D7, 0xA4D1C46D, 0xD3D6F4FB,
    0x4369E96A, 0x346ED9FC, 0xAD678846, 0xDA60B8D0,
    0x44042D73, 0x33031DE5, 0xAA0A4C5F, 0xDD0D7CC9,
    0x5005713C, 0x270241AA, 0xBE0B1010, 0xC90C2086,
    0x5768B525, 0x206F85B3, 0xB966D409, 0xCE61E49F,
    0x5EDEF90E, 0x29D9C998, 0xB0D09822, 0xC7D7A8B4,
    0x59B33D17, 0x2EB40D81, 0xB7BD5C3B, 0xC0BA6CAD,

    0xEDB88320, 0x9ABFB3B6, 0x03B6E20C, 0x74B1D29A,
    0xEAD54739, 0x9DD277AF, 0x04DB2615, 0x73DC1683,
    0xE3630B12, 0x94643B84, 0x0D6D6A3E, 0x7A6A5AA8,
    0xE40ECF0B, 0x9309FF9D, 0x0A00AE27, 0x7D079EB1,
    0xF00F9344, 0x8708A3D2, 0x1E01F268, 0x6906C2FE,
    0xF762575D, 0x806567CB, 0x196C3671, 0x6E6B06E7,
    0xFED41B76, 0x89D32BE0, 0x10DA7A5A, 0x67DD4ACC,
    0xF9B9DF6F, 0x8EBEEFF9, 0x17B7BE43, 0x60B08ED5,
    0xD6D6A3E8, 0xA1D1937E, 0x38D8C2C4, 0x4FDFF252,
    0xD1BB67F1, 0xA6BC5767, 0x3FB506DD, 0x48B2364B,
    0xD80D2BDA, 0xAF0A1B4C, 0x36034AF6, 0x41047A60,
    0xDF60EFC3, 0xA867DF55, 0x316E8EEF, 0x4669BE79,
    0xCB61B38C, 0xBC66831A, 0x256FD2A0, 0x5268E236,
    0xCC0C7795, 0xBB0B4703, 0x220216B9, 0x5505262F,
    0xC5BA3BBE, 0xB2BD0B28, 0x2BB45A92, 0x5CB36A04,
    0xC2D7FFA7, 0xB5D0CF31, 0x2CD99E8B, 0x5BDEAE1D,

    0x9B64C2B0, 0xEC63F226, 0x756AA39C, 0x026D930A,
    0x9C0906A9, 0xEB0E363F, 0x72076785, 0x05005713,
    0x95BF4A82, 0xE2B87A14, 0x7BB12BAE, 0x0CB61B38,
    0x92D28E9B, 0xE5D5BE0D, 0x7CDCEFB7, 0x0BDBDF21,
    0x86D3D2D4, 0xF1D4E242, 0x68DDB3F8, 0x1FDA836E,
    0x81BE16CD, 0xF6B9265B, 0x6FB077E1, 0x18B74777,
    0x88085AE6, 0xFF0F6A70, 0x66063BCA, 0x11010B5C,
    0x8F659EFF, 0xF862AE69, 0x616BFFD3, 0x166CCF45,
    0xA00AE278, 0xD70DD2EE, 0x4E048354, 0x3903B3C2,
    0xA7672661, 0xD06016F7, 0x4969474D, 0x3E6E77DB,
    0xAED16A4A, 0xD9D65ADC, 0x40DF0B66, 0x37D83BF0,
    0xA9BCAE53, 0xDEBB9EC5, 0x47B2CF7F, 0x30B5FFE9,
    0xBDBDF21C, 0xCABAC28A, 0x53B39330, 0x24B4A3A6,
    0xBAD03605, 0xCDD70693, 0x54DE5729, 0x23D967BF,
    0xB3667A2E, 0xC4614AB8, 0x5D681B02, 0x2A6F2B94,
    0xB40BBE37, 0xC30C8EA1, 0x5A05DF1B, 0x2D02EF8D,
};
/* 计算校验和，本版本用CRC32算法，如果扩展，可使用MD5或HMAC */
/******************************************************************************
  函数名称  : hi_tools_util_crc_checksum_calc
  功能描述  : 计算校验和
  输入参数  : 1. puc_src_buf  :   原始缓冲区的首地址
              2. ui_src_len   :   原始缓冲区的长度
              3. puc_dst_buf  :   存放CRC计算结果的缓冲区
              4. ui_dst_len   :   存放CRC计算结果的缓冲区长度
  输出参数  : 无
  返 回 值  : 无
******************************************************************************/
int hi_tools_util_crc_checksum_calc(const hi_uchar8    *puc_src_buf,
                                                hi_uint32        ui_src_len,
                                                hi_uchar8        *puc_dst_buf,
                                                hi_uint32        ui_dst_len)
{
    hi_uint32 ui_crc;

    if ((NULL == puc_src_buf) || (0 == ui_src_len) ||
        (NULL == puc_dst_buf) || (ui_dst_len < PACK_CRC_LEN))
    {
        return HI_ERR_UPG_INVALID_PARA;
    }

    // Init buffer values
    memset((hi_void *)puc_dst_buf, 0, ui_dst_len);

    // Calc crc
    ui_crc = PACK_CRC32_INIT_VALUE;
    while (ui_src_len-- > 0)
    {
        ui_crc = (ui_crc >> 8) ^ g_aui_crc32_table[(ui_crc ^ *puc_src_buf++) & 0xff];
    }
    // Copy crc
    memcpy((hi_void *)puc_dst_buf, (hi_void *)(&ui_crc), PACK_CRC_LEN);

    return 0;
}

int hi_tools_util_crc_checksum_loopcalc(const hi_uchar8    *puc_src_buf,
                                                hi_uint32        ui_src_len,
                                                hi_uchar8        *puc_dst_buf,
                                                hi_uint32        ui_dst_len)
{
    hi_uint32 ui_crc;
	hi_uint32 ui_crc_base;

    if ((NULL == puc_src_buf) || (0 == ui_src_len) ||
        (NULL == puc_dst_buf) || (ui_dst_len < PACK_CRC_LEN))
    {
        return HI_ERR_UPG_INVALID_PARA;
    }

    // Init buffer values
    memset((hi_void *)puc_dst_buf, 0, ui_dst_len);

    // Calc crc
    memcpy((hi_void *)&ui_crc_base, (hi_void *)puc_dst_buf, PACK_CRC_LEN);

    ui_crc = ui_crc_base ^ PACK_CRC32_INIT_VALUE;

    while (ui_src_len-- > 0)
    {
        ui_crc = (ui_crc >> 8) ^ g_aui_crc32_table[(ui_crc ^ *puc_src_buf++) & 0xff];
    }
    // Copy crc
    ui_crc = ui_crc ^ PACK_CRC32_INIT_VALUE;
    memcpy((hi_void *)puc_dst_buf, (hi_void *)(&ui_crc), PACK_CRC_LEN);

    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_util_get_file_to_buffer
  功能描述  : 读取一个文件到缓冲区中
  输入参数  : 1. pc_file_name     : 待读取的文件名
              2. ppuc_file_buf    : 存放文件中数据的缓冲区指针
              3. pui_file_len     : 存放文件长度的指针
  输出参数  : 无
  返 回 值  : 无
******************************************************************************/
hi_uint32 hi_tools_util_get_file_to_buffer(const hi_char8    *pc_file_name,
                                                    hi_uchar8    **ppuc_file_buf,
                                                    hi_uint32    *pui_file_len)
{
    FILE        *pf_src;
    hi_int32    i_file_len;
    hi_int32    i_read_len;

    if ((NULL == pc_file_name) || (NULL == ppuc_file_buf) || (NULL == pui_file_len))
    {
        return HI_ERR_UPG_INVALID_PARA;
    }

    // Init output value
    (*ppuc_file_buf) = NULL;
    (*pui_file_len)  = 0;

    // Open File
    pf_src = fopen(pc_file_name, "rb");
    if (NULL == pf_src)
    {
        return HI_ERR_UPG_FILE_NOT_FOUND;
    }

    // Get file length
    fseek(pf_src, 0, SEEK_END);
    i_file_len = ftell(pf_src);
    if (i_file_len <= 0)
    {
        fclose(pf_src);
        return HI_ERR_UPG_FILE_TOO_SHORT;
    }

    // Malloc output memory
    (*ppuc_file_buf) = (hi_uchar8 *)malloc((hi_uint32)i_file_len + 1);
    if (NULL == (*ppuc_file_buf))
    {
        fclose(pf_src);
        return HI_ERR_UPG_MEMORY;
    }

    fseek(pf_src, 0, SEEK_SET);

    // Read data from file to buffer
    i_read_len = (int)fread((*ppuc_file_buf), 1, (hi_uint32)i_file_len, pf_src);
    fclose(pf_src);
    if (i_read_len <= 0)
    {
        free((hi_void *)(*ppuc_file_buf));
        (*ppuc_file_buf) = NULL;
        return HI_ERR_UPG_FILE_READ;
    }
    (*pui_file_len) = (hi_uint32)i_read_len;
    (*ppuc_file_buf)[i_read_len] = '\0';    // Append null

    return 0;
}

/******************************************************************************
  函数名称  : hi_tools_util_pkg_header_verify
  功能描述  : 校验打包的文件头
  输入参数  : 1. puc_buf    : 待解析度文件内容缓冲区
              2. ui_buf_len    : 待解析度文件内容缓冲区长度
  输出参数  : 无
  返 回 值  : 无
******************************************************************************/
hi_uint32 hi_tools_util_pkg_header_verify(
                                const hi_uchar8  *puc_buf,
                                hi_uint32         ui_buf_len)
{
    hi_uint32             ui_src_crc = 0;
    hi_uint32             ui_new_crc;
    HI_UPG_FILE_HADER_ST   *pst_header;

    // 检查输入参数
    if ((NULL == puc_buf) || (ui_buf_len < sizeof(HI_UPG_FILE_HADER_ST)))
    {
        return HI_ERR_UPG_INVALID_PARA;
    }

    //lint -save -e826
    pst_header = (HI_UPG_FILE_HADER_ST *)puc_buf;
    //lint restore

    // Compare magic number
    HI_GET_HOST_INT(pst_header->auc_magic_num, ui_src_crc);
    if (ui_src_crc != HI_UPG_MAGIC_NUM)
    {
        return HI_ERR_UPG_MEMORY;
    }

    // Recalc CRC
    HI_GET_HOST_INT(pst_header->auc_head_crc, ui_src_crc);
    if (0 != hi_tools_util_crc_checksum_calc(puc_buf,
                        (sizeof(HI_UPG_FILE_HADER_ST) - sizeof(hi_uint32)),
                        (hi_uchar8 *)&ui_new_crc, sizeof(hi_uint32)))
    {
        return HI_ERR_UPG_CRC;
    }

    // Compare CRC
    if (ui_src_crc != ui_new_crc)
    {
        return HI_ERR_UPG_CRC;
    }

    //lint restore

    return 0;

}

/******************************************************************************
  函数名称  : hi_tools_util_upgfile_destroy
  功能描述  : 销毁多系统结构体
  输入参数  : 1. pst_upg_file :   待销毁的多系统结构体
  输出参数  : 无
  返 回 值  : 无
******************************************************************************/
hi_void hi_tools_util_upgfile_destroy(HI_UPG_FILE_ST *pst_upg_file)
{
    HI_UPG_SUBFILE_ST *pst_sub_file;
    HI_UPG_SUBFILE_ST *pst_next;

    if (NULL == pst_upg_file)
    {
        return;
    }

    if (NULL != pst_upg_file->pc_product_info)
    {
        free((hi_void *)pst_upg_file->pc_product_info);
    }
    if (NULL != pst_upg_file->pc_version)
    {
        free((hi_void *)pst_upg_file->pc_version);
    }
    if (NULL != pst_upg_file->pc_status_url)
    {
        free((hi_void *)pst_upg_file->pc_status_url);
    }

    pst_sub_file = pst_upg_file->pst_sub_files;
    while (NULL != pst_sub_file)
    {
        pst_next = pst_sub_file->pst_next;
        if (NULL != pst_sub_file->pc_version)
        {
            free((hi_void *)pst_sub_file->pc_version);
        }
        free((hi_void *)pst_sub_file);
        pst_sub_file = pst_next;
    }

    free((hi_void *)pst_upg_file);
}

/******************************************************************************
  函数名称  : hi_tools_util_pkgfile_header_parase
  功能描述  : 解析打包的文件头
  输入参数  : 1. puc_buf         :   待解析度文件内容缓冲区
              2. ui_buf_len       :   待解析度文件内容缓冲区长度
              3. ppst_upg_file    :   解析后的多系统文件结构体
  输出参数  : 无
  返 回 值  : 无
******************************************************************************/
//lint -save -e429 -e826
hi_uint32 hi_tools_util_pkgfile_header_parase(const hi_uchar8    *puc_buf,
                                              hi_uint32        ui_buf_len,
                                              HI_UPG_FILE_ST    **ppst_upg_file)
{
    hi_uint32    ui_new_crc;
    hi_uint32    ui_rtn = 0;
    hi_uchar8    auc_tmp_buf[HI_UPG_STR_LEN];
    HI_UPG_FILE_ST         *pst_new;
    HI_UPG_SUBFILE_ST      *pst_sub_file;
    HI_UPG_SUBFILE_ST      *pst_prev;
    HI_UPG_FILE_HADER_ST   *pst_header;
    HI_UPG_LAYER_ST        *pst_sub_layer;

    // 检查输入参数
    if ((NULL == puc_buf) || (NULL == ppst_upg_file) ||
        (ui_buf_len < sizeof(HI_UPG_FILE_HADER_ST)))
    {
        return HI_ERR_UPG_INVALID_PARA;
    }

    // 检查包头
    ui_rtn = hi_tools_util_pkg_header_verify(puc_buf, ui_buf_len);
    if (0 != ui_rtn)
    {
        return ui_rtn;
    }

    (*ppst_upg_file) = NULL;
    pst_header = (HI_UPG_FILE_HADER_ST *)puc_buf;

    // Malloc file structure
    pst_new = (HI_UPG_FILE_ST *)malloc(sizeof(HI_UPG_FILE_ST));
    if (NULL == pst_new)
    {
        return HI_ERR_UPG_MEMORY;
    }
    memset((hi_void *)pst_new, 0, sizeof(HI_UPG_FILE_ST));

    // Get Version
    memcpy((hi_void *)auc_tmp_buf, pst_header->auc_soft_version, sizeof(auc_tmp_buf));
    auc_tmp_buf[sizeof(auc_tmp_buf) - 1] = '\0';
    pst_new->pc_version   = strdup((char *)auc_tmp_buf);

    // Get ProductInfo
    memcpy((hi_void *)auc_tmp_buf, pst_header->auc_product_name, sizeof(auc_tmp_buf));
    auc_tmp_buf[sizeof(auc_tmp_buf) - 1] = '\0';
    pst_new->pc_product_info = strdup((char *)auc_tmp_buf);

    // Get Subfile Num
    HI_GET_HOST_INT(pst_header->auc_pkg_num, ui_new_crc);
    if (ui_new_crc > HI_MAX_LAYER_NUM)
    {
        hi_tools_util_upgfile_destroy(pst_new);
        return HI_ERR_UPG_HEAD;
    }

    // signature info
    memcpy(&pst_new->st_sign_info, &pst_header->st_sign_info, sizeof(HI_UPG_SIGNINFO_ST));

    // Parse all subfiles
    pst_prev = NULL;
    pst_sub_layer = pst_header->ast_layout;
    while (ui_new_crc > 0)
    {
        // Alloc buffer
        pst_sub_file = (HI_UPG_SUBFILE_ST *)malloc(sizeof(HI_UPG_SUBFILE_ST));
        if (NULL == pst_sub_file)
        {
            hi_tools_util_upgfile_destroy(pst_new);

            return HI_ERR_UPG_MEMORY;
        }

        memset((hi_void *)pst_sub_file, 0, sizeof(HI_UPG_SUBFILE_ST));

        // Get SubFile Type
        HI_GET_HOST_INT(pst_sub_layer->auc_file_type, pst_sub_file->ui_pkg_type);

        // Get SubFile Length
        HI_GET_HOST_INT(pst_sub_layer->auc_file_len, pst_sub_file->ui_pkg_len);

        // Get Address
        HI_GET_HOST_INT(pst_sub_layer->auc_file_offset, pst_sub_file->ui_pkg_offset);

        // Get Version
        memcpy((hi_void *)auc_tmp_buf, pst_sub_layer->auc_soft_version, sizeof(auc_tmp_buf));
        auc_tmp_buf[sizeof(auc_tmp_buf) - 1] = '\0';
        pst_sub_file->pc_version   = strdup((char *)auc_tmp_buf);

        // Add to the list
        if (NULL == pst_prev)
        {
            pst_new->pst_sub_files = pst_sub_file;
        }
        else
        {
            pst_prev->pst_next = pst_sub_file;
        }
        pst_prev = pst_sub_file;
        pst_sub_file->pst_parent = pst_new;

        ui_new_crc -= 1;
        pst_sub_layer += 1;
    }

    (*ppst_upg_file) = pst_new;
    return 0;
}

