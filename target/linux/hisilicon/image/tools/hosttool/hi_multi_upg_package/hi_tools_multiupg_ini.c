/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2020-2022. All rights reserved.
 * Description: multi_upg_ini
 * Author: hsan
 * Create: 2023-03
 * History: 2023-03
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include "hi_tools_util.h"

#define HI_POLYNOMIAL 0x04c11db7L
#define HI_BUF_SIZE (1024*1024)

typedef hi_uchar8 byte;

byte g_auc_buffer[1024*1024];
static hi_uint32 g_aul_crc32_table[256];

hi_uint32 hi_tools_get_image_name(hi_uchar8* puc_tmp, hi_char8* pc_path)
{
    hi_int32 i_len = strlen(pc_path);
    hi_char8 *pc_name = &pc_path[i_len - 1];
    while (i_len > 0)
    {
        if ('/' == *pc_name)
        {
            break;
        }
        pc_name-=1;
        i_len--;
    }
    if (i_len > 0)
    {
        sprintf((hi_char8 *)puc_tmp, "IMAGE_NAME=%s\n", pc_name + 1);
    }
    else
    {
        sprintf((hi_char8 *)puc_tmp, "IMAGE_NAME=%s\n", pc_path);
    }
    return 0;
}

/*****************************************************************************
  Function:        hi_tools_muti_reflect
  Description:     CRC计算
******************************************************************************/
static hi_uint32 hi_tools_muti_reflect(hi_uint32 ul_ref, hi_char8 ch)
{
    hi_uint32 ul_value = 0;
    hi_int32 i;

    for (i = 1; i < (ch + 1); i++)
    {
        if (ul_ref & 1)
        {
            ul_value |= 1 << (ch - i);
        }

        ul_ref >>= 1;
    }
    return ul_value;
}

/*****************************************************************************
  Function:        hi_tools_muti_gen_crctable
  Description:     生成CRC计算表
******************************************************************************/
hi_void hi_tools_muti_gen_crctable()
{
    // This is the official polynomial used by CRC-32
    // in PKZip, WinZip and Ethernet.
    hi_uint32 ul_poly_nomial = HI_POLYNOMIAL;
    hi_int32 i,j;

    // 256 values representing ASCII character codes.
    for (i = 0; i <= 0xFF; i++)
    {
        g_aul_crc32_table[i]=hi_tools_muti_reflect(i, 8) << 24;
        for (j = 0; j < 8; j++)
        {
            g_aul_crc32_table[i] = (g_aul_crc32_table[i] << 1) ^ (g_aul_crc32_table[i] & (1 << 31) ? ul_poly_nomial : 0);
        }

        g_aul_crc32_table[i] = hi_tools_muti_reflect(g_aul_crc32_table[i], 32);
    }
}

/*****************************************************************************
  Function:        hi_tools_muti_crc_init
  Description:     CRC table 初始化
******************************************************************************/
hi_void hi_tools_muti_crc_init()
{
    hi_tools_muti_gen_crctable();
    return;
}

/*****************************************************************************
  Function:        hi_tools_muti_crc_compute
  Description:     进行CRC计算
  Input:           csData: 待计算数据
                   len: 数据长度
******************************************************************************/
hi_uint32 hi_tools_muti_crc_compute(hi_uchar8 *puc_csData,hi_uint32 ul_len)
{
    hi_uint32 crc = 0xFFFFFFFF;

    // Save the text in the buffer.
    // Perform the algorithm on each character
    // in the string, using the lookup table values.
    while (ul_len--)
    {
        crc = (crc >> 8) ^ g_aul_crc32_table[(crc & 0xFF) ^ *puc_csData++];
    }

    // Exclusive OR the result with the beginning value.
    return crc^0xffffffff;
}

/*****************************************************************************
  Function:        hi_tools_muti_crc_cmp
  Description:     比较CRC校验和是否正确
  Input:           pszBuffer: 待计算校验和buffer;
                   ulBufLen: buffer长度;
                   ulCRC: 原有CRC值
  Return:          MUT_OK: 校验和相等;
                   TSP_D_ERR_MUT_CRC_CMP_NOK: 校验和不等
******************************************************************************/
hi_uint32 hi_tools_muti_crc_cmp(hi_char8* pc_Buffer, hi_uint32 ul_buf_len, hi_uint32 ul_crc)
{
    if (ul_crc == hi_tools_muti_crc_compute((hi_uchar8*)pc_Buffer, ul_buf_len))
    {
        return 0;
    }
    else
    {
        return 1;
    }
}

