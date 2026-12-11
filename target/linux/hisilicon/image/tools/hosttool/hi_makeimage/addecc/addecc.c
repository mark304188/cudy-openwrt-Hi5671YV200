/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: addecc
 * Author: hsan
 * Create: 2023-03
 * History: 2023-03
 */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <unistd.h>
#include <getopt.h>


#define HI_ADDECC_VERSION    "V600"

#define HI_MAX_PAGE_SIZE        16384
#define HI_MAX_OOB_SIZE         512
#define HI_MAX_CHECKSUM_LEN     16

#define HI_MAX_LFSR_BITS        2048

typedef int hi_int32;
typedef char hi_char8;
typedef unsigned char hi_uchar8;
typedef unsigned long hi_ulong32;
typedef unsigned int hi_uint32;
typedef void hi_void;

hi_int32 g_i_lfsr_len;
hi_char8 g_ac_lfsr_poly[HI_MAX_LFSR_BITS];
hi_char8 g_ac_lfsr_value[HI_MAX_LFSR_BITS];

const hi_char8* const g_pc_short_options = "hvi:o:b:p:s:";

static struct option g_ast_long_options[] =
{
    {"input",       1,        NULL,    'i'},
    {"output",      1,        NULL,    'o'},
    {"eccbit",      1,        NULL,    'b'},
    {"page",        1,        NULL,    'p'},
    {"help",        0,        NULL,    'h'},
    {"version",     0,        NULL,    'v'},
    {"oobsize",     1,        NULL,    's'},
    {NULL,          0,        NULL,    0  },
};

typedef enum hi_ecc_type
{
    HI_ECC_NONE_EN      = 0x00,
    HI_ECC_1BIT_EN      = 0x01,
    HI_ECC_4BYTE_EN     = 0x04,
    HI_ECC_8BYTE_EN     = 0x08,
    HI_ECC_24BIT_EN     = 0x18,
    HI_ECC_40BIT_EN     = 0x28,
    HI_ECC_INVALID
}HI_ECC_TYPE_EN;

typedef enum hi_page_type
{
    HI_PAGE_SIZE_512_EN     = 512,
    HI_PAGE_SIZE_2K_EN      = 2048,
    HI_PAGE_SIZE_4K_EN      = 4096,
    HI_PAGE_SIZE_8K_EN      = 8192,
    HI_PAGE_SIZE_16K_EN     = 16384,
    HI_PAGE_SIZE_INVALID
}HI_PAGE_SIZE_EN;

static hi_ulong32 hi_tools_ecc_checksum8(hi_uchar8 *puc_data, hi_ulong32 ul_size)
{
    hi_ulong32 i = 0;
    hi_ulong32 ul_accum = 0;

    for (i = 0; i < ul_size; i++)
    {
        ul_accum += puc_data[i];
    }

    return ul_accum;
}

//enc_data_last[24] 初始值 0xFFFFFF ;
// [  23    22    21     20   19    18   17    16   15    14  ]
//  P2048 P2048' P1024 P1024' P512 P512' P256 P256' P128 P128'
// [ 13  12   11  10   9   8    7  6  5   4  3   2  1   0 ]
//  P64 P64' P32 P32' P16 P16' P8 P8' P4 P4' P2 P2' P1 P1'
//addr 表示第几个字节

static hi_void hi_tools_ecc_inttolfsr(hi_char8 *pc_lfsr, hi_int32 i_value)
{
    hi_int32 i;

    for(i=0; i <= g_i_lfsr_len; i++)
    {
    if( i_value & (1 << i))
    {
        pc_lfsr[i] = 1;
    }
    else
    {
        pc_lfsr[i] = 0;
    }
  }
}

static hi_void hi_tools_ecc_strtolfsr(hi_char8 *pc_lfsr, hi_char8 *i_value)
{
    hi_uint32 i;
    hi_char8 c;

    size_t len = strlen(i_value);

    for(i = 0; i < len; i++)
    {
        c = *(i_value + len - 1 - i);
        if(c == '1')
        {
            pc_lfsr[i] = 1;
        }
        else
        {
            pc_lfsr[i] = 0;
        }
    }
}

