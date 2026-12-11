/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description: page_erverse
 * Author: hsan
 * Create: 2023-03
 * History: 2023-03
 */

#include "hi_stdio.h"

#define hi_uint32 unsigned int
#define hi_int32 int
#define hi_uchar8 unsigned char
#define hi_char8 char
#define hi_void void
#define HI_NULL NULL

#define HI_REVERSE_BYTE_NUM	32
#define HI_DATA_BUF_NUM 40

const hi_char8* const g_pc_short_options = "hv:f:e:p:s:b:";

static struct option g_ast_long_options[] =
{
    {"file",        1,        NULL,    'f'},
    {"eccbit",      1,        NULL,    'e'},
    {"page",        1,        NULL,    'p'},
    {"help",        0,        NULL,    'h'},
    {"version",     1,        NULL,    'v'},
    {"oobsize",     1,        NULL,    's'},
    {"block",       1,        NULL,    'b'},
    {NULL,          0,        NULL,    0  },
};

typedef enum
{
	ECC_RESERVE_VERSION_v1 = 1,
	ECC_RESERVE_VERSION_v2 = 2,
	ECC_RESERVE_VERSION_MAX
}ECC_RESERVE_VERSION;

typedef enum
{
	HI_NAND_2KPAGE_8BIT_PAGE0_REVERSE_V1_OFFSET = 0,
	HI_NAND_2KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET = 32,
	HI_NAND_4KPAGE_8BIT_PAGE0_REVERSE_V1_OFFSET  = 64,
	HI_NAND_4KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET = 96,
	HI_NAND_2KPAGE_16BIT_PAGE0_REVERSE_V1_OFFSET = 128,
	HI_NAND_4KPAGE_16BIT_PAGE0_REVERSE_V1_OFFSET = 160,
	HI_NAND_8KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET = 192,
	HI_NAND_8KPAGE_40BIT_PAGE0_REVERSE_V1_OFFSET = 224,
	HI_NAND_16KPAGE_40BIT_PAGE0_REVERSE_V1_OFFSET = 256,
	HI_NAND_16KPAGE_64BIT_PAGE0_REVERSE_V1_OFFSET = 288,
	HI_NAND_8KPAGE_64BIT_PAGE0_REVERSE_V1_OFFSET = 320,
}HI_NAND_PAGE0_REVERSE_OFFSET_EN_V1;

typedef enum
{
	HI_NAND_2KPAGE_8BIT_PAGE0_REVERSE_V2_OFFSET = 0,
	HI_NAND_2KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET = 32,
	HI_NAND_4KPAGE_8BIT_PAGE0_REVERSE_V2_OFFSET  = 64,
	HI_NAND_4KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET = 96,
	HI_NAND_8KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET = 128,
	HI_NAND_8KPAGE_40BIT_PAGE0_REVERSE_V2_OFFSET = 160,
	HI_NAND_16KPAGE_40BIT_PAGE0_REVERSE_V2_OFFSET = 192,
	HI_NAND_16KPAGE_64BIT_PAGE0_REVERSE_V2_OFFSET = 224,
	HI_NAND_8KPAGE_64BIT_PAGE0_REVERSE_V2_OFFSET = 256,
	HI_NAND_2KPAGE_16BIT_PAGE0_REVERSE_V2_OFFSET = 288,
	HI_NAND_4KPAGE_16BIT_PAGE0_REVERSE_V2_OFFSET = 320,
	HI_NAND_2KPAGE_28BIT_PAGE0_REVERSE_V2_OFFSET = 352,
	HI_NAND_4KPAGE_28BIT_PAGE0_REVERSE_V2_OFFSET = 384,
}HI_NAND_PAGE0_REVERSE_OFFSET_EN_V2;

typedef enum
{
	HI_NAND_64BLOCK_PAGE1_REVERSE_OFFSET = 0,
	HI_NAND_128BLOCK_PAGE1_REVERSE_OFFSET = 32,
	HI_NAND_256BLOCK_PAGE1_REVERSE_OFFSET = 64,
	HI_NAND_512BLOCK_PAGE1_REVERSE_OFFSET = 96,
}HI_NAND_PAGE1_REVERSE_OFFSET_EN;

typedef enum
{
	HI_NAND_PAGE_SIZE_2K_E = 2048,
	HI_NAND_PAGE_SIZE_4K_E = 4096,
	HI_NAND_PAGE_SIZE_8K_E = 8192,
	HI_NAND_PAGE_SIZE_16K_E = 16384,
}HI_NAND_PAGE_SIZE_EN;

