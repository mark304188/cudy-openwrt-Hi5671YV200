/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2021-2022. All rights reserved.
 * Description: Header file of list operation definition and APIs.
 * Author:  HSAN
 * Create: 2021/12/20
*/

#ifndef __HI_LIST_H__
#define __HI_LIST_H__

#include "hi_types.h"
#include "hi_comdef.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

struct hi_list_head {
	struct hi_list_head *next, *prev;
};

#define hi_list_init_head(ptr) \
	do {                       \
		(ptr)->next = (ptr);   \
		(ptr)->prev = (ptr);   \
	} while (0)

#define hi_list_for_each_safe(pos, n, head)                \
	for ((pos) = (head)->next, (n) = (pos)->next; (pos) != (head); \
	     (pos) = (n), (n) = (pos)->next)

#define hi_list_for_each_safe_init(pos, n, head, cur)     \
	for ((pos) = (cur)->next, (n) = (pos)->next; (pos) != (head); \
	     (pos) = (n), (n) = (pos)->next)

#define hi_list_for_each_safe_reverse(pos, n, head)        \
	for ((pos) = (head)->prev, (n) = (pos)->prev; (pos) != (head); \
	     (pos) = (n), (n) = (pos)->prev)

#define hi_list_entry(ptr, type, member)                      \
	({                                                        \
		const __typeof__(((type *)0)->member) *__mptr = (ptr);    \
		(type *)((char *)__mptr - offsetof(type, member)); \
	})

#define hi_list_getnext(head) \
	(((head) != (head)->next) ? ((head)->next) : (NULL))

#define hi_list_getprev(head) \
	(((head) != (head)->prev) ? ((head)->prev) : (NULL))

#define hi_list_for_each_entry(pos, head, member)                 \
	for ((pos) = hi_list_entry((head)->next, __typeof__(*(pos)), member); \
	     &(pos)->member != (head);                                   \
	     (pos) = hi_list_entry((pos)->member.next, __typeof__(*(pos)), member))

#define hi_list_for_each_entry_safe(pos, n, head, member)          \
	for ((pos) = hi_list_entry((head)->next, __typeof__(*(pos)), member),  \
	     (n) = hi_list_entry((pos)->member.next, __typeof__(*(pos)), member); \
	     &(pos)->member != (head);                                    \
	     (pos) = (n), (n) = hi_list_entry((n)->member.next, __typeof__(*(n)), member))

#define hi_list_for_each_entry_reverse(pos, head, member)         \
	for ((pos) = hi_list_entry((head)->prev, __typeof__(*(pos)), member); \
	     &(pos)->member != (head);                                   \
	     (pos) = hi_list_entry((pos)->member.prev, __typeof__(*(pos)), member))

#define hi_list_for_each_entry_reverse_safe(pos, n, head, member)  \
	for ((pos) = hi_list_entry((head)->prev, __typeof__(*(pos)), member),  \
	     (n) = hi_list_entry((pos)->member.prev, __typeof__(*(pos)), member); \
	     &(pos)->member != (head);                                    \
	     (pos) = (n), (n) = hi_list_entry((n)->member.prev, __typeof__(*(n)), member))

#define hi_list_for_each_entry_continue(pos, head, member)            \
	for ((pos) = hi_list_entry((pos)->member.next, __typeof__(*(pos)), member); \
	     &(pos)->member != (head);                                       \
	     (pos) = hi_list_entry((pos)->member.next, __typeof__(*(pos)), member))

#define hi_list_for_each_entry_continue_reverse(pos, head, member)        \
	do {                                                                  \
		for ((pos) = hi_list_entry((pos)->member.prev, __typeof__(*(pos)), member); \
		     &(pos)->member != (head);                                       \
		     (pos) = hi_list_entry((pos)->member.prev, __typeof__(*(pos)), member))  \
	} while (0)

static inline int hi_list_is_last(const struct hi_list_head *list,
				  const struct hi_list_head *head)
{
	return list->next == head;
}

static inline void hi_list_inline_add(struct hi_list_head *newlist,
				 struct hi_list_head *prev, struct hi_list_head *next)
{
	next->prev = newlist;
	newlist->next = next;
	newlist->prev = prev;
	prev->next = newlist;
}

static inline void hi_list_add(struct hi_list_head *newlist,
			       struct hi_list_head *head)
{
	 hi_list_inline_add(newlist, head, head->next);
}

static inline void hi_list_add_tail(struct hi_list_head *newlist,
				    struct hi_list_head *head)
{
	 hi_list_inline_add(newlist, head->prev, head);
}

static inline void hi_list_inline_del(struct hi_list_head *prev,
				 struct hi_list_head *next)
{
	next->prev = prev;
	prev->next = next;
}

static inline void hi_list_del(struct hi_list_head *entry)
{
	 hi_list_inline_del(entry->prev, entry->next);
	entry->next = NULL;
	entry->prev = NULL;
}

static inline void hi_list_del_init(struct hi_list_head *entry)
{
	hi_list_del(entry);
	hi_list_init_head(entry);
}

static inline int hi_list_empty(const struct hi_list_head *head)
{
	return head->next == head;
}

static inline int hi_list_hang(const struct hi_list_head *entry)
{
	return ((entry->prev != NULL) && (entry->next != NULL));
}

static inline void hi_list_insert(struct hi_list_head *cur,
				     struct hi_list_head *newlist)
{
	cur->prev->next = newlist;
	newlist->next = cur;
	newlist->prev = cur->prev;
	cur->prev = newlist;
}

static inline void hi_list_insert_after(struct hi_list_head *cur,
		struct hi_list_head *newlist)
{
	cur->next->prev = newlist;
	newlist->next = cur->next;
	newlist->prev = cur;
	cur->next = newlist;
}

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* __HI_LIST_H__ */
