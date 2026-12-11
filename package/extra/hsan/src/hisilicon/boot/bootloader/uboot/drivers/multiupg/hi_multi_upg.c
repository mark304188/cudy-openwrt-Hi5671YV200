/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 * Description:
 * Author: hsan
 * Create: 2023-03
 */

#include "hi_multi_upg.h"

#include <common.h>
#include <types.h>
#include <string.h>
#include <malloc.h>
#include <net.h>
#include <wdt.h>
#include <errno.h>
#include <securec.h>
#include <hi_comdef.h>
#include <hi_errno.h>
#include <hi_flash_util.h>
#include <net.h>
#include <hi_register.h>

#define HI_MUPG_HEADLEN                     62
#define HI_MUPG_STRING                      "fnt-HGW"
#define HI_PACK_CRC_LEN                     4
#define HI_PACK_CRC32_INIT_VALUE            0xffffffff
#define HI_UPG_INI_SECTION_START            '['
#define HI_UPG_INI_SECTION_END              ']'
#define HI_UPG_INI_SECTION_GLOBAL_NAME      "global"
#define HI_UPG_INI_SECTION_GLOBAL_TYPE      0xffffffff
#define HI_UPG_INI_GLOBAL_KEY_DOUBLE_SYSTEM "system_type"
#define HI_UPG_INI_GLOBAL_KEY_MULTIUPGTYPE  "multi_upg_start_type"

#define HI_UGP_DOUBLESYSTEM                 0

#define HI_UPG_TYPE_CFG_FILE                0x00030000
#define HI_UPG_TYPE_CFG_INI                 (HI_UPG_TYPE_CFG_FILE + 1)

#define HI_UPG_TYPE_IMAGE_FILE              0x00020000

#define HI_UPG_TYPE_IMAGE_FWK               (HI_UPG_TYPE_IMAGE_FILE + 0X6)
#define HI_UPG_TYPE_IMAGE_ROOTFS            (HI_UPG_TYPE_IMAGE_FILE + 0X3)
#define HI_UPG_TYPE_IMAGE_KERNEL            (HI_UPG_TYPE_IMAGE_FILE + 0X2)
#define HI_UPG_TYPE_IMAGE_BOOT              (HI_UPG_TYPE_IMAGE_FILE + 0X1)

#define HI_UPG_TYPE_IMAGE_BIG_KERNEL        (HI_UPG_TYPE_IMAGE_FILE + 0X7)
#define HI_UPG_TYPE_IMAGE_BIG_BOOT          (HI_UPG_TYPE_IMAGE_FILE + 0X8)

#define HI_UPG_INI_TYPE_KEY_MAIN_OFFSET     "main_offset"
#define HI_UPG_INI_TYPE_KEY_MAIN_LEN        "main_size"
#define HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET    "slave_offset"
#define HI_UPG_INI_TYPE_KEY_SLAVE_LEN       "slave_size"

#define HI_UPG_MAGIC_NUM                    0x10325476
#define HI_UPG_MAP_LEN                      11264

#define HI_CFG_MEM_RESV_HIGH                0x81300000 // 88M

#define HI_UPG_SEC_MILLISEC                 1000
#define HI_UPG_UBOOT_NUM                    4

#define HI_MTD_PARTS_LEN                    512
#define HI_UPG_BOOTFLAGA                    0
#define HI_UPG_BOOTFLAGB                    1

static inline uint32_t hi_ntohl(uint32_t x)
{
	/* Swap the lower 16 bits and upper 16 bits of x  */
	return (((x & 0x000000FF) << 24) |  /* bit[0:7] left shift by 24 bits */
		((x & 0x0000FF00) << 8) | /* bit[8:15] left shift by 8 bits */
		((x & 0x00FF0000) >> 8) | /* bit[16:23] right shift by 8 bits */
		((x & 0xFF000000) >> 24)); /* bit[24:31] right shift by 24 bits */
}

#define HI_BOOTREG_A 0x10
#define HI_BOOTREG_B 0x11

#define TIMEOUT 3000UL
static ulong timeout_ms = TIMEOUT;

#define HW_EXCLUSIVE_LEN 20
#define HW_EXCLUSIVE_OFFSET 20

#define BIT_RIGHT_SHIFT 3
#define BIT_AND_OPERATE 7
#define GET32_LEFT_SHIFT8 8
#define GET32_LEFT_SHIFT16 16
#define GET32_LEFT_SHIFT24 24
#define TMP_PKT_OFFSET1 1
#define TMP_PKT_OFFSET2 2
#define TMP_PKT_OFFSET3 3
#define UPG_HDR_LAST_FLAG 24
#define TMP_PKT_OFFSET_NUM 2
#define PKT_CRC_RIGHT_SHIFT 8
#define DECIMAL_FORMAT 10
#define HEXADECIMAL_FORMAT 16
#define INIFILE_BUF_LEN_MIN 10
#define DEBUG_SN_PRINT 1000

enum hi_invalid_pkt {
	INVALID_PKT_SN = 1,
	INVALID_PKT_LEN,
	INVALID_PKT_FORMAT,
	INVALID_PKT_IMAGE_SIZE,
	INVALID_PKT_BLK_SIZE,
	INVALID_PKT_OFFSET,
};

enum hi_uboot_type {
	UBOOT,
	UBOOTX,
	UBOOTXN,
};

static int g_invalid_pkt = 0;

struct hi_multi_upg_obj_s {
	uint32_t    status;
	uint32_t    recv_flag;
	uint32_t    image_size;
	uint32_t    blk_size;
	uint32_t    load_size;
	uint32_t    upg_finish;
	uchar       *load_addr;
	uchar       *upg_map;
	uint32_t    recv_cnt;
	int32_t     udp_handle;
	uint32_t    mupg_last_sn;
};

struct hi_multi_upg_hdr_s {
	uint32_t    blk_size;
	uint32_t    last_flag;
	uint32_t    sn;
	uint32_t    image_size;
	uchar       hw_exclusive[HW_EXCLUSIVE_LEN];
};

DECLARE_GLOBAL_DATA_PTR;

static struct hi_multi_upg_obj_s g_multi_upg;

static void hi_mupg_set_bit(uchar *start, uint32_t bit)
{
	uchar *p_tmp = ((uchar *) start) + (bit >> BIT_RIGHT_SHIFT);
	*p_tmp |= 1UL << (bit & BIT_AND_OPERATE);
}

static int32_t hi_mupg_test_bit(uchar *start, uint32_t bit)
{
	return (start[bit >> BIT_RIGHT_SHIFT] >> (bit & BIT_AND_OPERATE)) & 1UL;
}

static uint32_t hi_mupg_get32(uchar *puc)
{
	uint32_t data;

	data = ((uint32_t)(*puc));
	data += ((uint32_t)(*(puc + TMP_PKT_OFFSET1))) << GET32_LEFT_SHIFT8;
	data += ((uint32_t)(*(puc + TMP_PKT_OFFSET2))) << GET32_LEFT_SHIFT16;
	data += ((uint32_t)(*(puc + TMP_PKT_OFFSET3))) << GET32_LEFT_SHIFT24;
	return data;
}

static int32_t hi_mupg_get_hdr(uchar *pkt, struct hi_multi_upg_hdr_s *upg_hdr)
{
	uchar *tmp_pkt = pkt;
	uint32_t tmp_num;
	int32_t ret;

	tmp_num = hi_mupg_get32(tmp_pkt);
	tmp_pkt += sizeof(uint32_t);

	upg_hdr->last_flag = tmp_num >> UPG_HDR_LAST_FLAG;
	upg_hdr->blk_size = tmp_num & 0xFFFFFF;

	upg_hdr->sn = hi_mupg_get32(tmp_pkt);
	tmp_pkt += TMP_PKT_OFFSET_NUM * sizeof(uint32_t);

	upg_hdr->image_size = hi_mupg_get32(tmp_pkt);
	tmp_pkt = pkt + HW_EXCLUSIVE_OFFSET;

	ret = strncpy_s((char *)upg_hdr->hw_exclusive, HW_EXCLUSIVE_LEN, (char *)tmp_pkt, HW_EXCLUSIVE_LEN - 1);
	if (ret != EOK)
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}

