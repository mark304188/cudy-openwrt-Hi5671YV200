/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2010-2020. All rights reserved.
 * Description: qspi header
 * Author: hsan
 * Create: 2010-11-20
 * History: 2020-11-20 code init
 */

#ifndef __HI_QSPI_H__
#define __HI_QSPI_H__

#include <hi_comdef.h>
#include <hi_types.h>

#define HI_CMD_INSTR_AND_ADDR           0x2
#define HI_QSPI_DEFAULT_BAUD_RATE       500000
#define HI_QSPI_DEFAULT_VAL             0x0
#define HI_QSPI_ENABLE                  0x1
#define HI_QSPI_DISABLE                 0x0

enum hi_qspi_mode {
	HI_QSPI_MASTER = 0, /* master mode */
	HI_QSPI_SLAVE /* slave mode (not supported currently) */
};

enum hi_qspi_clock_polarity {
	HI_QSPI_CLOCK_POLARITY_LOW = 0, /* data is sampled on the first clock edge */
	HI_QSPI_CLOCK_POLARITY_HIGH /* data is sampled on the second clock edge */
};

enum hi_qspi_clock_phase {
	HI_QSPI_CLOCK_PHASE_1EDGE = 0, /* when the qspi bus is idle, the output clock is low */
	HI_QSPI_CLOCK_PHASE_2EDGE /* when the qspi bus is idle, the output clock is high */
};

/* qspi slave dev number */
enum hi_qspi_sel {
	HI_QSPI_SEL_0 = 0,
	HI_QSPI_SEL_1,
	HI_QSPI_SEL_2
};

/* frame length */
enum hi_qspi_frame_length {
	HI_QSPI_FRAME_LENGTH_4_BIT = 3,
	HI_QSPI_FRAME_LENGTH_8_BIT = 7,
	HI_QSPI_FRAME_LENGTH_16_BIT = 15,
	HI_QSPI_FRAME_LENGTH_32_BIT = 31
};

/* address length */
enum hi_qspi_addr_len {
	HI_QSPI_ADDR_LEN_0 = 0,
	HI_QSPI_ADDR_LEN_1, /* 4 bit */
	HI_QSPI_ADDR_LEN_2,
	HI_QSPI_ADDR_LEN_3,
	HI_QSPI_ADDR_LEN_4,
	HI_QSPI_ADDR_LEN_5,
	HI_QSPI_ADDR_LEN_6, /* 24 bit */
	HI_QSPI_ADDR_LEN_7,
	HI_QSPI_ADDR_LEN_8,
	HI_QSPI_ADDR_LEN_9,
	HI_QSPI_ADDR_LEN_10,
	HI_QSPI_ADDR_LEN_11,
	HI_QSPI_ADDR_LEN_12,
	HI_QSPI_ADDR_LEN_13,
	HI_QSPI_ADDR_LEN_14 /* 56 bit */
};

/* wait cycles */
enum hi_qspi_wait_cycles {
	HI_QSPI_WAIT_CYCLES_NUM_0 = 0,
	HI_QSPI_WAIT_CYCLES_NUM_8 = 8,
	HI_QSPI_WAIT_CYCLES_NUM_16 = 16,
	HI_QSPI_WAIT_CYCLES_NUM_24 = 24,
	HI_QSPI_WAIT_CYCLES_NUM_31 = 31
};

enum hi_qspi_inst_len {
	HI_QSPI_INST_LEN_0 = 0,
	HI_QSPI_INST_LEN_1, /* 4 bit */
	HI_QSPI_INST_LEN_2, /* 8 bit */
	HI_QSPI_INST_LEN_3 /* 16 bit */
};

enum hi_qspi_trans_type {
	HI_QSPI_TRANS_TYPE_0 = 0,
	HI_QSPI_TRANS_TYPE_1,
	HI_QSPI_TRANS_TYPE_2,
	HI_QSPI_TRANS_TYPE_3
};

enum hi_qspi_frame_format {
	HI_QSPI_MOTOR_SPI_STD = 0, /* Motorola standard spi frame format */
	HI_QSPI_MOTOR_SPI_DUAL, /* Motorola dual spi frame format */
	HI_QSPI_MOTOR_SPI_QUAD, /* Motorola quad spi frame format */
	HI_QSPI_MOTOR_SPI_OCTAL, /* Motorola octal spi frame format */
	HI_QSPI_TI_SSP, /* TI SSP frame format */
	HI_QSPI_NATIONAL_MOCROWIRE /* National Motorola frame format */
};

struct hi_qspi_data {
	uint32_t index;
	uint8_t *tx_data;
	uint8_t *rx_data;
	uint32_t txlen;
	uint32_t rxlen;
};

struct hi_qspi_attr {
	uint32_t index;
	uint32_t enable;
	enum hi_qspi_mode mode;
	enum hi_qspi_sel sel;
	uint32_t rate;
	enum hi_qspi_clock_phase phase;
	enum hi_qspi_clock_polarity polarity;
	uint32_t frame_len;
	enum hi_qspi_frame_format frame_format;
	uint32_t wait_cycles;
	enum hi_qspi_inst_len inst_len;
	enum hi_qspi_addr_len addr_len;
	enum hi_qspi_trans_type type;
};

int32_t hi_qspi_drv_register(void);
uint32_t hi_qspi_transmit_receive(struct hi_qspi_data *data);
uint32_t hi_qspi_transmit(struct hi_qspi_data data);
uint32_t hi_qspi_receive(struct hi_qspi_data data);
uint32_t hi_qspi_get_attr(struct hi_qspi_attr *attr);
uint32_t hi_qspi_set_attr(struct hi_qspi_attr attr);
#endif /* __HI_QSPI_H__ */