static hi_void hi_tools_ecc_lfsr_init(hi_int32 i_len, hi_char8 *pc_poly, hi_int32 i_value)
{
    g_i_lfsr_len = i_len;

    memset(g_ac_lfsr_poly, 0x00, HI_MAX_LFSR_BITS);
    memset(g_ac_lfsr_value, 0x00, HI_MAX_LFSR_BITS);

    hi_tools_ecc_strtolfsr(g_ac_lfsr_poly, pc_poly);
    hi_tools_ecc_inttolfsr(g_ac_lfsr_value, i_value);
}

static hi_void hi_tools_ecc_parity_lfsr_shift(hi_int32 i_din)
{
    hi_char8 c_feedback;
    hi_int32 i;

    c_feedback = g_ac_lfsr_value[g_i_lfsr_len - 1] ^ i_din;

    for(i = g_i_lfsr_len - 1; i > 0; i--)
        g_ac_lfsr_value[i]=(c_feedback & g_ac_lfsr_poly[i]) ^ g_ac_lfsr_value[i-1];

    g_ac_lfsr_value[0] = (c_feedback & g_ac_lfsr_poly[0]);
}

static hi_void hi_tools_ecc_parity_get(hi_char8 *pc_parity)
{
    hi_int32 i;
    hi_uint32 ui_value;
    hi_int32 i_shift;

    i_shift = 0;
    ui_value = 0;
    for(i = g_i_lfsr_len - 1; i >= 0; i--)
    {
        ui_value |= g_ac_lfsr_value[i] << i_shift;
        i_shift++;
        if(i_shift == 8)
        {
            *pc_parity = ui_value;
            pc_parity++;
            i_shift = 0;
            ui_value = 0;
        }
    }
}

static hi_int32 hi_tools_ecc_parity_gen(hi_uchar8 *puc_data, hi_uint32 ui_bits,hi_uint32 ui_ecc_level,hi_uchar8 *puc_ecc_code)
{
    hi_uint32 i;
    hi_uchar8 c;

    switch(ui_ecc_level)
    {
        case 8:
            hi_tools_ecc_lfsr_init(14*8, "b1111111001111011100101111111111001010011100001000011110001110110010110011110001001110011110011010101110000101101", 0);
            break;
        case 16:
            hi_tools_ecc_lfsr_init(14*16, "b11001100001001000000110001110000010010101010001101001001000101001100001010100010100100010010000001011001010011110111111111010111111000111100001111010101100110000100010011101001111011011000100110101010100000110111011011001111", 0);
			break;
        case 24:
            hi_tools_ecc_lfsr_init(14*24, "b100011101001010011100000001001001000110110010000100111010010101101000101001001010111001011010001111011011101100111010000100110001111111001110011000011101000111010001101001001101100001011010010001010001001001110100011101000000100100001011011110100001010101101101110000010110100100110010010100110100011010101101011110101000011000011101111", 0);
            break;
        case 40:
            hi_tools_ecc_lfsr_init(14*40, "b11000000011111111000100110110001101000001101110001011101100101100110000110011111001100101101000001001001011001110101010011110110110111101001110101001111100100111111010100100111111011110001010011101111101100001111110101010011100110010001010110101000001011001100110110010010010101010010100010000000001100000100011101111101111011100011111100110011100010100101100111101100010111111010001000010000101011111110001011101111110111111010111011010010010001001101111100110001010011011010010100000111011000101011011100100100101000000000001010011100111011110010110111000001", 0);
            break;
        default:
            return -1;
    }


    for(i = 0; i < ui_bits; i++)
    {
        c = *(puc_data + (i >> 3));
        c = (c >> (i & 0x7)) & 0x1;

        hi_tools_ecc_parity_lfsr_shift(c);
    }

    hi_tools_ecc_parity_get((hi_char8 *)puc_ecc_code);

    return 0;
}