static uint32_t hi_mupg_start(uint32_t image_size, uint32_t blk_size)
{
	uint32_t blk_num;

	blk_num = (image_size + blk_size - 1) / blk_size;

	g_multi_upg.status     = HI_MUPG_RUNNING;
	g_multi_upg.recv_flag  = 1;
	g_multi_upg.recv_cnt   = 0;
	g_multi_upg.image_size = image_size;
	g_multi_upg.blk_size   = blk_size;
	g_multi_upg.load_addr  = (uchar *)HI_CFG_MEM_RESV_HIGH;
	g_multi_upg.load_size  = 0;
	g_multi_upg.upg_finish = 0;

	pr_err("multi upgrade total block num %u\n", blk_num);
	return HI_RET_SUCC;
}

static uint32_t hi_upg_writeflash(const char *part_name, uchar *srcaddr, uint32_t flash_offset,
								  uint32_t erase_size, uint32_t write_size)
{
	int32_t ret;

	ret = hi_flash_util_erase(part_name, 0, erase_size);
	if (ret != HI_RET_SUCC) {
		pr_err("upg erase flash fail!\n");
		return ret;
	}

	ret = hi_flash_util_write(part_name, srcaddr, 0, write_size);
	if (ret != HI_RET_SUCC) {
		pr_err("Update write flash fail!\n");
		return ret;
	}

	return HI_RET_SUCC;
}

