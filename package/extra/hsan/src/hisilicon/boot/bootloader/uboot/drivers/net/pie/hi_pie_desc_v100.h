/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2020-2020. All rights reserved.
 * Description: pie header
 * Author: hsan
 * Create: 2020-11-10
 * History: 2020-11-10 code init
 */

#ifndef HI_PIE_DESC_V100_H
#define HI_PIE_DESC_V100_H

#include <common.h>

#define PIE_DESC_OWN_BY_NIC 1
#define PIE_DESC_OWN_BY_CPU 0

/* tx descriptor */
struct hi_pie_tx_desc {
	/* W0 */
	__le32 len : 16;
	__le32 rsv0 : 10;
	__le32 dd : 1;
	__le32 info_ext : 2;
	__le32 dtype : 3;

	/* W1 */
	__le32 buffer_addr;

	/* W2 */
	__le32 rsv1;

	/* W3 */
	__le32 rsv2;
};

/* rx descriptor */
struct hi_pie_rx_desc {
	/* W0 */
	__le32 len : 16;
	__le32 rsv0 : 10;
	__le32 dd : 1;
	__le32 rsv1 : 5;

	/* W1 */
	__le32 buffer_addr;

	/* W2 */
	__le32 rsv2;

	/* W3 */
	__le32 rsv3;
};

#endif
