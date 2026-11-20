// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * Linux-style intrusive doubly linked list implementation.
 * Provides generic doubly linked list macros and inline functions.
 */
#ifndef SYSTEM_CORE_LIST_H
#define SYSTEM_CORE_LIST_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>
#include <stdlib.h>

#define offset_of(TYPE, MEMBER) ((size_t) & ((TYPE*)0)->MEMBER)

#define container_of(ptr, type, member)                                        \
    ({                                                                         \
        const __typeof__(((type*)0)->member)* __mptr = (ptr);                  \
        (type*)((char*)__mptr - offset_of(type, member));                      \
    })

#define LIST_POISON1 ((void*)0x00100100)
#define LIST_POISON2 ((void*)0x00200200)

struct list_head {
    struct list_head *next, *prev;
};

#define LIST_HEAD_INIT(name)                                                   \
    {                                                                          \
        &(name), &(name)                                                       \
    }

#define LIST_HEAD(name) struct list_head name = LIST_HEAD_INIT(name)

static inline void INIT_LIST_HEAD(struct list_head* list)
{
    list->next = list;
    list->prev = list;
}

static inline void __list_add(
    struct list_head* new_entry, struct list_head* prev, struct list_head* next)
{
    next->prev = new_entry;
    new_entry->next = next;
    new_entry->prev = prev;
    prev->next = new_entry;
}

static inline void list_add(struct list_head* new_entry, struct list_head* head)
{
    __list_add(new_entry, head, head->next);
}

static inline void list_add_tail(
    struct list_head* new_entry, struct list_head* head)
{
    __list_add(new_entry, head->prev, head);
}

static inline void __list_del(struct list_head* prev, struct list_head* next)
{
    next->prev = prev;
    prev->next = next;
}

static inline void __list_del_entry(struct list_head* entry)
{
    __list_del(entry->prev, entry->next);
}

static inline void list_del(struct list_head* entry)
{
    __list_del(entry->prev, entry->next);
    entry->next = (struct list_head*)LIST_POISON1;
    entry->prev = (struct list_head*)LIST_POISON2;
}

static inline void list_replace(
    struct list_head* old, struct list_head* new_entry)
{
    new_entry->next = old->next;
    new_entry->prev = old->prev;
    old->next->prev = new_entry;
    old->prev->next = new_entry;
}

static inline void list_replace_init(
    struct list_head* old, struct list_head* new_entry)
{
    list_replace(old, new_entry);
    INIT_LIST_HEAD(old);
}

static inline void list_del_init(struct list_head* entry)
{
    __list_del_entry(entry);
    INIT_LIST_HEAD(entry);
}

static inline int list_is_last(const struct list_head* list,
    const struct list_head* head)
{
    return list->next == head;
}

static inline int list_empty(const struct list_head* head)
{
    return head->next == head;
}

static inline int list_empty_careful(const struct list_head* head)
{
    struct list_head* next = head->next;
    return (next == head) && (next == head->prev);
}

static inline void __list_splice(const struct list_head* list,
    struct list_head* prev, struct list_head* next)
{
    struct list_head* first = list->next;
    struct list_head* last = list->prev;

    first->prev = prev;
    prev->next = first;

    last->next = next;
    next->prev = last;
}

static inline void list_splice(
    const struct list_head* list, struct list_head* head)
{
    if (!list_empty(list))
        __list_splice(list, head, head->next);
}

static inline void list_splice_tail(
    struct list_head* list, struct list_head* head)
{
    if (!list_empty(list))
        __list_splice(list, head->prev, head);
}

static inline void list_splice_init(
    struct list_head* list, struct list_head* head)
{
    if (!list_empty(list)) {
        __list_splice(list, head, head->next);
        INIT_LIST_HEAD(list);
    }
}

#define list_entry(ptr, type, member) container_of(ptr, type, member)

#define list_first_entry(ptr, type, member) list_entry((ptr)->next, type, member)

#define list_for_each(pos, head)                                               \
    for (pos = (head)->next; pos != (head); pos = pos->next)

#define list_for_each_safe(pos, n, head)                                       \
    for (pos = (head)->next, n = pos->next; pos != (head);                    \
         pos = n, n = pos->next)

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_LIST_H */


