/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022-2022. All rights reserved.
 * Description: dfx api
 */

#ifndef HI_DFX_H
#define HI_DFX_H

#include <linux/netdevice.h>
#include "hi_types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct hi_dfx_info {
	char *system;
	char *module;
	char *cmd;
	void *data;
	void (*show)(void *data);
	void (*write)(const char *str, void *data);
};

#define HI_MLOG_LV_NONE 0
#define HI_MLOG_LV_FATAL 1
#define HI_MLOG_LV_ERROR 2
#define HI_MLOG_LV_WARN 4
#define HI_MLOG_LV_INFO 8
#define HI_MLOG_LV_DFX (1 << 31)

int32_t hi_dfx_register(struct hi_dfx_info *info);
void hi_dfx_unregister(char *system, char *module);
void hi_dfx_unregister_cmd(char *system, char *module, char *cmd);
void hi_dfx_print(const char *format, ...);
void hi_mlog_print(char *module, uint32_t level, char *fmt, ...);

struct hi_dfx_ndev_attr {
	struct net_device *ndev;
	uint32_t pkt_len;
	uint32_t pkt_cnt;
	uint32_t total_cnt;
	uint32_t error_cnt;
};

struct hi_dfx_ndev {
	struct list_head list;

	struct net_device *ndev;
	int32_t (*diag_rx)(struct hi_dfx_ndev_attr *attr);
	int32_t (*diag_tx)(struct hi_dfx_ndev_attr *attr);
	int32_t (*get_rx_cnt)(struct hi_dfx_ndev_attr *attr);
	int32_t (*get_tx_cnt)(struct hi_dfx_ndev_attr *attr);
};

void hi_dfx_ndev_register(struct hi_dfx_ndev *attr);
void hi_dfx_ndev_unregister(struct hi_dfx_ndev *attr);

struct hi_dfx_lsw_attr {
	uint64_t igr_bitmap;
	uint64_t egr_bitmap;

	char *name;
	uint32_t in_port_cnt;
	uint32_t in_total_cnt;
	uint32_t out_port_cnt;
	uint32_t out_total_cnt;
};

struct hi_dfx_lsw {
	struct list_head list;
	char *name;
	int32_t index;
	int32_t (*get_cnt)(struct hi_dfx_lsw_attr *attr);
};

void hi_dfx_lsw_register(struct hi_dfx_lsw *attr);
void hi_dfx_lsw_unregister(struct hi_dfx_lsw *attr);

/* API */
struct hi_dfx_ndev *hi_dfx_get_ndev_ops(struct net_device *ndev);
struct hi_dfx_lsw *hi_dfx_get_lsw_ops(uint32_t index);

#ifdef __cplusplus
}
#endif

#endif /* HI_DFX_H */
