/*
 * Copyright (c) Hisilicon(Shanghai) Technologies Co., Ltd. 2020-2022. All rights reserved.
 * Description: upg_pkger
 * Author: hsan
 * Create: 2023-02
 * History: 2023-02
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>

#define hi_uint32 unsigned int
#define hi_int32 int
#define hi_uchar8 unsigned char
#define hi_char8 char

typedef struct
{
	hi_uint32 ui_sharding_number;
	hi_uint32 ui_sharding_length;
	hi_uint32 ui_pkg_total_len;
	hi_uint32 ui_block_index;
	hi_uint32 ui_block_random_number;
	hi_uint32 ui_block_header_crc;
}hi_upgrade_block_header_s;

typedef struct
{
	hi_upgrade_block_header_s st_header;
	hi_uchar8                 *puc_buffer;
}hi_upgrade_block_s;

hi_int32 hi_os_snprintf(hi_char8 *pc_str, hi_uint32 ui_size, const hi_char8 *pc_format, ...)
{
	hi_int32 i_dwbuflen;
	va_list marker;

	va_start( marker, pc_format );
	i_dwbuflen = vsnprintf(pc_str, ui_size,pc_format, marker);
	va_end(marker);

	return i_dwbuflen;
}

hi_uint32 hi_env_crc32( hi_uint32 ui_crc_base, hi_uchar8 *puc_data, hi_uint32 ui_data_len )
{
	static hi_uint32 a_ui_crc32_cable[256] = {
	0x77073096L,  0x00000000L,  0x990951baL,  0xee0e612cL,
	0x706af48fL,  0x076dc419L,  0x9e6495a3L,  0xe963a535L,
	0x79dcb8a4L,  0x0edb8832L,  0x97d2d988L,  0xe0d5e91eL,
	0x7eb17cbdL,  0x09b64c2bL,  0x90bf1d91L,  0xe7b82d07L,
	0x6ab020f2L,  0x1db71064L,  0x84be41deL,  0xf3b97148L,
	0x6ddde4ebL,  0x1adad47dL,  0x83d385c7L,  0xf4d4b551L,
	0x646ba8c0L,  0x136c9856L,  0x8a65c9ecL,  0xfd62f97aL,
	0x63066cd9L,  0x14015c4fL,  0x8d080df5L,  0xfa0f3d63L,
	0x4c69105eL,  0x3b6e20c8L,  0xa2677172L,  0xd56041e4L,
	0x4b04d447L,  0x3c03e4d1L,  0xa50ab56bL,  0xd20d85fdL,
	0x42b2986cL,  0x35b5a8faL,  0xacbcf940L,  0xdbbbc9d6L,
	0x45df5c75L,  0x32d86ce3L,  0xabd13d59L,  0xdcd60dcfL,
	0x51de003aL,  0x26d930acL,  0xbfd06116L,  0xc8d75180L,
	0x56b3c423L,  0x21b4f4b5L,  0xb8bda50fL,  0xcfba9599L,
	0x5f058808L,  0x2802b89eL,  0xb10be924L,  0xc60cd9b2L,
	0x58684c11L,  0x2f6f7c87L,  0xb6662d3dL,  0xc1611dabL,
	0x01db7106L,  0x76dc4190L,  0xefd5102aL,  0x98d220bcL,
	0x06b6b51fL,  0x71b18589L,  0xe8b8d433L,  0x9fbfe4a5L,
	0x0f00f934L,  0x7807c9a2L,  0xe10e9818L,  0x9609a88eL,
	0x086d3d2dL,  0x7f6a0dbbL,  0xe6635c01L,  0x91646c97L,
	0x1c6c6162L,  0x6b6b51f4L,  0xf262004eL,  0x856530d8L,
	0x1b01a57bL,  0x6c0695edL,  0xf50fc457L,  0x8208f4c1L,
	0x12b7e950L,  0x65b0d9c6L,  0xfcb9887cL,  0x8bbeb8eaL,
	0x15da2d49L,  0x62dd1ddfL,  0xfbd44c65L,  0x8cd37cf3L,
	0x3ab551ceL,  0x4db26158L,  0xd4bb30e2L,  0xa3bc0074L,
	0x3dd895d7L,  0x4adfa541L,  0xd3d6f4fbL,  0xa4d1c46dL,
	0x346ed9fcL,  0x4369e96aL,  0xda60b8d0L,  0xad678846L,
	0x33031de5L,  0x44042d73L,  0xdd0d7cc9L,  0xaa0a4c5fL,
	0x270241aaL,  0x5005713cL,  0xc90c2086L,  0xbe0b1010L,
	0x206f85b3L,  0x5768b525L,  0xce61e49fL,  0xb966d409L,
	0x29d9c998L,  0x5edef90eL,  0xc7d7a8b4L,  0xb0d09822L,
	0x2eb40d81L,  0x59b33d17L,  0xc0ba6cadL,  0xb7bd5c3bL,
	0x9abfb3b6L,  0xedb88320L,  0x74b1d29aL,  0x03b6e20cL,
	0x9dd277afL,  0xead54739L,  0x73dc1683L,  0x04db2615L,
	0x94643b84L,  0xe3630b12L,  0x7a6a5aa8L,  0x0d6d6a3eL,
	0x9309ff9dL,  0xe40ecf0bL,  0x7d079eb1L,  0x0a00ae27L,
	0x8708a3d2L,  0xf00f9344L,  0x6906c2feL,  0x1e01f268L,
	0x806567cbL,  0xf762575dL,  0x6e6b06e7L,  0x196c3671L,
	0x89d32be0L,  0xfed41b76L,  0x67dd4accL,  0x10da7a5aL,
	0x8ebeeff9L,  0xf9b9df6fL,  0x60b08ed5L,  0x17b7be43L,
	0xa1d1937eL,  0xd6d6a3e8L,  0x4fdff252L,  0x38d8c2c4L,
	0xa6bc5767L,  0xd1bb67f1L,  0x48b2364bL,  0x3fb506ddL,
	0xaf0a1b4cL,  0xd80d2bdaL,  0x41047a60L,  0x36034af6L,
	0xa867df55L,  0xdf60efc3L,  0x4669be79L,  0x316e8eefL,
	0xbc66831aL,  0xcb61b38cL,  0x5268e236L,  0x256fd2a0L,
	0xbb0b4703L,  0xcc0c7795L,  0x5505262fL,  0x220216b9L,
	0xb2bd0b28L,  0xc5ba3bbeL,  0x5cb36a04L,  0x2bb45a92L,
	0xb5d0cf31L,  0xc2d7ffa7L,  0x5bdeae1dL,  0x2cd99e8bL,
	0xec63f226L,  0x9b64c2b0L,  0x026d930aL,  0x756aa39cL,
	0xeb0e363fL,  0x9c0906a9L,  0x05005713L,  0x72076785L,
	0xe2b87a14L,  0x95bf4a82L,  0x0cb61b38L,  0x7bb12baeL,
	0xe5d5be0dL,  0x92d28e9bL,  0x0bdbdf21L,  0x7cdcefb7L,
	0xf1d4e242L,  0x86d3d2d4L,  0x1fda836eL,  0x68ddb3f8L,
	0xf6b9265bL,  0x81be16cdL,  0x18b74777L,  0x6fb077e1L,
	0xff0f6a70L,  0x88085ae6L,  0x11010b5cL,  0x66063bcaL,
	0xf862ae69L,  0x8f659effL,  0x166ccf45L,  0x616bffd3L,
	0xd70dd2eeL,  0xa00ae278L,  0x3903b3c2L,  0x4e048354L,
	0xd06016f7L,  0xa7672661L,  0x3e6e77dbL,  0x4969474dL,
	0xd9d65adcL,  0xaed16a4aL,  0x37d83bf0L,  0x40df0b66L,
	0xdebb9ec5L,  0xa9bcae53L,  0x30b5ffe9L,  0x47b2cf7fL,
	0xcabac28aL,  0xbdbdf21cL,  0x24b4a3a6L,  0x53b39330L,
	0xcdd70693L,  0xbad03605L,  0x23d967bfL,  0x54de5729L,
	0xc4614ab8L,  0xb3667a2eL,  0x2a6f2b94L,  0x5d681b02L,
	0xc30c8ea1L,  0xb40bbe37L,  0x2d02ef8dL,  0x5a05df1bL,
	};

	hi_uint32 ui_len = ui_data_len;
	hi_uint32 i;

	hi_uint32 ui_crc32 = ui_crc_base;
	hi_uchar8 *puc_buffer = puc_data;
	hi_uint32 ui_crc_tab[256];

	for (i = 0;  i < 256;  i+=2)
	{
		ui_crc_tab[i] = a_ui_crc32_cable[i+1];
		ui_crc_tab[i+1] = a_ui_crc32_cable[i];
	}

	ui_crc32 = ui_crc32 ^ 0xffffffffL;
	while (ui_len >= 8)
	{
		for ( i = 0; i< 8; i++ )
		{
			ui_crc32 = ui_crc_tab[((hi_int32)ui_crc32 ^ (*puc_buffer++)) & 0xff] ^ (ui_crc32 >> 8);
		}
		ui_len -= 8;
	}

	if (ui_len)
	{
		do
		{
			ui_crc32 = ui_crc_tab[((hi_int32)ui_crc32 ^ (*puc_buffer++)) & 0xff] ^ (ui_crc32 >> 8);
		} while (--ui_len);
	}

	return ui_crc32 ^ 0xffffffffL;
}


hi_int32 main(hi_int32 argc , hi_char8 **argv)
{
	hi_uint32  sharding_length = 0;
	hi_uint32  pkg_length = 0;
	hi_uint32  sharding_number = 0;
	hi_uint32  block_count  = 0;
	hi_int32   fp;
	hi_int32   fp1;
	hi_char8   c_file[256];
	hi_upgrade_block_header_s st_block_header;
	hi_uint32  read_len = 0, write_len = 0;
	hi_upgrade_block_s  st_block;
	hi_uint32  ui_block_index;
	hi_char8   ac_cmd[256] = {0};
	hi_uint32  ui_random_number = 0;
	hi_char8   ac_crcbuffer[sizeof(hi_upgrade_block_header_s) - sizeof(hi_uint32)];

	memset(&st_block_header, 0, sizeof(hi_upgrade_block_header_s));

	if (argc < 4)
	{
		printf("./hi_shardingimage [image_file] [sharding_size]\n");
		printf("[image_file]: the file for upgrade\n");
		printf("[sharding_size]: slice size\n");
		printf("[pkg_size]: pkg size\n");
		return 0;
	}

	// file name
	argv++;
	strncpy(c_file, *argv, 256);

	//sharding length
	argv++;
	sharding_length = strtoul(*argv, NULL, 10);

	//pkg length
	argv++;
	pkg_length = strtoul(*argv, NULL, 10);

	fp = open(c_file, O_RDWR);
	lseek(fp, 0, 0);
	if(fp == -1)
	{
		printf("fail to open! \n");
	}

	st_block_header.ui_pkg_total_len = pkg_length;

	sharding_number = (pkg_length) / (sharding_length * 1024 *1024) + 1;

	block_count = sharding_length * 1024 *1024;
	printf("upgrade package shard. sharding_number = %d\n", sharding_number);

	st_block_header.ui_block_index = 0;
	st_block_header.ui_sharding_number = sharding_number;
	st_block.puc_buffer = (hi_uchar8 *)malloc(sharding_length*sizeof(hi_uchar8)*1024*1024);

	memcpy(&st_block.st_header, &st_block_header, sizeof(hi_upgrade_block_header_s));
	lseek(fp, 0, 0);

	/* 获取随机数 */
	srand((unsigned) time(NULL));
	ui_random_number = ((int) (100.0 * rand() / (100 + 1.0)))% 100;

	st_block.st_header.ui_block_random_number = ui_random_number;

	for (ui_block_index = 0; ui_block_index < sharding_number; ui_block_index++)
	{
		hi_os_snprintf(ac_cmd, sizeof(ac_cmd), "image_sharding_length%d.bin",ui_block_index);
		st_block.st_header.ui_block_index = ui_block_index;
		printf("sharding name = %s",ac_cmd);
		read_len = read(fp, st_block.puc_buffer, block_count);
		st_block.st_header.ui_sharding_length = read_len;
		printf(" read_len = %d", read_len);
		/* 获取header的crc */
		memcpy(ac_crcbuffer, &st_block.st_header, sizeof(hi_upgrade_block_header_s) - sizeof(hi_uint32));
		st_block.st_header.ui_block_header_crc = hi_env_crc32(0,(hi_uchar8 *)ac_crcbuffer,sizeof(hi_upgrade_block_header_s) - sizeof(hi_uint32));

		fp1 = open(ac_cmd, O_CREAT | O_RDWR, 0666);
		write(fp1, &st_block.st_header, sizeof(hi_upgrade_block_header_s));
		write_len = write(fp1, st_block.puc_buffer, read_len);
		printf(" write_len = %d\r\n", write_len);
		close(fp1);
	}

	free(st_block.puc_buffer);
	close(fp);
	return 0;
}