typedef enum
{
    HI_NAND_ECC_0BIT_E        = 0x0,
    HI_NAND_ECC_1BIT_E        = 0x1,
    HI_NAND_ECC_4BIT_E        = 0x4,
    HI_NAND_ECC_8BIT_E        = 0x8,
    HI_NAND_ECC_16BIT_E       = 0x10,
    HI_NAND_ECC_24BIT_E       = 0x18,
    HI_NAND_ECC_40BIT_E       = 0x28,
    HI_NAND_ECC_64BIT_E       = 0x40,
}HI_ECC_TYPE_EN;

typedef enum
{
    HI_NAND_BLOCK_SIZE_64_E  = 64,    /* 64 page */
    HI_NAND_BLOCK_SIZE_128_E = 128,    /* 128 page */
    HI_NAND_BLOCK_SIZE_256_E = 256,    /* 256 page */
    HI_NAND_BLOCK_SIZE_512_E = 512,    /* 512 page */
}HI_NAND_BLOCK_SIZE_EN;


hi_int32 hi_reverse_page_byte(FILE **pst_file,hi_uint32 ui_offset)
{
    hi_uchar8 uc_reverse_data[HI_DATA_BUF_NUM]   = {0};
	hi_uchar8 uc_tmp_buf[HI_DATA_BUF_NUM] = {0};
	hi_int32  i_length;
	hi_int32  i_num;

	fseek(*pst_file, ui_offset, SEEK_SET);

	i_length = fread(uc_reverse_data,sizeof(hi_uchar8),HI_REVERSE_BYTE_NUM,*pst_file);
	if(i_length != HI_REVERSE_BYTE_NUM)
	{
		printf("Error: File read failed! \n");
        return -1;
	}

	memcpy(uc_tmp_buf,uc_reverse_data,HI_REVERSE_BYTE_NUM);

	for(i_num = 0;i_num < HI_REVERSE_BYTE_NUM;i_num++)
	{
		uc_reverse_data[i_num] = ~uc_tmp_buf[i_num];
	}

    fseek(*pst_file, ui_offset, SEEK_SET);

	i_length = fwrite(uc_reverse_data,sizeof(hi_uchar8),HI_REVERSE_BYTE_NUM,*pst_file);
	if(i_length != HI_REVERSE_BYTE_NUM)
	{
		printf("Error: File write failed! \n");
        return -1;
	}

	return 0;
}


hi_int32 hi_2kpage_8bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
    FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_2KPAGE_8BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_2KPAGE_8BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_2K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_2kpage_16bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
    FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_2KPAGE_16BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_2KPAGE_16BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_2K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_2kpage_24bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
    FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_2KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_2KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_2K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_4kpage_8bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_4KPAGE_8BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_4KPAGE_8BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_4K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_4kpage_16bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_4KPAGE_16BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_4KPAGE_16BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_4K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_4kpage_24bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_4KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_4KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_4K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_8kpage_24bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_8KPAGE_24BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_8KPAGE_24BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_8K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_8kpage_40bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_8KPAGE_40BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_8KPAGE_40BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_8K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_8kpage_64bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_8KPAGE_64BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_8KPAGE_64BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_8K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_16kpage_40bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_16KPAGE_40BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_16KPAGE_40BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_16K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

hi_int32 hi_16kpage_64bit_reverse(hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	FILE      *pst_file  = HI_NULL;
	hi_uint32 ui_oob_size = 0;
	hi_uint32 ui_page0_offset = 0;
	hi_uint32 ui_page1_offset = 0;
	hi_int32  i_ret;

	ui_oob_size = i_oob_size;
	(i_reverse_version == ECC_RESERVE_VERSION_v1) ? (ui_page0_offset = HI_NAND_16KPAGE_64BIT_PAGE0_REVERSE_V1_OFFSET)
		: (ui_page0_offset = HI_NAND_16KPAGE_64BIT_PAGE0_REVERSE_V2_OFFSET);
	ui_page1_offset = en_page1_offset;

    pst_file  = fopen(f_op, "rb+");

    if (HI_NULL == pst_file )
    {
        printf("Error: File[%s] open failed! \n", f_op);
        return -1;
    }

    i_ret = hi_reverse_page_byte(&pst_file,ui_page0_offset);

	i_ret = hi_reverse_page_byte(&pst_file,HI_NAND_PAGE_SIZE_16K_E + ui_oob_size + ui_page1_offset);

	fclose(pst_file);

	return i_ret;
}

