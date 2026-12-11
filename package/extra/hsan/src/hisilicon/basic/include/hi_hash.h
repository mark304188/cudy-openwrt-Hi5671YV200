/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of hash operation definition and APIs.
 * Author:  HSAN
 * Create: 2021/12/20
*/

#ifndef HI_HASH_H
#define HI_HASH_H

#include "hi_types.h"
#include "hi_list.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct hi_hash_head_s {
	uint32_t hashsize;
	uint32_t currnum;
	void *matchcallback;
	void *comparecallback;
	void *freekeycallback;
	void *freedatacallback;
	void *hashitems;
};

struct hi_hash_item_s {
	struct hi_list_head listhead;
	void *keyobject;
	void *dataobject;
};

typedef uint32_t (*hi_hash_matchcallback)(void *keyobject);

typedef uint32_t (*hi_hash_comparecallback)(void *keyobject1,
	void *keyobject2);

typedef void (*hi_hash_freecallback)(void *object);

typedef void (*hi_hash_dump_displaycallback)(uint32_t indx,
	uint32_t conflictindx, void *key, void *data);

typedef void (*hi_hash_dump_single_callback)(void *data, uint32_t *data1,
	uint32_t *data2);

typedef void (*hi_hash_dump_sum_callback)(uint32_t indx,
	uint32_t conflictindx, uint32_t data1, uint32_t data2);

uint32_t hi_hash_init(struct hi_hash_head_s *hash, void **hashtable);

uint32_t hi_hash_free(void **hashtable);

uint32_t hi_hash_insert(struct hi_hash_head_s *hashtable, void *keyobject,
	void *dataobject);

uint32_t hi_hash_remove(struct hi_hash_head_s *hashtable, void *keyobject);

uint32_t hi_hash_find(struct hi_hash_head_s *hashtable, void *keyobject,
	void **dataobject);

uint32_t hi_hash_dump(void *hashtable);

uint32_t hi_hash_dump_display(void *hashtable, const void *callback);

uint32_t hi_hash_fastfind(struct hi_hash_head_s *hashtable, void *keyobject,
	void **dataobject);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* HI_HASH_H */