static uint32_t g_hi_aul_crc32_table[256] = {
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

static void hi_upg_destroyupgmap(void)
{
	if (g_multi_upg.upg_map == NULL)
		return;

	free(g_multi_upg.upg_map);
	g_multi_upg.upg_map = NULL;
}

int hi_upg_utilcalcchecksum(const uchar *src_buf, uint32_t src_len, uchar *dst_buf, uint32_t dst_len)
{
	uint32_t crc;
	int32_t ret;

	if ((src_buf == NULL) || (src_len == 0) || (dst_buf == NULL) || (dst_len < HI_PACK_CRC_LEN))
		return HI_RET_INVALID_PARA;

	ret = memset_s((void *)dst_buf, dst_len, 0, dst_len);
	if (ret != EOK)
		return HI_RET_FAIL;

	crc = HI_PACK_CRC32_INIT_VALUE;
	while (src_len-- > 0)
		crc = (crc >> PKT_CRC_RIGHT_SHIFT) ^ g_hi_aul_crc32_table[(crc ^ *src_buf++) & 0xff];

	ret = memcpy_s((void *)dst_buf, dst_len, (void *)(&crc), HI_PACK_CRC_LEN);
	if (ret != EOK)
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}

static int32_t hi_upg_verifypkgheader(const uchar *buf, uint32_t buf_len)
{
	uint32_t magicnum = 0;
	uint32_t src_crc = 0;
	uint32_t new_crc;
	int32_t ret;
	struct hi_upg_file_header_st *header = NULL;

	if ((buf == NULL) || (buf_len < sizeof(*header)))
		return HI_RET_INVALID_PARA;

	header = (struct hi_upg_file_header_st *)buf;

	/* check magic number */
	ret = memcpy_s((void *)(&magicnum), sizeof(unsigned int), (void *)(header->magic_num), sizeof(unsigned int));
	if (ret != EOK)
		return HI_RET_FAIL;
	magicnum = hi_ntohl(magicnum);
	if (magicnum != HI_UPG_MAGIC_NUM)
		return HI_RET_MSG_UNKNOWN;

	/* re calculate crc */
	ret = memcpy_s((void *)(&src_crc), sizeof(unsigned int), (void *)(header->head_crc), sizeof(unsigned int));
	if (ret != EOK)
		return HI_RET_FAIL;
	src_crc = hi_ntohl(src_crc);
	if (hi_upg_utilcalcchecksum(buf, (sizeof(*header) - sizeof(uint32_t)),
		(uchar *)&new_crc, sizeof(uint32_t)) != HI_RET_SUCC)
		return HI_RET_MSG_UNKNOWN;

	return HI_RET_SUCC;
}

struct hi_upg_subfile_st *hi_upg_getsubfilebytype(uint32_t file_type, const struct hi_upg_file_st *upg_file)
{
	struct hi_upg_subfile_st *ret = NULL;

	if (upg_file == NULL)
		return NULL;

	ret = upg_file->sub_files;
	while (ret != NULL) {
		if (file_type == ret->pkg_type)
			return ret;
		ret = ret->next;
	}

	return ret;
}

static void hi_upg_destroyupgfile(struct hi_upg_file_st *upg_file)
{
	struct hi_upg_subfile_st *sub_file = NULL;
	struct hi_upg_subfile_st *next = NULL;

	if (upg_file == NULL)
		return;

	if (upg_file->product_info != NULL)
		free((void *)upg_file->product_info);

	if (upg_file->version != NULL)
		free((void *)upg_file->version);

	if (upg_file->status_url != NULL)
		free((void *)upg_file->status_url);

	sub_file = upg_file->sub_files;
	while (sub_file != NULL) {
		next = sub_file->next;
		if (sub_file->version != NULL)
			free((void *)sub_file->version);

		free((void *)sub_file);
		sub_file = next;
	}

	free((void *)upg_file);
}

static uint32_t hi_upg_ini_validline(const char *line)
{
	if (line == NULL)
		return HI_RET_INVALID_PARA;

	if ((strchr(line, (char)(HI_UPG_INI_SECTION_START)) != NULL &&
		 strchr(line, (char)(HI_UPG_INI_SECTION_END)) != NULL) ||
		 strchr(line, (char)('=')) != NULL)
		return HI_RET_SUCC;
	else
		return HI_RET_FAIL;
}

static uint32_t hi_upg_ini_issection(const char *line, uint32_t *type)
{
	char *start = NULL;
	char *end   = NULL;

	start = strchr(line, (int32_t)(HI_UPG_INI_SECTION_START));
	end = strchr(line, (int32_t)(HI_UPG_INI_SECTION_END));
	if (start == NULL || end == NULL)
		return HI_RET_FAIL;

	start++;
	*end = '\0';

	if (strcmp(start, HI_UPG_INI_SECTION_GLOBAL_NAME) == 0)
		*type = (uint32_t)HI_UPG_INI_SECTION_GLOBAL_TYPE;
	else
		*type = strtoul(start, 0, HEXADECIMAL_FORMAT);

	return HI_RET_SUCC;
}

uint32_t hi_upg_ini_getline(const uchar *buf, uint32_t buf_len, uint32_t *has_read_len, char *line, uint32_t len)
{
	/* record the length has been read */
	uchar *temp = NULL;
	uint32_t curr_read_len;
	int32_t ret;

	if (buf == NULL || line == NULL)
		return HI_RET_INVALID_PARA;

	/* read to end of file */
	if (*has_read_len >= buf_len)
		return HI_RET_FAIL;

	temp = (uchar *)strchr((char *)(buf + *has_read_len), '\n');
	if (temp == NULL)
		return HI_RET_FAIL;

	curr_read_len = (uint32_t)((uint32_t)(temp - buf) - *has_read_len);
	if (curr_read_len > len - 1)
		return HI_RET_FAIL;

	(void)memset_s(line, len, 0, len);
	ret = memcpy_s(line, len, (void *)(buf + *has_read_len), curr_read_len);
	if (ret != EOK)
		return HI_RET_FAIL;

	/* dos use '\r\n', delete \r here */
	if (line[curr_read_len - 1] == '\r')
		line[curr_read_len - 1] = '\0';

	/* add '\n' */
	*has_read_len += curr_read_len + 1;

	return HI_RET_SUCC;
}

static void hi_upg_ini_destroyinisection(struct hi_upg_ini_section_st *section)
{
	struct hi_upg_ini_item_st *item = NULL;
	struct hi_upg_ini_item_st *next_item = NULL;

	if (section == NULL)
		return;

	item = section->item_list;
	while (item != NULL) {
		next_item = item->next;
		free(item);
		item = next_item;
	}

	free(section);

	section = NULL;
}

static void hi_upg_ini_destroyinifile(struct hi_upg_ini_file_st *ini_file)
{
	struct hi_upg_ini_section_st *section = NULL;
	struct hi_upg_ini_section_st *next_section = NULL;

	if (ini_file == NULL)
		return;

	section = ini_file->section_list;
	while (section != NULL) {
		next_section = section->next;
		hi_upg_ini_destroyinisection(section);
		section = next_section;
	}
	free(ini_file);

	ini_file = NULL;
}

static uint32_t hi_upg_ini_parseitem(const char *line, char cfg[HI_UPG_INI_KEY_LEN], char value[HI_UPG_INI_VALUE_LEN])
{
	char *temp = NULL;
	int32_t ret;

	if (line == NULL || cfg == NULL || value == NULL)
		return HI_RET_INVALID_PARA;

	temp = strchr(line, (int)('='));
	if (temp == NULL)
		return HI_RET_FAIL;

	*temp = '\0';

	ret = sprintf_s(cfg, HI_UPG_INI_KEY_LEN, "%s", line);
	if (ret < 0)
		return HI_RET_FAIL;

	ret = sprintf_s(value, HI_UPG_INI_VALUE_LEN, "%s", temp + 1);
	if (ret < 0)
		return HI_RET_FAIL;

	return HI_RET_SUCC;
}

static int32_t hi_upg_parse_section(struct hi_upg_ini_file_st **new_ini_file,
									 struct hi_upg_ini_section_st **last_section, uint32_t type)
{
	struct hi_upg_ini_section_st *new_section  = NULL;

	new_section = (struct hi_upg_ini_section_st *)malloc(sizeof(*new_section));
	if (new_section == NULL)
		return HI_RET_FAIL;

	(void)memset_s(new_section, sizeof(*new_section), 0, sizeof(*new_section));
	new_section->type = type;

	if (*last_section != NULL)
		(*last_section)->next = new_section;
	else
		(*new_ini_file)->section_list = new_section;

	*last_section = new_section;
	(*new_ini_file)->section_num = 0;

	return HI_RET_SUCC;
}

static int32_t hi_upg_parse_item(struct hi_upg_ini_section_st **last_section, struct hi_upg_ini_item_st **last_item,
								  const char cfg[HI_UPG_INI_KEY_LEN], const char value[HI_UPG_INI_VALUE_LEN], size_t len)
{
	struct hi_upg_ini_item_st *new_item = NULL;
	int32_t ret;

	if (len == 0 || *last_section == NULL)
		return HI_RET_FAIL;
	new_item = (struct hi_upg_ini_item_st *)malloc(sizeof(*new_item));
	if (new_item == NULL)
		return HI_RET_FAIL;

	(void)memset_s(new_item, sizeof(*new_item), 0, sizeof(*new_item));

	ret = sprintf_s(new_item->cfg, HI_UPG_INI_KEY_LEN, "%s", cfg);
	if (ret < 0) {
		free(new_item);
		return HI_RET_FAIL;
	}

	ret = sprintf_s(new_item->value, HI_UPG_INI_VALUE_LEN, "%s", value);
	if (ret < 0) {
		free(new_item);
		return HI_RET_FAIL;
	}

	new_item->parent = *last_section;
	(*last_section)->item_num++;

	if ((*last_section)->item_list == NULL) {
		(*last_section)->item_list = new_item;
	} else {
		if (*last_item == NULL)
			*last_item = new_item;
		else
			(*last_item)->next = new_item;
	}

	*last_item = new_item;

	return HI_RET_SUCC;
}

static void hi_upg_get_partition_type(const char *label, uint32_t *type, uint32_t *bootflag)
{
	if (strstr(label, "uboot")) {
		*type = HI_UPG_TYPE_IMAGE_BOOT;
		if (strstr(label, "uboota")) {
			*bootflag = HI_UPG_BOOTFLAGA;
		} else {
			*bootflag = HI_UPG_BOOTFLAGB;
		}
	} else if (strstr(label, "kernel")) {
		*type = HI_UPG_TYPE_IMAGE_KERNEL;
		if (strstr(label, "kernela")) {
			*bootflag = HI_UPG_BOOTFLAGA;
		} else {
			*bootflag = HI_UPG_BOOTFLAGB;
		}
	} else if (strstr(label, "rootfs")) {
		*type = HI_UPG_TYPE_IMAGE_ROOTFS;
		if (strstr(label, "rootfsa")) {
			*bootflag = HI_UPG_BOOTFLAGA;
		} else {
			*bootflag = HI_UPG_BOOTFLAGB;
		}
	} else if (strstr(label, "fwk")) {
		*type = HI_UPG_TYPE_IMAGE_FWK;
		if (strstr(label, "fwka")) {
			*bootflag = HI_UPG_BOOTFLAGA;
		} else {
			*bootflag = HI_UPG_BOOTFLAGB;
		}
	}
	return;
}

static int32_t hi_upg_save_partition_info(const char *label, struct hi_upg_ini_file_st **new_ini_file,
										   struct hi_upg_ini_section_st **last_section,
										   struct hi_upg_ini_item_st **last_item, struct fdt_resource *fres)
{
	int32_t ret;
	char offset[HI_UPG_INI_VALUE_LEN];
	char size[HI_UPG_INI_VALUE_LEN];
	uint32_t type = 0;
	uint32_t bootflag = 0;

	ret = sprintf_s(offset, HI_UPG_INI_VALUE_LEN, "%x", fres->start);
	if (ret < 0)
		return HI_RET_FAIL;
	ret = sprintf_s(size, HI_UPG_INI_VALUE_LEN, "%x", (fres->end - fres->start + 1));
	if (ret < 0)
		return HI_RET_FAIL;

	hi_upg_get_partition_type(label, &type, &bootflag);

	if (bootflag == HI_UPG_BOOTFLAGB) {
		ret = hi_upg_parse_item(last_section, last_item, HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET, offset, sizeof(offset));
		if (ret < 0)
			return HI_RET_FAIL;
		ret = hi_upg_parse_item(last_section, last_item, HI_UPG_INI_TYPE_KEY_SLAVE_LEN, size, sizeof(size));
		if (ret < 0)
			return HI_RET_FAIL;
	} else {
		ret = hi_upg_parse_section(new_ini_file, last_section, type);
		if (ret < 0)
			return HI_RET_FAIL;

		ret = hi_upg_parse_item(last_section, last_item, HI_UPG_INI_TYPE_KEY_MAIN_OFFSET, offset, sizeof(offset));
		if (ret < 0)
			return HI_RET_FAIL;
		ret = hi_upg_parse_item(last_section, last_item, HI_UPG_INI_TYPE_KEY_MAIN_LEN, size, sizeof(size));
		if (ret < 0)
			return HI_RET_FAIL;
	}
	return HI_RET_SUCC;
}

static int32_t hi_upg_get_partition_info(struct hi_upg_ini_file_st **new_ini_file,
										  struct hi_upg_ini_section_st **last_section,
										  struct hi_upg_ini_item_st **last_item)
{
	int32_t ret = HI_RET_SUCC;
	size_t len;
	int32_t mtd_node, partition_node, prop_len;
	struct fdt_resource fres;
	const char *label = NULL;
	static char parts[HI_MTD_PARTS_LEN + 1];

	(void)memset_s(parts, sizeof(parts), 0, sizeof(parts));
	(void)strcpy_s(parts, sizeof(parts), "hi_nfc:");

	mtd_node = fdt_node_offset_by_compatible(gd->fdt_blob, 0, "fixed-partitions");
	if (mtd_node < 0)
		return HI_RET_FAIL;

	fdt_for_each_subnode(partition_node, gd->fdt_blob, mtd_node) {
		label = fdt_getprop(gd->fdt_blob, partition_node, "label", &prop_len);
		if (label == NULL)
			continue;
		if (fdt_get_resource(gd->fdt_blob, partition_node, "reg", 0, &fres) < 0)
			continue;

		len = strlen(parts);
		if (sprintf_s(parts + len, HI_MTD_PARTS_LEN - len, "%d(%s),", fres.end - fres.start + 1, label) < 0)
			break;

		if (strstr(label, "uboot") || strstr(label, "kernel") || strstr(label, "rootfs") || strstr(label, "fwk")) {
			ret = hi_upg_save_partition_info(label, new_ini_file, last_section, last_item, &fres);
			if (ret < 0) {
				hi_upg_ini_destroyinifile(*new_ini_file);
				return HI_RET_FAIL;
			}
		}
	}

	return HI_RET_SUCC;
}

static uint32_t hi_upg_ini_parseinifile(const uchar *buf, uint32_t buf_len, struct hi_upg_ini_file_st **ppst_ini_file)
{
	char line[HI_UPG_INI_LINE_LEN] = {0};
	char cfg[HI_UPG_INI_KEY_LEN] = {0};
	char value[HI_UPG_INI_VALUE_LEN] = {0};
	uint32_t type = 0;
	uint32_t has_read_len = 0;
	int32_t ret;
	struct hi_upg_ini_file_st *new_ini_file    = NULL;
	struct hi_upg_ini_section_st *last_section = NULL;
	struct hi_upg_ini_item_st *last_item       = NULL;

	if (buf == NULL || buf_len < INIFILE_BUF_LEN_MIN || ppst_ini_file == NULL)
		return HI_RET_INVALID_PARA;

	new_ini_file = (struct hi_upg_ini_file_st *)malloc(sizeof(*new_ini_file));
	if (new_ini_file == NULL)
		return HI_RET_FAIL;
	(void)memset_s(new_ini_file, sizeof(*new_ini_file), 0, sizeof(*new_ini_file));

	while (hi_upg_ini_getline(buf, buf_len, &has_read_len, line, sizeof(line)) == HI_RET_SUCC) {
		if (hi_upg_ini_validline(line) != HI_RET_SUCC) {
			continue;
		} else if (hi_upg_ini_issection(line, &type) == HI_RET_SUCC) {
			if (type != HI_UPG_INI_SECTION_GLOBAL_TYPE)
				break;

			ret = hi_upg_parse_section(&new_ini_file, &last_section, type);
			if (ret < 0) {
				hi_upg_ini_destroyinifile(new_ini_file);
				return HI_RET_FAIL;
			}
		} else {
			if (last_section == NULL)
				continue;

			if (hi_upg_ini_parseitem(line, cfg, value) != HI_RET_SUCC)
				continue;

			ret = hi_upg_parse_item(&last_section, &last_item, cfg, value, sizeof(value));
			if (ret < 0) {
				hi_upg_ini_destroyinifile(new_ini_file);
				return HI_RET_FAIL;
			}
		}
	}
	ret = hi_upg_get_partition_info(&new_ini_file, &last_section, &last_item);
	if (ret < 0) {
		hi_upg_ini_destroyinifile(new_ini_file);
		return HI_RET_FAIL;
	}

	*ppst_ini_file = new_ini_file;

	return HI_RET_SUCC;
}

/* get Ini section */
struct hi_upg_ini_section_st *hi_upg_ini_getsectionbytype(const struct hi_upg_ini_file_st *ini_file, uint32_t type)
{
	struct hi_upg_ini_section_st *section = NULL;

	if (ini_file == NULL)
		return NULL;

	section = ini_file->section_list;
	while (section != NULL) {
		if (section->type == type)
			return section;
		section = section->next;
	}

	return NULL;
}

static char *hi_upg_ini_getvalueinsection(const struct hi_upg_ini_section_st *section, const char *cfg)
{
	struct hi_upg_ini_item_st *item = NULL;

	if (section == NULL || cfg == NULL)
		return NULL;

	item = section->item_list;
	while (item != NULL) {
		if (strcmp(item->cfg, cfg) == 0)
			return item->value;
		item = item->next;
	}

	return NULL;
}

static int32_t hi_upg_parsepkgsubfile(struct hi_upg_file_st *file, uint32_t sub_file_num,
									   struct hi_upg_layer_st *sub_layer)
{
	struct hi_upg_subfile_st *prev = NULL;
	struct hi_upg_subfile_st *sub_file = NULL;
	uchar tmp_buf[HI_UPG_STR_LEN];
	int32_t ret;

	while (sub_file_num > 0) {
		sub_file = (struct hi_upg_subfile_st *)malloc(sizeof(*sub_file));
		if (sub_file == NULL)
			return HI_RET_FAIL;

		(void)memset_s((void *)sub_file, sizeof(*sub_file), 0, sizeof(*sub_file));

		ret = memcpy_s((void *)(&(sub_file->pkg_type)), sizeof(unsigned int), (void *)(sub_layer->file_type),
			sizeof(unsigned int));
		if (ret != EOK) {
			free(sub_file);
			return HI_RET_FAIL;
		}
		sub_file->pkg_type = hi_ntohl(sub_file->pkg_type);

		ret = memcpy_s((void *)(&(sub_file->pkg_len)), sizeof(unsigned int), (void *)(sub_layer->file_len),
			sizeof(unsigned int));
		if (ret != EOK) {
			free(sub_file);
			return HI_RET_FAIL;
		}
		sub_file->pkg_len = hi_ntohl(sub_file->pkg_len);

		ret = memcpy_s((void *)(&(sub_file->pkg_offset)), sizeof(unsigned int), (void *)(sub_layer->file_offset),
		 	sizeof(unsigned int));
		if (ret != EOK) {
			free(sub_file);
			return HI_RET_FAIL;
		}
		sub_file->pkg_offset = hi_ntohl(sub_file->pkg_offset);

		pr_err("file_type %x pkg_len %x file_offset %x\n", sub_file->pkg_type, sub_file->pkg_len, sub_file->pkg_offset);

		ret = memcpy_s((void *)tmp_buf, HI_UPG_STR_LEN, (void *)sub_layer->soft_version, sizeof(tmp_buf));
		if (ret != EOK) {
			free(sub_file);
			return HI_RET_FAIL;
		}
		tmp_buf[sizeof(tmp_buf) - 1] = '\0';
		sub_file->version = strdup((char *)tmp_buf);

		if (prev == NULL)
			file->sub_files = sub_file;
		else
			prev->next = sub_file;
		prev = sub_file;
		sub_file->parent = file;

		sub_file_num -= 1;
		sub_layer += 1;
	}
	return HI_RET_SUCC;
}

static int32_t hi_upg_parse_pkg_num(
	uint32_t *sub_file_num, struct hi_upg_file_st *file, struct hi_upg_file_header_st *header)
{
	int32_t ret;
	ret = memcpy_s((void *)(sub_file_num), sizeof(unsigned int), (void *)(header->pkg_num), sizeof(unsigned int));
	if (ret != EOK)
		return HI_RET_FAIL;
	*sub_file_num = hi_ntohl(*sub_file_num);
	if (*sub_file_num >= HI_MAX_LAYER_NUM)
		return HI_RET_OUTRANG;

	return HI_RET_SUCC;
}

static uint32_t hi_upg_parsepkgfileheader(const uchar *buf, uint32_t buf_len, struct hi_upg_file_st **ppst_upg_file)
{
	uint32_t sub_file_num = 0;
	struct hi_upg_file_st *file          = NULL;
	uchar tmp_buf[HI_UPG_STR_LEN];
	struct hi_upg_file_header_st *header = NULL;
	struct hi_upg_layer_st *sub_layer    = NULL;
	int32_t ret;

	/* check input para */
	if ((buf == NULL) || (ppst_upg_file == NULL) || (buf_len < sizeof(*header)))
		return HI_RET_INVALID_PARA;

	/* check pkt header */
	ret = hi_upg_verifypkgheader(buf, buf_len);
	if (ret != HI_RET_SUCC)
		return ret;

	header = (struct hi_upg_file_header_st *)buf;

	file = (struct hi_upg_file_st *)malloc(sizeof(*file));
	if (file == NULL)
		return HI_RET_FAIL;
	(void)memset_s((void *)file, sizeof(*file), 0, sizeof(*file));

	if (memcpy_s((void *)tmp_buf, HI_UPG_STR_LEN, (void *)header->soft_version, sizeof(tmp_buf)) != EOK) {
		hi_upg_destroyupgfile(file);
		return HI_RET_FAIL;
	}
	tmp_buf[sizeof(tmp_buf) - 1] = '\0';
	file->version = strdup((char *)tmp_buf);

	if (memcpy_s((void *)tmp_buf, HI_UPG_STR_LEN, (void *)header->product_name, sizeof(tmp_buf)) != EOK) {
		hi_upg_destroyupgfile(file);
		return HI_RET_FAIL;
	}
	tmp_buf[sizeof(tmp_buf) - 1] = '\0';
	file->product_info = strdup((char *)tmp_buf);

	ret = hi_upg_parse_pkg_num(&sub_file_num, file, header);
	if (ret != HI_RET_SUCC) {
		hi_upg_destroyupgfile(file);
		return ret;
	}

	pr_err("version %s product_info %s sub_file_num %u\n", file->version, file->product_info, sub_file_num);
	ret = memcpy_s(&file->sign_info, sizeof(file->sign_info), (void *)&header->sign_info, sizeof(header->sign_info));
	if (ret != EOK) {
		hi_upg_destroyupgfile(file);
		return HI_RET_FAIL;
	}

	sub_layer = header->layout;

	if (hi_upg_parsepkgsubfile(file, sub_file_num, sub_layer) != HI_RET_SUCC) {
		hi_upg_destroyupgfile(file);
		return HI_RET_FAIL;
	}

	(*ppst_upg_file) = file;
	return HI_RET_SUCC;
}

/* Obtain attribute value of the upgrade sub-file in config.ini according to key value */
uint32_t hi_upg_get_section_value_by_key(struct hi_upg_ini_item_st *item_list, const char *key)
{
	uint32_t flag;
	struct hi_upg_ini_item_st *item = NULL;

	item = item_list;
	while (item != NULL) {
		if (!strcmp(item->cfg, key)) {
			flag = strtoul(item->value, NULL, HEXADECIMAL_FORMAT);
			return flag;
		}
		item = item->next;
	}
	return HI_RET_SUCC;
}

uint32_t hi_upg_get_sysupginfo(struct hi_upg_ini_item_st *item_list, uint32_t upg_flag, uint32_t *offset,
							   uint32_t *erase_size)
{
	if ((item_list == NULL) || (offset == NULL) || (erase_size == NULL)) {
		pr_err("%s: Input parms error !", __FUNCTION__);
		return HI_RET_FAIL;
	}

	/* get offset and size */
	if (upg_flag == HI_BOOT_MAIN) {
		*offset = hi_upg_get_section_value_by_key(item_list, HI_UPG_INI_TYPE_KEY_MAIN_OFFSET);
		*erase_size = hi_upg_get_section_value_by_key(item_list, HI_UPG_INI_TYPE_KEY_MAIN_LEN);
	} else {
		*offset = hi_upg_get_section_value_by_key(item_list, HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET);
		*erase_size = hi_upg_get_section_value_by_key(item_list, HI_UPG_INI_TYPE_KEY_SLAVE_LEN);
	}

	return HI_RET_SUCC;
}

static void hi_upg_upgboot_saveenv(uint32_t upg_flag, struct hi_upg_info_s *upg,
								   enum hi_uboot_type boot_type, uint32_t bootnum)
{
	int32_t ret;
	char env_name[32];
	char env[256];

	if (boot_type == UBOOTX) {
		ret = strcpy_s(env_name, sizeof(env_name), (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb");
		if (ret != EOK)
			return;
	} else {
		ret = sprintf_s(env_name, sizeof(env_name), "%s%x", (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb", bootnum);
		if (ret < 0)
			return;
	}

	ret = strcpy_s(upg->file, HI_UPG_MAX_FILENAME, "hi_uboot.bin");
	if (ret != EOK)
		return;

	ret = snprintf_s(env, sizeof(env), sizeof(env) - 1,
					 " file=%s addr=0x%x fsize=0x%x len=0x%x", upg->file, upg->addr, upg->fsize, upg->len);
	if (ret < 0)
		return;

	env_set(env_name, env);
	env_save();
	return;
}

static uint32_t hi_upg_upgrade_doublesystem_uboot(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uchar *image,
												  enum hi_uboot_type boot_type)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	struct hi_upg_info_s upg;
	char  part_name[32];
	uint32_t bootnum;

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	/* upgrade another uboot */
	upg_flag = (upg_flag == HI_BOOT_MAIN) ? HI_BOOT_SLAVE : HI_BOOT_MAIN;

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("\nMulticase upgrade, continue to upgrade %s boot ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	if (boot_type == UBOOTX) {
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb");
		if (ret < 0)
			return HI_RET_FAIL;
		if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
			pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
			return HI_RET_FAIL;
		}
	} else if (boot_type == UBOOTXN) {
		for (bootnum = 0; bootnum < HI_UPG_UBOOT_NUM; bootnum++) {
			ret = sprintf_s(part_name, sizeof(part_name), "%s%x", (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb", bootnum);
			if (ret < 0)
				return HI_RET_FAIL;
			pr_err("part_name: %s\n", part_name);
			if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
				pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
				return HI_RET_FAIL;
			}
		}
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgboot_saveenv(upg_flag, &upg, boot_type, bootnum);
	return HI_RET_SUCC;
}

uint32_t hi_upg_upgrade_uboot(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uint32_t sys_type,
							  enum hi_uboot_type boot_type)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;
	struct hi_upg_info_s upg;
	char  part_name[32];
	uint32_t bootnum;

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("Going to upgrade %s boot ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	if (boot_type == UBOOTX) {
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb");
		if (ret < 0)
			return HI_RET_FAIL;
		if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
			pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
			return HI_RET_FAIL;
		}
	} else if (boot_type == UBOOTXN) {
		for (bootnum = 0; bootnum < HI_UPG_UBOOT_NUM; bootnum++) {
			ret = sprintf_s(part_name, sizeof(part_name), "%s%x", (HI_BOOT_MAIN == upg_flag) ? "uboota" : "ubootb", bootnum);
			if (ret < 0)
				return HI_RET_FAIL;
			pr_err("part_name: %s, offset: %x, erase_size: %x, write_size: %x\n", part_name, offset, erase_size, write_size);
			if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
				pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
				return HI_RET_FAIL;
			}
		}
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgboot_saveenv(upg_flag, &upg, boot_type, bootnum);

	if (sys_type == HI_UGP_DOUBLESYSTEM) {
		if (hi_upg_upgrade_doublesystem_uboot(upg_ctx, upg_flag, image, boot_type) != HI_RET_SUCC)
			return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

uint32_t hi_upg_upgrade_boot(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uint32_t sys_type)
{
	int32_t ret;
	uint32_t offset = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;
	char  part_name[32];
	struct mtd_info *mtd = NULL;
	uint mtd_name;

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("Going to upgrade %s boot ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	mtd = hi_get_mtd_using_name("uboota0");
	if (IS_ERR_OR_NULL(mtd)) {
		mtd = hi_get_mtd_using_name("uboota");
		if (IS_ERR_OR_NULL(mtd)) {
			mtd_name = UBOOT;
			pr_err("uboot\n");
		} else {
			mtd_name = UBOOTX;
			pr_err("uboota\n");
		}
	} else {
		mtd_name = UBOOTXN;
		pr_err("uboota0\n");
	}

	if (mtd_name == UBOOT) {
		ret = sprintf_s(part_name, sizeof(part_name), "uboot");
		if (ret < 0)
			return HI_RET_FAIL;

		if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
			pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
			return HI_RET_FAIL;
		}
	} else if (mtd_name == UBOOTX || mtd_name == UBOOTXN) {
		if (hi_upg_upgrade_uboot(upg_ctx, upg_flag, sys_type, mtd_name) != HI_RET_SUCC)
			return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

static void hi_upg_upgkernel_saveenv(uint32_t upg_flag, struct hi_upg_info_s *upg, uint mtd_name)
{
	int32_t ret;
	char env_name[32];
	char env[256];

	if (upg_flag == HI_BOOT_MAIN) {
		if (mtd_name)
			ret = strcpy_s(env_name, sizeof(env_name), "fipa");
		else
			ret = strcpy_s(env_name, sizeof(env_name), "kernela");
	} else {
		if (mtd_name)
			ret = strcpy_s(env_name, sizeof(env_name), "fipb");
		else
			ret = strcpy_s(env_name, sizeof(env_name), "kernelb");
	}
	if (ret != EOK)
		return;

	ret = strcpy_s(upg->file, HI_UPG_MAX_FILENAME, "kernel.images");
	if (ret != EOK)
		return;

	ret = snprintf_s(env, sizeof(env), sizeof(env) - 1,
					 " file=%s addr=0x%x fsize=0x%x len=0x%x", upg->file, upg->addr, upg->fsize, upg->len);
	if (ret < 0)
		return;

	env_set(env_name, env);
	env_save();
	return;
}

static int32_t hi_upg_upgrade_doublesystem_kernel(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag,
													uchar *image, uint mtd_name)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	struct hi_upg_info_s upg;
	char  part_name[32];

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	/* upgrade another Kernel */
	upg_flag = (HI_BOOT_MAIN == upg_flag) ? HI_BOOT_SLAVE : HI_BOOT_MAIN;

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("\nMulticase upgrade, continue to upgrade %s kernel ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	if (mtd_name)
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "fipa" : "fipb");
	else
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "kernela" : "kernelb");

	if (ret < 0)
		return HI_RET_FAIL;
	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;

	hi_upg_upgkernel_saveenv(upg_flag, &upg, mtd_name);
	return HI_RET_SUCC;
}

uint32_t hi_upg_upgrade_kernel(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uint32_t sys_type)
{
	int32_t ret;
	uint32_t offset = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;
	struct hi_upg_info_s upg;
	char  part_name[32];
	struct mtd_info *mtd = NULL;
	uint mtd_name = 0; // 0: kernel, 1: fip

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("Going to upgrade %s kernel ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	mtd = hi_get_mtd_using_name("kernela");
	if (IS_ERR_OR_NULL(mtd))
		mtd_name = 1;

	if (mtd_name)
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "fipa" : "fipb");
	else
		ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "kernela" : "kernelb");

	if (ret < 0)
		return HI_RET_FAIL;
	pr_err("kernel mtd device name: %s\n", part_name);

	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgkernel_saveenv(upg_flag, &upg, mtd_name);

	/* After dual system upgrade, handle multicast upgrade */
	if (sys_type == HI_UGP_DOUBLESYSTEM) {
		ret = hi_upg_upgrade_doublesystem_kernel(upg_ctx, upg_flag, image, mtd_name);
		if (ret < 0)
			return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

static void hi_upg_upgimage_saveenv(uint32_t upg_flag, struct hi_upg_info_s *upg)
{
	int32_t ret;
	char env_name[32];
	char env[256];

	if (upg_flag == HI_BOOT_MAIN)
		ret = strcpy_s(env_name, sizeof(env_name), "rootfsa");
	else
		ret = strcpy_s(env_name, sizeof(env_name), "rootfsb");

	if (ret != EOK)
		return;

	ret = strcpy_s(upg->file, HI_UPG_MAX_FILENAME, "rootfs.jffs2");
	if (ret != EOK)
		return;

	ret = snprintf_s(env, sizeof(env), sizeof(env) - 1,
					 " file=%s addr=0x%x fsize=0x%x len=0x%x", upg->file, upg->addr, upg->fsize, upg->len);
	if (ret < 0)
		return;

	env_set(env_name, env);
	env_save();
	return;
}

static int32_t hi_upg_upgrade_doublesystem_image(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uchar *image)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	struct hi_upg_info_s upg;
	char  part_name[32];

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	/* upgrade another rootfs */
	upg_flag = (upg_flag == HI_BOOT_MAIN) ? HI_BOOT_SLAVE : HI_BOOT_MAIN;

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("\nMulticase upgrade, continue to upgrade %s system ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "rootfsa" : "rootfsb");
	if (ret < 0)
		return HI_RET_FAIL;
	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgimage_saveenv(upg_flag, &upg);

	return HI_RET_SUCC;
}

uint32_t hi_upg_upgrade_image(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uint32_t sys_type)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;
	struct hi_upg_info_s upg;
	char  part_name[32];

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("Going to upgrade %s rootfs ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "rootfsa" : "rootfsb");
	if (ret < 0)
		return HI_RET_FAIL;
	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgimage_saveenv(upg_flag, &upg);

	if (sys_type == HI_UGP_DOUBLESYSTEM) {
		ret = hi_upg_upgrade_doublesystem_image(upg_ctx, upg_flag, image);
		if (ret < 0)
			return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

static void hi_upg_upgfwk_saveenv(uint32_t upg_flag, struct hi_upg_info_s *upg)
{
	int32_t ret;
	char env_name[32];
	char env[256];

	if (upg_flag == HI_BOOT_MAIN)
		ret = strcpy_s(env_name, sizeof(env_name), "fwka");
	else
		ret = strcpy_s(env_name, sizeof(env_name), "fwkb");

	if (ret != EOK)
		return;

	ret = strcpy_s(upg->file, HI_UPG_MAX_FILENAME, "fwk.jffs2");
	if (ret != EOK)
		return;

	ret = snprintf_s(env, sizeof(env), sizeof(env) - 1,
					 " file=%s addr=0x%x fsize=0x%x len=0x%x", upg->file, upg->addr, upg->fsize, upg->len);
	if (ret < 0)
		return;

	env_set(env_name, env);
	env_save();
	return;
}

static int32_t hi_upg_upgrade_doublefwk_image(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uchar *image)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	struct hi_upg_info_s upg;
	char  part_name[32];

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	/* upgrade another rootfs */
	upg_flag = (upg_flag == HI_BOOT_MAIN) ? HI_BOOT_SLAVE : HI_BOOT_MAIN;

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("\nMulticase upgrade, continue to upgrade %s fwk ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "fwka" : "fwkb");
	if (ret < 0)
		return HI_RET_FAIL;
	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgfwk_saveenv(upg_flag, &upg);

	return HI_RET_SUCC;
}

uint32_t hi_upg_upgrade_fwk(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag, uint32_t sys_type)
{
	int32_t ret;
	uint32_t offset     = 0;
	uint32_t erase_size = 0;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;
	struct hi_upg_info_s upg;
	char  part_name[32];

	(void)memset_s(&upg, sizeof(upg), 0, sizeof(upg));

	if (hi_upg_get_sysupginfo(upg_ctx->ini_section->item_list, upg_flag, &offset, &erase_size) != HI_RET_SUCC) {
		pr_err("%s, %d: get sysupginfo error !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}
	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("wsize %u esize %u, error !\n", write_size, erase_size);
		return HI_RET_FAIL;
	}
	pr_err("Going to upgrade %s fwk ...\n", (HI_BOOT_MAIN == upg_flag) ? "main" : "slave");

	ret = sprintf_s(part_name, sizeof(part_name), "%s", (HI_BOOT_MAIN == upg_flag) ? "fwka" : "fwkb");
	if (ret < 0)
		return HI_RET_FAIL;
	if (hi_upg_writeflash(part_name, image, offset, erase_size, write_size) != HI_RET_SUCC) {
		pr_err("%s,%d: Writing flash fail !\n", __FUNCTION__, __LINE__);
		return HI_RET_FAIL;
	}

	upg.addr = offset;
	upg.len = erase_size;
	upg.fsize = write_size;
	hi_upg_upgfwk_saveenv(upg_flag, &upg);

	if (sys_type == HI_UGP_DOUBLESYSTEM) {
		ret = hi_upg_upgrade_doublefwk_image(upg_ctx, upg_flag, image);
		if (ret < 0)
			return HI_RET_FAIL;
	}

	return HI_RET_SUCC;
}

static uint32_t hi_upg_savesubfile(struct hi_upg_ctx_st *upg_ctx, uint32_t upg_flag,
								  uint32_t sys_type, uint32_t pack_type)
{
	uint32_t offset;
	uint32_t erase_size;
	uint32_t write_size = upg_ctx->len;
	uchar *image = upg_ctx->image_buff;

	switch (pack_type) {
	case HI_UPG_TYPE_IMAGE_BIG_KERNEL:
	case HI_UPG_TYPE_IMAGE_BIG_BOOT:
		offset = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list, HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET);
		erase_size = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list, HI_UPG_INI_TYPE_KEY_SLAVE_LEN);
		break;
	case HI_UPG_TYPE_IMAGE_BOOT:
		return hi_upg_upgrade_boot(upg_ctx, upg_flag, sys_type);
	case HI_UPG_TYPE_IMAGE_KERNEL:
		return hi_upg_upgrade_kernel(upg_ctx, upg_flag, sys_type);
	case HI_UPG_TYPE_IMAGE_ROOTFS:
		return hi_upg_upgrade_image(upg_ctx, upg_flag, sys_type);
	case HI_UPG_TYPE_IMAGE_FWK:
		return hi_upg_upgrade_fwk(upg_ctx, upg_flag, sys_type);
	default:
		if (upg_flag == 0) {
			offset = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list, HI_UPG_INI_TYPE_KEY_MAIN_OFFSET);
			erase_size = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list, HI_UPG_INI_TYPE_KEY_MAIN_LEN);
		} else {
			offset = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list, HI_UPG_INI_TYPE_KEY_SLAVE_OFFSET);
			erase_size = hi_upg_get_section_value_by_key(upg_ctx->ini_section->item_list,
														 HI_UPG_INI_TYPE_KEY_SLAVE_LEN);
		}
		break;
	}

	if ((write_size == 0) || (erase_size < write_size)) {
		pr_err("error size, wsize %u esize %u!\n", write_size, erase_size);
		return HI_RET_NOTSUPPORT;
	}

	return hi_upg_writeflash(NULL, image, offset, erase_size, write_size);
}

static void hi_update_bootreg(uint32_t bootreg)
{
	ofnode sysctrl_node;
	ofnode sysenv_node;
	uintptr_t sysenv_base;
	uint32_t bootreg_offset;

	sysctrl_node = ofnode_by_compatible(ofnode_null(), "hsan,sysctrl");
	sysenv_base = ofnode_get_addr(sysctrl_node);

	sysenv_node = ofnode_by_compatible(ofnode_null(), "hsan,sysenv");
	if (!ofnode_valid(sysenv_node)) {
		pr_err("no sysenv_node exists, change bootflag only");
		return;
	}

	ofnode_read_u32(sysenv_node, "bootreg-offset", &bootreg_offset);
	hi_reg_write(sysenv_base + bootreg_offset, bootreg);
}

static uint32_t hi_upg_ini_obtainconfig(struct hi_upg_ini_file_st *upg_ini_file_read,
										uint32_t *sys_type, uint32_t *upg_flag, uint32_t *multi_type)
{
	struct hi_upg_ini_section_st *ini_section = NULL;
	char *global_type = NULL;
	char *buf = NULL;

	/* obtain system_type, if failed, dual system by default */
	ini_section = hi_upg_ini_getsectionbytype(upg_ini_file_read, HI_UPG_INI_SECTION_GLOBAL_TYPE);

	global_type = hi_upg_ini_getvalueinsection(ini_section, HI_UPG_INI_GLOBAL_KEY_DOUBLE_SYSTEM);
	if (global_type != NULL) {
		*sys_type = strtoul(global_type, NULL, DECIMAL_FORMAT);
		/* Dual system, ping-pong upgrade boot and image */
		if (*sys_type == HI_UGP_DOUBLESYSTEM) {
			/* obtain bootflag */
			buf = env_get("bootflag");
			if (buf == NULL) {
				hi_upg_ini_destroyinifile(upg_ini_file_read);
				return HI_RET_FAIL;
			}
			if (strncmp("b", buf, strlen("b")) == 0)
				*upg_flag = HI_BOOT_SLAVE;
		}
	} else {
		pr_err("global_type null default: %u\n", *upg_flag);
	}

	/* obtain multi_upg_start_type, if failed, boot from a by default */
	global_type = hi_upg_ini_getvalueinsection(ini_section, HI_UPG_INI_GLOBAL_KEY_MULTIUPGTYPE);
	if (global_type != NULL) {
		*multi_type = strtoul(global_type, NULL, DECIMAL_FORMAT);
		pr_err("global_type %s multi_type %x\n", global_type, *multi_type);
	} else {
		pr_err("global_type null default: %x\n", *multi_type);
	}
	return HI_RET_SUCC;
}

static uint32_t hi_upg_update_bootflag(uint32_t pack_type, uint32_t multi_type)
{
	uint32_t bootreg = HI_BOOTREG_A;
	uint32_t boot_flag   = HI_BOOT_MAIN;
	int32_t ret;
	char env[256];
	if (pack_type != HI_UPG_TYPE_IMAGE_BOOT) {
		/* multicast upgrade is successful, set bootflag according to multi_type */
		boot_flag = (multi_type == HI_BOOT_MULTI_MAIN) ? HI_BOOT_MAIN : HI_BOOT_SLAVE;
		if (pack_type == HI_UPG_TYPE_IMAGE_ROOTFS) {
			ret = snprintf_s(env, sizeof(env), sizeof(env) - 1, "%s", (boot_flag ? "b" : "a"));
			if (ret < 0)
				return HI_RET_FAIL;
			bootreg = boot_flag ? HI_BOOTREG_B : HI_BOOTREG_A;
		}
		if (pack_type == HI_UPG_TYPE_IMAGE_KERNEL) {
			ret = snprintf_s(env, sizeof(env), sizeof(env) - 1, "%s", (boot_flag ? "b" : "a"));
			if (ret < 0)
				return HI_RET_FAIL;
			bootreg = boot_flag ? HI_BOOTREG_B : HI_BOOTREG_A;
		}
		env_set("bootflag", env);
		env_save();
		hi_update_bootreg(bootreg);
		pr_err("save bootflag %s bootreg %x\n", env, bootreg);
	}
	return HI_RET_SUCC;
}

static uint32_t hi_upg_parseupgheader(uchar *image, uint32_t len, struct hi_upg_file_st **pkg_list,
									  struct hi_upg_ini_file_st **upg_ini_file_read)
{
	uint32_t ret;
	struct hi_upg_subfile_st *upg_ini_file = NULL;

	ret = hi_upg_parsepkgfileheader(image, len, pkg_list);
	if (ret != HI_RET_SUCC)
		return ret;
	pr_err("Parse Pkg Head Ok.\n");

	upg_ini_file = hi_upg_getsubfilebytype(HI_UPG_TYPE_CFG_INI, *pkg_list);
	if (upg_ini_file == NULL) {
		hi_upg_destroyupgfile(*pkg_list);
		return HI_RET_FAIL;
	}
	ret = hi_upg_ini_parseinifile(image + upg_ini_file->pkg_offset, upg_ini_file->pkg_len, upg_ini_file_read);
	if (ret != HI_RET_SUCC) {
		hi_upg_destroyupgfile(*pkg_list);
		return HI_RET_FAIL;
	}
	pr_err("Parse Ini File Ok.\n");

	return HI_RET_SUCC;
}

static uint32_t hi_upg_saveimage(uchar *image, uint32_t len)
{
	uint32_t ret;
	uint32_t upg_flag    = HI_BOOT_MAIN;
	uint32_t pack_type;
	uint32_t sys_type    = HI_UGP_DOUBLESYSTEM;
	uint32_t multi_type  = HI_BOOT_MULTI_MAIN;

	struct hi_upg_ctx_st         upg_ctx;
	struct hi_upg_subfile_st     *sub_file          = NULL;
	struct hi_upg_ini_file_st    *upg_ini_file_read = NULL;

	(void)memset_s(&upg_ctx, sizeof(upg_ctx), 0, sizeof(upg_ctx));

	ret = hi_upg_parseupgheader(image, len, &upg_ctx.pkg_list, &upg_ini_file_read);
	if (ret != HI_RET_SUCC)
		return HI_RET_FAIL;

	ret = hi_upg_ini_obtainconfig(upg_ini_file_read, &sys_type, &upg_flag, &multi_type);
	if (ret != HI_RET_SUCC) {
		hi_upg_destroyupgfile(upg_ctx.pkg_list);
		return HI_RET_FAIL;
	}

	sub_file = upg_ctx.pkg_list->sub_files;
	while (sub_file != NULL) {
		if (sub_file->pkg_type == HI_UPG_TYPE_CFG_INI) {
			sub_file = sub_file->next;
			continue;
		}
		upg_ctx.ini_section = hi_upg_ini_getsectionbytype(upg_ini_file_read, sub_file->pkg_type);
		if (upg_ctx.ini_section == NULL) {
			pr_err("Unknown Sub file 0x%x error \n", sub_file->pkg_type);
			sub_file = sub_file->next;
			continue;
		}
		pr_err("\nProc Sub file Type 0x%x Systype %u Flag %u.\n", sub_file->pkg_type, sys_type, upg_flag);

		upg_ctx.pkg_list->sub_files->pkg_type = sub_file->pkg_type;
		upg_ctx.image_buff = image + sub_file->pkg_offset;
		upg_ctx.len        = sub_file->pkg_len;
		upg_ctx.version    = sub_file->version;
		pack_type          = sub_file->pkg_type;

		ret = hi_upg_savesubfile(&upg_ctx, upg_flag, sys_type, pack_type);
		if (ret != HI_RET_SUCC)
			pr_err("Upgrade Sub file 0x%x error. 0x%x\n", sub_file->pkg_type, ret);

		ret = hi_upg_update_bootflag(pack_type, multi_type);
		if (ret != HI_RET_SUCC)
			pr_err("Update bootflag error.\n");

		sub_file = sub_file->next;
	}

	hi_upg_ini_destroyinifile(upg_ini_file_read);
	hi_upg_destroyupgfile(upg_ctx.pkg_list);
	hi_upg_destroyupgmap();
	return HI_RET_SUCC;
}

uint32_t hi_mupg_reset(void)
{
	if (g_multi_upg.upg_map != NULL)
		(void)memset_s(g_multi_upg.upg_map, HI_UPG_MAP_LEN, 0, HI_UPG_MAP_LEN);
	return HI_RET_SUCC;
}

static int32_t hi_upg_check_upghdr(struct hi_multi_upg_hdr_s upg_hdr)
{
	if (upg_hdr.sn == 0)
		return INVALID_PKT_SN;

	if (strcmp((char *)upg_hdr.hw_exclusive, HI_MUPG_STRING)) {
		/*
		 * Illegal multicast packet format, set the state back to HI_MUPG_IDLE
		 * Prevent being stuck in multicast upgrade under the condition of large flow data
		 */
		g_multi_upg.status = HI_MUPG_IDLE;
		return INVALID_PKT_FORMAT;
	}

	/* receive first pkt, record file size and block size */
	if (g_multi_upg.recv_flag == 0) {
		/* load file is changed, need to restart */
		if (g_multi_upg.image_size != upg_hdr.image_size || g_multi_upg.blk_size != upg_hdr.blk_size)
			hi_mupg_reset();
		hi_mupg_start(upg_hdr.image_size, upg_hdr.blk_size);
		printf("upg image_size %u blk_size %u\n", upg_hdr.image_size, upg_hdr.blk_size);
	} else {
		/* check file size and block size */
		if (g_multi_upg.image_size != upg_hdr.image_size) {
			pr_err("\nmulti upg image size err %u", upg_hdr.image_size);
			return INVALID_PKT_IMAGE_SIZE;
		}
		if (g_multi_upg.blk_size > upg_hdr.blk_size) {
			pr_err("\nmulti upg blk size err %u", upg_hdr.blk_size);
			return INVALID_PKT_BLK_SIZE;
		}
	}
	return HI_RET_SUCC;
}

static void multiupg_handler(uchar *pkt, unsigned dest, struct in_addr sip, unsigned src, unsigned len)
{
	uint32_t offset, vld_data_sn, ret;
	struct hi_multi_upg_hdr_s upg_hdr;

	if (len < HI_MUPG_HEADLEN) {
		g_invalid_pkt = INVALID_PKT_LEN;
		return;
	}

	if (g_multi_upg.upg_finish)
		return;

	hi_mupg_get_hdr(pkt, &upg_hdr);

	g_invalid_pkt = hi_upg_check_upghdr(upg_hdr);
	if (g_invalid_pkt != HI_RET_SUCC)
		return;

	if ((upg_hdr.sn != g_multi_upg.mupg_last_sn + 1) && (g_multi_upg.mupg_last_sn != 0))
		pr_err("\nsn drop %u -> %u\n", g_multi_upg.mupg_last_sn, upg_hdr.sn);

	g_multi_upg.mupg_last_sn = upg_hdr.sn;

	vld_data_sn = upg_hdr.sn - 1;

	if (hi_mupg_test_bit(g_multi_upg.upg_map, vld_data_sn))
		return;

	hi_mupg_set_bit(g_multi_upg.upg_map, vld_data_sn);

	offset = g_multi_upg.blk_size * vld_data_sn;

	if (offset >= upg_hdr.image_size) {
		g_invalid_pkt = INVALID_PKT_OFFSET;
		return;
	}

	g_multi_upg.recv_cnt++;
	if ((g_multi_upg.recv_cnt & 0xFF) == 0)
		pr_err("*");

	ret = (uint32_t)memcpy_s(g_multi_upg.load_addr + offset, g_multi_upg.blk_size, (void *)(pkt + HI_MUPG_HEADLEN),
				   g_multi_upg.blk_size);
	if (ret != EOK)
		return;
	g_multi_upg.load_size += g_multi_upg.blk_size;

	if (upg_hdr.sn % DEBUG_SN_PRINT == 0)
		printf ("sn %u size %u\n", upg_hdr.sn, g_multi_upg.load_size);

	if (g_multi_upg.load_size >= g_multi_upg.image_size) {
		g_multi_upg.upg_finish = 1;
		pr_err("\nmulti update finished %llu\n", get_ticks());

		/* write flash */
		ret = hi_upg_saveimage((uchar *)g_multi_upg.load_addr, g_multi_upg.image_size);
		if (ret != HI_RET_SUCC) {
			hi_upg_destroyupgmap();
			pr_err("get flashinfo error %x!\n", ret);
			return;
		}

		/* set finish status */
		g_multi_upg.status = HI_MUPG_DONE;
		pr_err("\nMulticast Upgrade succeed ! Please reboot system manually\n");
	}
	return;
}

static void multiupg_timeout_handler(void)
{
	if (g_multi_upg.mupg_last_sn == 0) {
		eth_halt();
		net_set_state(NETLOOP_FAIL);
		hi_upg_destroyupgmap();
	}

	return;
}

void multiupg_start(void)
{
	char *buf = NULL;
	pr_err("multiupg detect\n");
	/* init upg_map, 88M */
	(void)memset_s(&g_multi_upg, sizeof(g_multi_upg), 0, sizeof(g_multi_upg));

	g_multi_upg.upg_map = malloc(HI_UPG_MAP_LEN);
	if (g_multi_upg.upg_map == NULL)
		return;
	(void)memset_s(g_multi_upg.upg_map, HI_UPG_MAP_LEN, 0, HI_UPG_MAP_LEN);

	buf = env_get("bootdelay");
	if (buf != NULL) {
		timeout_ms = strtoul(buf, 0, HEXADECIMAL_FORMAT) * HI_UPG_SEC_MILLISEC;
		pr_err("bootdelay is %lu\n", timeout_ms);
	} else {
		pr_err("bootdelay is null, use default %lu\n", timeout_ms);
	}

	net_set_timeout_handler(timeout_ms, multiupg_timeout_handler);
	net_set_udp_handler(multiupg_handler);

	return;
}
