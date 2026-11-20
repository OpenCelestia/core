// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * GThread abstraction layer for cross-platform thread operations.
 * Provides unified thread, mutex, and condition variable interfaces.
 */

#ifndef SYSTEM_CORE_GTHREAD_H
#define SYSTEM_CORE_GTHREAD_H

#include "system_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef void* (*GThreadFunc)(void* data);
typedef void* GThread;

typedef union _GMutex          GMutex;
typedef struct _GRecMutex       GRecMutex;
typedef struct _GRWLock         GRWLock;
typedef struct _GCond           GCond;

union _GMutex
{
  /*< private >*/
  void* p;
  unsigned int i[2];
};

struct _GRWLock
{
  /*< private >*/
  void* p;
  unsigned int i[2];
};

struct _GCond
{
  /*< private >*/
  void* p;
  unsigned int i[2];
};

struct _GRecMutex
{
  /*< private >*/
  void* p;
  unsigned int i[2];
};

GThread* g_thread_new(const char *name, GThreadFunc func, void* data);
void* g_thread_join(GThread *thread);

void g_mutex_init(GMutex *mutex);
void g_mutex_clear(GMutex *mutex);

void g_mutex_unlock(GMutex *mutex);
void g_mutex_lock(GMutex *mutex);
int g_mutex_trylock(GMutex *mutex);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_GTHREAD_H */