/*****************************************************************************
  Function:        hi_tools_muti_crc_compute_partial
  Description:     进行CRC计算(部分方式)
  Input:           csData: 待计算数据
                   len: 数据长度
                   crc: 原有crc值
******************************************************************************/
hi_uint32 hi_tools_muti_crc_compute_partial(hi_uchar8 *puc_csData,hi_uint32 ul_len,hi_uint32 ul_crc)
{
    register hi_uint32 ul_new_crc;

    ul_new_crc = ul_crc^0xffffffff;

    // Save the text in the buffer.
    // Perform the algorithm on each character
    // in the string, using the lookup table values.
    while (ul_len--)
        ul_new_crc = (ul_new_crc >> 8) ^ g_aul_crc32_table[(ul_new_crc & 0xFF) ^ *puc_csData++];
    // Exclusive OR the result with the beginning value.
    return ul_new_crc^0xffffffff;
}

hi_int32 main(hi_int32 argc, hi_char8 **argv)
{
    FILE *pf_stream_in = NULL, *pf_stream_out = NULL;
    struct stat st_stat_buf;
    hi_int32 i_count = 0, i_total_size = 0;
    hi_char8 ac_tmp_buf[256];
    hi_uint32 ul_input_crc = 0;

    if (argc != 3)
    {
        printf("Usage:\n");
        printf("createMultiUpgradeIni input-file input-file.ini\n");
        exit(1);
    }

    if (stat(argv[1], &st_stat_buf) || ((pf_stream_in = fopen(argv[1], "rb")) == NULL))
    {
        printf("failed on open input file: %s\n", argv[1]);
        exit(1);
    }

    if ((pf_stream_out = fopen(argv[2], "wb+")) == NULL)
    {
        printf("failed on open output file: %s\n", argv[2]);
        exit(1);
    }

    /*初始化CRC Table */
    hi_tools_muti_crc_init();
    /* 计算机输入文件argv[1]的CRC */
    while (!feof( pf_stream_in))
    {
        i_count = fread( g_auc_buffer, sizeof(byte), HI_BUF_SIZE, pf_stream_in);
        if (ferror( pf_stream_in))
        {
            perror( "createMultiUpgradeIni: Read error" );
            exit(1);
        }

        ul_input_crc = hi_tools_muti_crc_compute_partial(g_auc_buffer, i_count, ul_input_crc);
        /* Total up actual bytes read */
        i_total_size += i_count;
    }

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    strcpy(ac_tmp_buf, "# autogenerated by tools\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    strcpy(ac_tmp_buf, "# do NOT modify this file\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    hi_tools_get_image_name((hi_uchar8 *)ac_tmp_buf, argv[1]);
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "IMAGE_SIZE=%lu\n", st_stat_buf.st_size);
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "PACKAGE_ID=fnt-HGW\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "PRODUCT_ID=fnt-HGW\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "FIRMWARE_VERSION=0\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "PCB_VERSION=0\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "FIRMWARE_CRC_SUM=%u\n", ul_input_crc);
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "PARTITIONS=CFE,0x00000000-0x0000FFFF,uncover|kernelfs,0x00010000-0x003FFFFF,cover\n");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf, "INI_CRC_SUM=");
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    rewind(pf_stream_out);
    i_count = 0;
    i_total_size = 0;
    ul_input_crc = 0;

    /*计算ini文件的crc*/
    while (!feof(pf_stream_out))
    {
        i_count = fread( g_auc_buffer, sizeof(byte), HI_BUF_SIZE, pf_stream_out);

        if (ferror(pf_stream_out))
        {
            perror( "createMultiUpgradeIni: Read error" );
            exit(1);
        }
        ul_input_crc = hi_tools_muti_crc_compute_partial(g_auc_buffer, i_count, ul_input_crc);

        /* Total up actual bytes read */
        i_total_size += i_count;
    }

    memset(ac_tmp_buf, 0, sizeof(ac_tmp_buf));
    sprintf(ac_tmp_buf,"%u\n", ul_input_crc);
    fwrite((byte*)ac_tmp_buf, sizeof(byte), strlen(ac_tmp_buf), pf_stream_out);

    fclose(pf_stream_in);
    fclose(pf_stream_out);

    exit(0);
}
