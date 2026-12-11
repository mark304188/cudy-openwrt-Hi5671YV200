/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of error code definition.
 * Author: HSAN
 * Create: 2021/12/20
*/

#ifndef HI_ERRNO_H
#define HI_ERRNO_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

enum hi_err {
	HI_RET_SUCC	= 0,		 /* Success */
	HI_RET_FAIL	= 0x70000000,		 /* Failure */
	HI_RET_BUSY	= (HI_RET_FAIL | 0x80),	 /* Busy */
	HI_RET_FULL	= (HI_RET_FAIL | 0x81),	 /* Full */
	HI_RET_TMO	= (HI_RET_FAIL | 0x82),	 /* Timeout */
	HI_RET_INV_PARM	= (HI_RET_FAIL | 0x83),	 /* Invalid parameter */
	HI_RET_NULL_PTR	= (HI_RET_FAIL | 0x84),	 /* Null pointer */

	/* Delete below macros one by one */
	/* The chip does not support this function */
	HI_RET_CHIP_NOT_SUPPORTED = (HI_RET_FAIL | 0x01),
	/* The chip number is incorrect. */
	HI_RET_CHIP_ID_ERROR = (HI_RET_FAIL | 0x02),
	/* CRC error */
	HI_RET_CRC_ERR = (HI_RET_FAIL | 0x03),
	/* The device is busy */
	HI_RET_DEVBUSY = (HI_RET_FAIL | 0x04),
	/* The returned device is empty */
	HI_RET_DEVEMPTY = (HI_RET_FAIL | 0x05),
	/* Return device full */
	HI_RET_DEVFULL = (HI_RET_FAIL | 0x06),
	/* Returning the device timed out */
	HI_RET_DEVTIMEOUT = (HI_RET_FAIL | 0x07),
	/* The device is not enabled */
	HI_RET_DEVCLOSE = (HI_RET_FAIL | 0x08),
	/* Failed to open the file */
	HI_RET_FILE_OPEN_FAIL = (HI_RET_FAIL | 0x09),
	/* Error closing file */
	HI_RET_FILE_CLOSE_FAIL = (HI_RET_FAIL | 0x0A),
	/* Failed to read the file */
	HI_RET_FILE_READ_FAIL = (HI_RET_FAIL | 0x0B),
	/* File writing error */
	HI_RET_FILE_WRITE_FAIL = (HI_RET_FAIL | 0x0C),
	/* Initialization failed */
	HI_RET_INIT_FAIL = (HI_RET_FAIL | 0x0D),
	/* The returned item does not exist */
	HI_RET_ITEM_NOTEXIST = (HI_RET_FAIL | 0x0E),
	/* The returned item already exists */
	HI_RET_ITEM_EXIST = (HI_RET_FAIL | 0x0F),
	/* The returned item table is full */
	HI_RET_ITEM_FULL = (HI_RET_FAIL | 0x10),
	/* The returned item entry is abnormal */
	HI_RET_ITEM_EXCEPT = (HI_RET_FAIL | 0x11),
	/* Invalid parameter returned */
	HI_RET_INVALID_PARA = (HI_RET_FAIL | 0x12),
	/* Incorrect state */
	HI_RET_INVALID_STATE = (HI_RET_FAIL | 0x13),
	/* Invalid VLAN ID */
	HI_RET_INVALID_VLAN_ID = (HI_RET_FAIL | 0x14),
	/* The priority type is incorrect */
	HI_RET_INVALID_PRIORITY_TYPE = (HI_RET_FAIL | 0x15),
	/* Invalid MAC address aging time */
	HI_RET_INVALID_MAC_AGE_TIME = (HI_RET_FAIL | 0x16),
	/* Invalid number of learned MAC addresses */
	HI_RET_INVALID_MAC_LEARN_LIMIT = (HI_RET_FAIL | 0x17),
	/* Invalid MAC address */
	HI_RET_INVALID_MAC_ADDR = (HI_RET_FAIL | 0x18),
	/* The port tag type is incorrect */
	HI_RET_INVALID_PORT_TAG_MODE = (HI_RET_FAIL | 0x19),
	/* Bad address */
	HI_RET_INVALID_ADDR = (HI_RET_FAIL | 0x1A),
	/* Failed to allocate memory */
	HI_RET_MALLOC_FAIL = (HI_RET_FAIL | 0x1B),
	/* Failed to release the memory */
	HI_RET_MFREE_FAIL = (HI_RET_FAIL | 0x1C),
	/* Unknown message type */
	HI_RET_MSG_UNKNOWN = (HI_RET_FAIL | 0x1D),
	/* The length of the received message is incorrect */
	HI_RET_MSG_RCV_ERRSIZE = (HI_RET_FAIL | 0x1E),
	/* Returns the input null pointer */
	HI_RET_NULLPTR = (HI_RET_FAIL | 0x1F),
	/* Return Unsupported */
	HI_RET_NOTSUPPORT = (HI_RET_FAIL | 0x20),
	/* Return out of system range */
	HI_RET_OUTRANG = (HI_RET_FAIL | 0x21),
	/* Failed to write the register */
	HI_RET_REG_WRITE_ERR = (HI_RET_FAIL | 0x22),
	/* Failed to read the register */
	HI_RET_REG_READ_ERR = (HI_RET_FAIL | 0x23),
	/* Repeat operation */
	HI_RET_REPEAT_OPER = (HI_RET_FAIL | 0x24),
	/* Failed to invoke the system */
	HI_RET_SYS_CALLFAIL = (HI_RET_FAIL | 0x25),
	/* Execution failed */
	HI_RET_SYS_EXCEPTION = (HI_RET_FAIL | 0x26),
	/* Waiting for signal return */
	HI_RET_SIGNAL = (HI_RET_FAIL | 0x27),
	/* Sending timeout */
	HI_RET_TIMEOUT = (HI_RET_FAIL | 0x28),
	/* Failed to create the timer */
	HI_RET_TIMER_CREATE_FAIL = (HI_RET_FAIL | 0x29),
	/* table full */
	HI_RET_TABLE_FULL = (HI_RET_FAIL | 0x2A),
	/* The table already exists */
	HI_RET_TABLE_EXIST = (HI_RET_FAIL | 0x2B),
	/* The table does not exist */
	HI_RET_TABLE_NOTEXIST = (HI_RET_FAIL | 0x2C),
	/* The expected item entry is abnormal */
	HI_RET_TABLE_EXCEPT = (HI_RET_FAIL | 0x2D),
	/* Not initialized */
	HI_RET_UNINIT = (HI_RET_FAIL | 0x2E),
	/* Initialized */
	HI_RET_ALREADYINIT = (HI_RET_FAIL | 0x2F),
	/* Return Not Enabled or Activated */
	HI_RET_UNACTIVE = (HI_RET_FAIL | 0x30),
	/* Failed to create the process */
	HI_RET_FORKFAIL = (HI_RET_FAIL | 0x31),
	/* Return Not Found */
	HI_RET_NOTFIND = (HI_RET_FAIL | 0x32),
	/* Return Unexpected Exception */
	HI_RET_UNEXCEPT = (HI_RET_FAIL | 0x33),
	/* Expected return is not empty */
	HI_RET_NOTEMPTY = (HI_RET_FAIL | 0x34),
	/* Failed to create the thread */
	HI_RET_THREAD_CREATE_FAIL = (HI_RET_FAIL | 0x35),
	/* Return Operation Termination */
	HI_RET_STOP = (HI_RET_FAIL | 0X37),
	/* Mem copy failed */
	HI_RET_MEMCPY_FAIL = (HI_RET_FAIL | 0x38),
};

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_ERRNO_H */