static hi_uint32 hi_16kpage_reverse_select(hi_int32 i_ecc_type,hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_ECC_TYPE_EN en_ecc_type;

	hi_int32 i_ret = 0;

	en_ecc_type = i_ecc_type;

	printf("value is %d\n",en_ecc_type);

	switch(en_ecc_type)
	{
       case HI_NAND_ECC_40BIT_E:
			i_ret = hi_16kpage_40bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_64BIT_E:
			i_ret = hi_16kpage_64bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_8kpage_reverse_select(hi_int32 i_ecc_type,hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_ECC_TYPE_EN en_ecc_type;

	hi_int32 i_ret = 0;

	en_ecc_type = i_ecc_type;

	printf("value is %d\n",en_ecc_type);

	switch(en_ecc_type)
	{
       case HI_NAND_ECC_24BIT_E:
			i_ret = hi_8kpage_24bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_40BIT_E:
			i_ret = hi_8kpage_40bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_64BIT_E:
			i_ret = hi_8kpage_64bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_4kpage_reverse_select(hi_int32 i_ecc_type,hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_ECC_TYPE_EN en_ecc_type;

	hi_int32 i_ret = 0;

	en_ecc_type = i_ecc_type;

	printf("value is %d\n",en_ecc_type);

	switch(en_ecc_type)
	{
	   case HI_NAND_ECC_1BIT_E:
       case HI_NAND_ECC_4BIT_E:
       case HI_NAND_ECC_8BIT_E:
			i_ret = hi_4kpage_8bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_16BIT_E:
			i_ret = hi_4kpage_16bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_24BIT_E:
			i_ret = hi_4kpage_24bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_2kpage_reverse_select(hi_int32 i_ecc_type,hi_int32 i_oob_size,HI_NAND_PAGE1_REVERSE_OFFSET_EN en_page1_offset,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_ECC_TYPE_EN en_ecc_type;

	hi_int32 i_ret = 0;

	en_ecc_type = i_ecc_type;

	printf("value is %d\n",en_ecc_type);

	switch(en_ecc_type)
	{
	   case HI_NAND_ECC_1BIT_E:
       case HI_NAND_ECC_4BIT_E:
       case HI_NAND_ECC_8BIT_E:
			i_ret = hi_2kpage_8bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_16BIT_E:
			i_ret = hi_2kpage_16bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   case HI_NAND_ECC_24BIT_E:
			i_ret = hi_2kpage_24bit_reverse(i_oob_size,en_page1_offset,f_op,i_reverse_version);
			break;
	   default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_512block_size_reverse(hi_int32 i_page_size,hi_int32 i_ecc_type,hi_int32 i_oob_size,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_NAND_PAGE_SIZE_EN en_nand_page_size;

	hi_int32 i_ret = 0;

	en_nand_page_size = i_page_size;

	switch( en_nand_page_size )
	{
		case HI_NAND_PAGE_SIZE_2K_E:
			i_ret = hi_2kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_512BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_4K_E:
			i_ret = hi_4kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_512BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_8K_E:
			i_ret = hi_8kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_512BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_16K_E:
			i_ret = hi_16kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_512BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_256block_size_reverse(hi_int32 i_page_size,hi_int32 i_ecc_type,hi_int32 i_oob_size,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_NAND_PAGE_SIZE_EN en_nand_page_size;

	hi_int32 i_ret = 0;

	en_nand_page_size = i_page_size;

	switch( en_nand_page_size )
	{
		case HI_NAND_PAGE_SIZE_2K_E:
			i_ret = hi_2kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_256BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_4K_E:
			i_ret = hi_4kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_256BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_8K_E:
			i_ret = hi_8kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_256BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_16K_E:
			i_ret = hi_16kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_256BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_128block_size_reverse(hi_int32 i_page_size,hi_int32 i_ecc_type,hi_int32 i_oob_size,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_NAND_PAGE_SIZE_EN en_nand_page_size;

	hi_int32 i_ret = 0;

	en_nand_page_size = i_page_size;

	switch( en_nand_page_size )
	{
		case HI_NAND_PAGE_SIZE_2K_E:
			i_ret = hi_2kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_128BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_4K_E:
			i_ret = hi_4kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_128BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_8K_E:
			i_ret = hi_8kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_128BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_16K_E:
			i_ret = hi_16kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_128BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_64block_size_reverse(hi_int32 i_page_size,hi_int32 i_ecc_type,hi_int32 i_oob_size,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_NAND_PAGE_SIZE_EN en_nand_page_size;

	hi_int32 i_ret = 0;

	en_nand_page_size = i_page_size;

	switch( en_nand_page_size )
	{
		case HI_NAND_PAGE_SIZE_2K_E:
			i_ret = hi_2kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_64BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_4K_E:
			i_ret = hi_4kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_64BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_8K_E:
			i_ret = hi_8kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_64BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		case HI_NAND_PAGE_SIZE_16K_E:
			i_ret = hi_16kpage_reverse_select(i_ecc_type,i_oob_size,HI_NAND_64BLOCK_PAGE1_REVERSE_OFFSET,f_op,i_reverse_version);
			break;
		default:
			break;
	}

    return i_ret;
}

static hi_uint32 hi_tools_select_block_size(hi_int32 i_block_size, hi_int32 i_page_size,hi_int32 i_ecc_type,hi_int32 i_oob_size,hi_char8 *f_op,hi_uint32 i_reverse_version)
{
	HI_NAND_BLOCK_SIZE_EN en_nand_block_size;
	hi_int32 i_ret = 0;
	en_nand_block_size = i_block_size;

	printf("i_reverse_version %x\n", i_reverse_version);
	switch (en_nand_block_size)
	{
		case HI_NAND_BLOCK_SIZE_64_E:
			i_ret = hi_64block_size_reverse(i_page_size,i_ecc_type,i_oob_size,f_op,i_reverse_version);
			break;
		case HI_NAND_BLOCK_SIZE_128_E:
			i_ret = hi_128block_size_reverse(i_page_size,i_ecc_type,i_oob_size,f_op,i_reverse_version);
			break;
        case HI_NAND_BLOCK_SIZE_256_E:
			i_ret = hi_256block_size_reverse(i_page_size,i_ecc_type,i_oob_size,f_op,i_reverse_version);
			break;
        case HI_NAND_BLOCK_SIZE_512_E:
			i_ret = hi_512block_size_reverse(i_page_size,i_ecc_type,i_oob_size,f_op,i_reverse_version);
			break;
		default:
			break;
	}
	return i_ret;
}

hi_void hi_tools_page_reverse_usage(FILE* pf_stream, hi_int32 i_exit_code)
{
    fprintf (pf_stream,"Usage: options [-h -v -i -b -p -o]\n"
                    " -h --help\tdisplay help info.\n"
                    " -v --version\tecc_reverse version.\n"
                    " -i --input\tinput filename.\n"
                    " -o --output\toutput filename.\n"
                    " -e --eccbit\tnandflash ecc bit mod.\n"
                    " -p --page\tnandflash page size.\n"
                    " -s --oobsize\tnandflash oob size.\n"
                    " -b --blocksize\tnandflash block size.\n");
    exit(i_exit_code);
}


hi_int32 main(hi_int32 argc , hi_char8 **argv)
{
    hi_char8    *pc_file_in   = NULL;
    hi_int32    i_next_opt    = -1;
    hi_int32    i_ecc_type    = -1;
    hi_int32    i_page_size   = -1;
    hi_int32    i_oob_size    = -1;
	hi_int32    i_block_size  = -1;
	hi_uint32    i_reverse_version = 0;
	hi_int32    i_ret         = 0;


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
                hi_tools_page_reverse_usage(stdout, 0);
                break;

            case 'v':        /*-v or --version*/
                i_reverse_version = atoi(optarg);
                break;

            case 'f':        /*-f or --file*/
                pc_file_in = optarg;
                break;

            case 'e':        /*-b or --eccbit*/
                i_ecc_type = atoi(optarg);
                break;

            case 'p':        /*-p or --pagesize*/
                i_page_size = atoi(optarg);
                break;

            case 's':        /*-s or --oobsize*/
                i_oob_size = atoi(optarg);
                break;

		    case 'b':        /*-b or --blocksize*/
				i_block_size = atoi(optarg);
				break;

            default:
                hi_tools_page_reverse_usage(stderr, 1);
                break;
        }
    }

	/* 参数合法性判断 */
    if((-1 == i_ecc_type) || (-1 == i_page_size) || (NULL == pc_file_in) || (-1 == i_oob_size)
		|| (-1 == i_block_size) || (i_reverse_version == 0) || (i_reverse_version >= ECC_RESERVE_VERSION_MAX))
    {
        hi_tools_page_reverse_usage(stderr, 1);
    }

    i_ret = hi_tools_select_block_size(i_block_size,i_page_size,i_ecc_type,i_oob_size,pc_file_in,i_reverse_version);
	if(i_ret)
	{
		printf("page reverse image fail\n");
	}

    return i_ret;
}
