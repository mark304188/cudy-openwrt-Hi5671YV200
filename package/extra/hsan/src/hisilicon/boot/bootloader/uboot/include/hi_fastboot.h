/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: fastboot getvar cmd
 * Author: hsan
 * Create: 2020-01-28
 * History: 2021-01-28 coding
 */

#ifndef __HI_FASTBOOT_H__
#define __HI_FASTBOOT_H__

#include <hi_types.h>

struct param {
	ulong addr;
	ulong length;
	const void *buf;
	char *cmd_addr;
};

struct hi_part_info {
	char *name;
	size_t length;
};

void getvar_read(char *cmd_parameter, char *response);
void getvar_write(char *cmd_parameter, char *response);

void hi_fastboot_write_flash(char *cmd, void *download_buffer, u32 download_bytes, char *response);
void hi_fastboot_erase_flash(char *cmd, char *response);
int32_t hi_fb_look_up_part(char *partname, struct hi_part_info *part);

#endif /* __HI_FASTBOOT_H__ */