static hi_void hi_tools_ecc_data_gen(hi_uchar8 *puc_data, hi_uint32 ui_len)
{
    hi_uint32 i;

    for(i = 0; i < ui_len; i++)
    {
        puc_data[i] = ~puc_data[i];
    }
}

static hi_int32 hi_tools_ecc_4bit_gen(hi_uchar8 *puc_data, hi_uint32 ui_len, hi_uchar8 *ecc_code)
{
    hi_int32 i, i_ret;

    hi_tools_ecc_data_gen(puc_data, ui_len);
    i_ret = hi_tools_ecc_parity_gen(puc_data, ui_len*8, 8, ecc_code);

    for (i=0; i < 14; i++)
    {
        ecc_code[i] = ~ecc_code[i];
    }

    return i_ret;
}

static hi_int32 hi_tools_ecc_8bit_gen(hi_uchar8 *puc_data, hi_uint32 ui_len, hi_uchar8 *ecc_code)
{
    hi_int32 i, i_ret;

    hi_tools_ecc_data_gen(puc_data, ui_len);
    i_ret = hi_tools_ecc_parity_gen(puc_data, ui_len*8, 16, ecc_code);

    for (i=0; i < 28; i++)
    {
        ecc_code[i] = ~ecc_code[i];
    }

    return i_ret;
}

static hi_int32 hi_tools_ecc_24bit1k_gen(hi_uchar8 *puc_data, hi_uint32 ui_len, hi_uchar8 *ecc_code)
{
    hi_int32 i, i_ret;

    hi_tools_ecc_data_gen(puc_data, ui_len);
    i_ret = hi_tools_ecc_parity_gen(puc_data, ui_len*8, 24, ecc_code);

    for (i=0; i < 42; i++)
    {
        ecc_code[i] = ~ecc_code[i];
    }

    return i_ret;
}

static hi_int32 hi_tools_ecc_40bit1k_gen(hi_uchar8 *puc_data, hi_uint32 ui_len, hi_uchar8 *ecc_code)
{
    hi_int32 i, i_ret;

    hi_tools_ecc_data_gen(puc_data, ui_len);
    i_ret = hi_tools_ecc_parity_gen(puc_data, ui_len*8, 40, ecc_code);

    for (i=0; i < 70; i++)
    {
        ecc_code[i] = ~ecc_code[i];
    }

    return i_ret;
}

