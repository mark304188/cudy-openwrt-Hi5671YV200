/*
 * Copyright: Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2024-2024. All rights reserved.
 * Description: led pwm framework header
 * Author: hsan
 * Create: 2024-12-13
 * History: Init
 */
#ifndef __HI_LEDPWM_H__
#define __HI_LEDPWM_H__

#include <common.h>
#include <dm.h>

struct ledpwm_chip;
#define STEPTABLE_LEN 64
#define MAX_STEPSIZE 63
#define LOOP_MODE_NAME "loop"
#define HOLD_LOW_MODE_NAME "hold_low"
#define HOLD_HIGH_MODE_NAME "hold_high"
#define NORMAL_POLARITY_NAME "normal"
#define INVERSED_POLARITY_NAME "inversed"
#define UNKNOWN_NAME "unknown"

enum ledpwm_en {
	LEDPWM_DISABLE,
	LEDPWM_ENABLE,
};

enum ledpwm_mode {
	LOOP_MODE = 0,
	HOLD_LOW_MODE,
	HOLD_HIGH_MODE,
};

enum ledpwm_polarity {
	LEDPWM_POLARITY_NORMAL,
	LEDPWM_POLARITY_INVERSED,
};

enum ledpwm_oen_dis {
	LEDPWM_OEN_DIS_DISABLE,
	LEDPWM_OEB_DIS_ENABLE,
};

struct ledpwm_state {
	uint32_t stepsize;
	uint32_t polarity;
	uint8_t steptable[STEPTABLE_LEN];
	uint32_t mode;
	uint32_t enabled;
};

struct ledpwm_device {
	const char *label;
	unsigned long flags;
	uint32_t hw_id;
	struct ledpwm_chip *chip;
	void *chip_data;
	struct ledpwm_state state;
};

struct ledpwm_ops {
	int (*request)(struct ledpwm_chip *chip, struct ledpwm_device *pwm);
	void (*free)(struct ledpwm_chip *chip, struct ledpwm_device *pwm);
	int (*apply)(struct ledpwm_chip *chip, struct ledpwm_device *pwm, struct ledpwm_state *state);
	struct module *owner;
};


struct ledpwm_chip {
	const char *label;
	struct udevice *dev;
	struct list_head list;
	const struct ledpwm_ops *ops;
	uint32_t nledpwm;
	struct ledpwm_device *ledpwms;
};

struct hi_ledpwm_ctrl {
	struct ledpwm_chip chip;
	struct clk *clk;
	struct reset_ctl *rst;
	void __iomem *cfg_base;
	void __iomem *steptable_base;
};

int ledpwm_add_chip(struct ledpwm_chip *chip);

/* consumer api */
struct ledpwm_device *ledpwm_get_device(uint32_t chip_id, uint32_t channel_id);
struct ledpwm_state ledpwm_get_state(struct ledpwm_device *ledpwm);
int ledpwm_apply_state(struct ledpwm_device *ledpwm, struct ledpwm_state *state);
int ledpwm_config(struct ledpwm_device *ledpwm, int stepsize, uint8_t *steptable, enum ledpwm_mode mode);
int ledpwm_set_polarity(struct ledpwm_device *ledpwm, enum ledpwm_polarity polarity);
int ledpwm_enable(struct ledpwm_device *ledpwm);
int ledpwm_disable(struct ledpwm_device *ledpwm);

#endif
