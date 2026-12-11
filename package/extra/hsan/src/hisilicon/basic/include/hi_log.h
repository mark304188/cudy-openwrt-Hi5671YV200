/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of log module.
 * Author: HSAN
 * Create: 2021-06-01
 * History: 2021-06-01 HSAN Init.
 */
#ifndef HI_LOG_H
#define HI_LOG_H

/* According to the company's recommendations,
 * the basic log system is not applicable.
 */
#ifndef CONFIG_HI_MODULE
#include "hi_types.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

/*
 * Add module name by redefine hi_log_fmt, for example:
 * #define hi_log_fmt(fmt) "[I2C]" fmt
 */
#ifndef hi_log_fmt
#define hi_log_fmt(fmt) fmt
#endif

enum hi_log_level {
	HI_LOG_LEVEL_CRIT = 0,
	HI_LOG_LEVEL_ERR,
	HI_LOG_LEVEL_WARN,
	HI_LOG_LEVEL_INFO,
	HI_LOG_LEVEL_DEBUG,
	HI_LOG_LEVEL_MAX,
};

struct hi_log_attr {
	uint32_t con_en;
	uint32_t mem_en;
	uint32_t level;
};

#define hi_printflike(fmtarg, firstvararg) \
		__attribute__((__format__ (__printf__, fmtarg, firstvararg)))

int hi_log_print(enum hi_log_level level, const char *fmt, ...) hi_printflike(2, 3);

#define hi_log_crit(fmt, ...) hi_log_print(HI_LOG_LEVEL_CRIT, hi_log_fmt(fmt), ##__VA_ARGS__)
#define hi_log_err(fmt, ...)  hi_log_print(HI_LOG_LEVEL_ERR, hi_log_fmt(fmt), ##__VA_ARGS__)
#define hi_log_warn(fmt, ...) hi_log_print(HI_LOG_LEVEL_WARN, hi_log_fmt(fmt), ##__VA_ARGS__)
#define hi_log_info(fmt, ...) hi_log_print(HI_LOG_LEVEL_INFO, hi_log_fmt(fmt), ##__VA_ARGS__)

#ifdef DEBUG
#define hi_log_debug(fmt, ...) hi_log_print(HI_LOG_LEVEL_DEBUG, hi_log_fmt(fmt), ##__VA_ARGS__)
#else
#define hi_log_debug(fmt, ...)
#endif

uint32_t hi_log_set_attr(struct hi_log_attr *attr);
uint32_t hi_log_get_attr(struct hi_log_attr *attr);
void hi_log_dump(void);
void hi_log_clean_store(void);
void hi_log_init(uintptr_t base, size_t size);
void hi_log_exit(void);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* CONFIG_HI_MODULE */

#endif /* HI_LOG_H */