static hi_int32 hi_tools_ecc_page_gen(hi_uchar8 *puc_page_buf, HI_PAGE_SIZE_EN en_page_type, HI_ECC_TYPE_EN en_ecc_type, hi_int32 i_oob_size)
{
    hi_uchar8    auc_buf[HI_MAX_PAGE_SIZE + HI_MAX_OOB_SIZE];
    hi_uint32    i;
    hi_int32    i_page_size;

    i_page_size = en_page_type;

    if((en_ecc_type == HI_ECC_1BIT_EN) || (en_ecc_type == HI_ECC_4BYTE_EN))
    {
        hi_uchar8 ecc_buf[14];

        if(en_page_type == HI_PAGE_SIZE_2K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_4bit_gen(auc_buf, 1040, ecc_buf);
            memcpy(puc_page_buf + 1040, ecc_buf, 14);

            memcpy(puc_page_buf + 1040 + 14, auc_buf + 1040, 994);
            memcpy(puc_page_buf + 1040 + 14 + 994, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + 1040 + 14 + 994 + 2, auc_buf + 1040 + 994, 14);
            memcpy(puc_page_buf + 1040 + 14 + 994 + 2 + 14 + 14, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_4bit_gen(auc_buf + 1040, 1040, ecc_buf);
            memcpy(puc_page_buf + 1040 + 14 + 994 + 2 + 14, ecc_buf, 14);
        }
        else if(en_page_type == HI_PAGE_SIZE_4K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            for (i=0; i < 3; i++)
            {
                memcpy(puc_page_buf + (1032 + 14)*i, auc_buf + 1032*i, 1032);
                memset(ecc_buf, 0xFF, sizeof(ecc_buf));
                hi_tools_ecc_4bit_gen(auc_buf + 1032*i, 1032, ecc_buf);
                memcpy(puc_page_buf + (1032 + 14)*i + 1032, ecc_buf, 14);
            }

            memcpy(puc_page_buf + (1032 + 14)*3, auc_buf + 1032*3, 958);
            memcpy(puc_page_buf + (1032 + 14)*3 + 958, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + (1032 + 14)*3 + 958 + 2, auc_buf + 1032*3 + 958, 42);
            memcpy(puc_page_buf + (1032 + 14)*3 + 958 + 2 + 42 + 14, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_4bit_gen(auc_buf + 1032*3, 1032, ecc_buf);
            memcpy(puc_page_buf + (1032 + 14)*3 + 958 + 2 + 42, ecc_buf, 14);
        }
        else
        {
            printf("mod: ecc [%d] + pagesize [%d] not support!\n",en_ecc_type, en_page_type);
            return -1;
        }

    }
    else if(en_ecc_type == HI_ECC_8BYTE_EN)
    {
        hi_uchar8 ecc_buf[28];

        if(en_page_type == HI_PAGE_SIZE_2K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_8bit_gen(auc_buf, 1028, ecc_buf);
            memcpy(puc_page_buf + 1028, ecc_buf, 28);

            memcpy(puc_page_buf + 1028 + 28, auc_buf + 1028, 992);
            memcpy(puc_page_buf + 1028 + 28 + 992, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + 1028 + 28 + 992 + 2, auc_buf + 1028 + 992, 28);
            memcpy(puc_page_buf + 1028 + 28 + 992 + 2 + 28 + 28, auc_buf + i_page_size + 2, 6);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_8bit_gen(auc_buf + 1028, 1028, ecc_buf);
            memcpy(puc_page_buf + 1028 + 28 + 992 + 2 + 28, ecc_buf, 28);
        }

    }
    else if(en_ecc_type == HI_ECC_24BIT_EN)
    {
        hi_uchar8 ecc_buf[42];

        if(en_page_type == HI_PAGE_SIZE_2K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_24bit1k_gen(auc_buf, 1040, ecc_buf);
            memcpy(puc_page_buf + 1040, ecc_buf, 42);

            memcpy(puc_page_buf + 1040 + 42, auc_buf + 1040, 966);
            memcpy(puc_page_buf + 1040 + 42 + 966, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + 1040 + 42 + 966 + 2, auc_buf + 1040 + 966, 42);
            memcpy(puc_page_buf + 1040 + 42 + 966 + 2 + 42 + 42, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_24bit1k_gen(auc_buf + 1040, 1040, ecc_buf);
            memcpy(puc_page_buf + 1040 + 42 + 966 + 2 + 42, ecc_buf, 42);
        }
        else if(en_page_type == HI_PAGE_SIZE_4K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            for (i=0; i < 3; i++)
            {
                memcpy(puc_page_buf + (1032 + 42)*i, auc_buf + 1032*i, 1032);
                memset(ecc_buf, 0xFF, sizeof(ecc_buf));
                hi_tools_ecc_24bit1k_gen(auc_buf + 1032*i, 1032, ecc_buf);
                memcpy(puc_page_buf + (1032 + 42)*i + 1032, ecc_buf, 42);
            }

            memcpy(puc_page_buf + (1032 + 42)*3, auc_buf + 1032*3, 874);
            memcpy(puc_page_buf + (1032 + 42)*3 + 874, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + (1032 + 42)*3 + 874 + 2, auc_buf + 1032*3 + 874, 126);
            memcpy(puc_page_buf + (1032 + 42)*3 + 874 + 2 + 126 + 42, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_24bit1k_gen(auc_buf + 1032*3, 1032, ecc_buf);
            memcpy(puc_page_buf + (1032 + 42)*3 + 874 + 2 + 126, ecc_buf, 42);
        }
        else if(en_page_type == HI_PAGE_SIZE_8K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            for (i=0; i < 7; i++)
            {
                memcpy(puc_page_buf + (1028 + 42)*i, auc_buf + 1028*i, 1028);
                memset(ecc_buf, 0xFF, sizeof(ecc_buf));
                hi_tools_ecc_24bit1k_gen(auc_buf + 1028*i, 1028, ecc_buf);
                memcpy(puc_page_buf + (1028 + 42)*i + 1028, ecc_buf, 42);
            }

            memcpy(puc_page_buf + (1028 + 42)*7, auc_buf + 1028*7, 702);
            memcpy(puc_page_buf + (1028 + 42)*7 + 702, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + (1028 + 42)*7 + 702 + 2, auc_buf + 1028*7 + 702, 294);
            memcpy(puc_page_buf + (1028 + 42)*7 + 702 + 2 + 294 + 42, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_24bit1k_gen(auc_buf + 1028*7, 1028, ecc_buf);
            memcpy(puc_page_buf + (1028 + 42)*7 + 702 + 2 + 294, ecc_buf, 42);
        }
        else
        {
            printf("mod: ecc [%d] + pagesize [%d] not support!\n",en_ecc_type, en_page_type);
            return -1;
        }

    }
    else if(en_ecc_type == HI_ECC_40BIT_EN)
    {
        hi_uchar8 ecc_buf[70];

        if(en_page_type == HI_PAGE_SIZE_8K_EN)
        {
            memcpy(auc_buf, puc_page_buf, i_page_size + i_oob_size);

            for (i=0; i < 7; i++)
            {
                memcpy(puc_page_buf + (1028 + 70)*i, auc_buf + 1028*i, 1028);
                memset(ecc_buf, 0xFF, sizeof(ecc_buf));
                hi_tools_ecc_40bit1k_gen(auc_buf + 1028*i, 1028, ecc_buf);
                memcpy(puc_page_buf + (1028 + 70)*i + 1028, ecc_buf, 70);
            }

            memcpy(puc_page_buf + (1028 + 70)*7, auc_buf + 1028*7, 506);
            memcpy(puc_page_buf + (1028 + 70)*7 + 506, auc_buf + i_page_size, 2);
            memcpy(puc_page_buf + (1028 + 70)*7 + 506 + 2, auc_buf + 1028*7 + 506, 490);
            memcpy(puc_page_buf + (1028 + 70)*7 + 506 + 2 + 490 + 70, auc_buf + i_page_size + 2, 30);
            memset(ecc_buf, 0xFF, sizeof(ecc_buf));
            hi_tools_ecc_40bit1k_gen(auc_buf + 1028*7, 1028, ecc_buf);
            memcpy(puc_page_buf + (1028 + 70)*7 + 506 + 2 + 490, ecc_buf, 70);
        }
        else
        {
            printf("mod: ecc [%d] + pagesize [%d] not support!\n",en_ecc_type, en_page_type);
            return -1;
        }

    }
    else
    {
        printf("invalid ecc mod, only support 1 4 24 40bit mode\n");
        return -1;
    }

    return 0;
}

static hi_void hi_tools_ecc_version_print(hi_void)
{
    printf("tools version:\t%s\n",HI_ADDECC_VERSION);

    exit(0);
}

static hi_void hi_tools_ecc_usage(FILE* pf_stream, hi_int32 i_exit_code)
{
    fprintf (pf_stream,"Usage: options [-h -v -i -b -p -o]\n"
                    " -h --help\tdisplay help info.\n"
                    " -v --version\tdisplay tools version.\n"
                    " -i --input\tinput filename.\n"
                    " -o --output\toutput filename.\n"
                    " -b --eccbit\tnandflash ecc bit mod.\n"
                    " -p --page\tnandflasn page size.\n"
                    " -s --oobsize\tnandflasn oob size.\n");
    exit(i_exit_code);
}

hi_int32 main(hi_int32 argc, hi_char8 **argv)
{
    FILE        *pf_in        = NULL;
    FILE        *pf_out        = NULL;
    FILE        *pf_chenksum= NULL;
    hi_char8    *pc_file_in = NULL;
    hi_char8    *pc_file_out= NULL;
    hi_int32    i_next_opt    = -1;
    hi_int32    i_ecc_type    = -1;
    hi_int32    i_page_size = -1;
    hi_int32    i_oob_size    = -1;
    hi_int32    i_count        = 0;
    hi_int32    i_loop        = 0;
    hi_ulong32    ul_checksum = 0;

    hi_uchar8    ac_checksum[HI_MAX_CHECKSUM_LEN];
    hi_uchar8    ac_page_buf[HI_MAX_PAGE_SIZE+HI_MAX_OOB_SIZE];

    /* 参数处理 */
    while(1)
    {
        i_next_opt = getopt_long(argc, argv, g_pc_short_options, g_ast_long_options, NULL);

        if (-1 == i_next_opt)
        {
            break;
        }

        switch (i_next_opt)
        {
            case 'h':        /*-h or --help*/
                hi_tools_ecc_usage(stdout, 0);
                break;

            case 'v':        /*-v or --version*/
                hi_tools_ecc_version_print();
                break;

            case 'i':        /*-i or --input*/
                pc_file_in = optarg;
                break;

            case 'o':        /*-o or --output*/
                pc_file_out = optarg;
                break;

            case 'b':        /*-b or --eccbit*/
                i_ecc_type = atoi(optarg);
                break;

            case 'p':        /*-p or --pagesize*/
                i_page_size = atoi(optarg);
                break;

            case 's':        /*-s or --oobsize*/
                i_oob_size = atoi(optarg);
                break;

            default:
                hi_tools_ecc_usage(stderr, 1);
                break;
        }
    }

    /* 参数合法性判断 */
    if((-1 == i_ecc_type) || (-1 == i_page_size) || (NULL == pc_file_in) || (NULL == pc_file_out) || (-1 == i_oob_size))
    {
        hi_tools_ecc_usage(stderr, 1);
    }

    printf("oob size: %d\n", i_oob_size);

    if((pf_in = fopen(pc_file_in, "rb")) == NULL)
    {
        printf("failed on open input file: %s\n", pc_file_in);
        exit(1);
    }

    if((pf_out = fopen(pc_file_out, "wb+")) == NULL)
    {
        printf("failed on open output file: %s\n", pc_file_out);
        fclose(pf_in);
        exit(1);
    }

    while(!feof(pf_in))
    {
        memset(ac_page_buf, 0xFF, HI_MAX_PAGE_SIZE + HI_MAX_OOB_SIZE);

        i_count = fread( ac_page_buf, sizeof(hi_uchar8), i_page_size, pf_in);
        if (i_count <= 0)
        {
            break;
        }

        if (ferror(pf_in))
        {
            perror( "file read error" );
            fclose(pf_in);
            fclose(pf_out);
            exit(1);
        }

        if(hi_tools_ecc_page_gen(ac_page_buf,i_page_size, i_ecc_type, i_oob_size))
        {
            fclose(pf_in);
            fclose(pf_out);
            exit(1);
        }

        fwrite(ac_page_buf, 1, i_page_size+i_oob_size, pf_out);
        ul_checksum += hi_tools_ecc_checksum8(ac_page_buf, i_page_size+i_oob_size);
        i_loop++;

    }

    fclose(pf_in);
    fclose(pf_out);

    if ((pf_chenksum = fopen("ECC_checksum.txt", "wb")) == NULL)
    {
        printf("failed on open output file: %s\n", "ECC_checksum.txt");
        exit(1);
    }

    snprintf((hi_char8 *)ac_checksum, HI_MAX_CHECKSUM_LEN, "%x", (hi_uint32)ul_checksum);
    fputs((hi_char8 *)ac_checksum, pf_chenksum);
    fclose(pf_chenksum);

    exit(0);
}
