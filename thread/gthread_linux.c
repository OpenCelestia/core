// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/thread.
 *
 * GLib thread compatibility layer for Linux platform.
 * - Provides GMutex, GCond, GThread compatibility APIs based on pthread.
 * - Used by system/core modules that need thread synchronization primitives.
 * - Note: This file retains GLib naming convention (g_mutex_*, g_cond_*, etc.)
 *   for compatibility with existing code that depends on these interfaces.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <errno.h>
#include "gthread.h"

#define G_LIKELY(expr) (expr)
#define G_UNLIKELY(expr) (expr)

static void
thread_abort(int status, const char *function)
{
    /* Error handling is intentionally minimal - errors are handled by callers */
    (void)status;
    (void)function;
}

/* {{{1 GMutex */

static pthread_mutex_t *
mutex_impl_new(void)
{
  pthread_mutexattr_t *attr_ptr = NULL;
  pthread_mutex_t *mutex;
  int status;

  mutex = malloc(sizeof(pthread_mutex_t));
  if G_UNLIKELY (mutex == NULL)
    thread_abort(errno, "malloc");

#ifdef PTHREAD_ADAPTIVE_MUTEX_INITIALIZER_NP
  {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ADAPTIVE_NP);
    attr_ptr = &attr;
  }
#endif

  if G_UNLIKELY ((status = pthread_mutex_init(mutex, attr_ptr)) != 0)
    thread_abort(status, "pthread_mutex_init");

#ifdef PTHREAD_ADAPTIVE_MUTEX_NP
  pthread_mutexattr_destroy(&attr);
#endif

  return mutex;
}

static void
mutex_impl_free(pthread_mutex_t *mutex)
{
  pthread_mutex_destroy(mutex);
  free(mutex);
}


/* Direct impl access. Only valid where an impl is guaranteed to exist:
 * g_mutex_unlock() runs after a successful lock, which (via
 * mutex_acquire_impl) has already published the impl pointer. */
static pthread_mutex_t *
mutex_get_impl(GMutex *mutex)
{
    pthread_mutex_t *impl = (pthread_mutex_t *)mutex->p;
    return impl;
}

/* GLib semantics (see g_mutex_init() docs above): "It is not necessary to
 * initialize a mutex that has been statically allocated" — a zero-filled
 * GMutex must be usable directly. The first lock publishes a fresh impl with
 * a CAS so concurrent first-lockers agree on one impl; losers free their
 * spare and use the winner's. Callers that did run g_mutex_init() keep the
 * original fast path (impl already set). */
static pthread_mutex_t *
mutex_acquire_impl(GMutex *mutex)
{
  pthread_mutex_t *impl;

  for (;;)
  {
    impl = mutex->p;
    if G_LIKELY (impl != NULL)
      return impl;

    impl = mutex_impl_new();
    if (__sync_bool_compare_and_swap(&mutex->p, NULL, impl))
      return impl;
    mutex_impl_free(impl);
  }
}


/**
 * g_mutex_init:
 * @mutex: an uninitialized #GMutex
 *
 * Initializes a #GMutex so that it can be used.
 *
 * This function is useful to initialize a mutex that has been
 * allocated on the stack, or as part of a larger structure.
 * It is not necessary to initialize a mutex that has been
 * statically allocated.
 *
 * |[
 *   typedef struct {
 *     GMutex m;
 *     ...
 *   } Blob;
 *
 * Blob *b;
 *
 * b = g_new (Blob, 1);
 * g_mutex_init (&b->m);
 * ]|
 *
 * To undo the effect of g_mutex_init() when a mutex is no longer
 * needed, use g_mutex_clear().
 *
 * Calling g_mutex_init() on an already initialized #GMutex leads
 * to undefined behaviour.
 *
 * Since: 2.32
 */
void
g_mutex_init(GMutex *mutex)
{
  mutex->p = mutex_impl_new();
}

/**
 * g_mutex_clear:
 * @mutex: an initialized #GMutex
 *
 * Frees the resources allocated to a mutex with g_mutex_init().
 *
 * This function should not be used with a #GMutex that has been
 * statically allocated.
 *
 * Calling g_mutex_clear() on a locked mutex leads to undefined
 * behaviour.
 *
 * Sine: 2.32
 */
void
g_mutex_clear(GMutex *mutex)
{
  if (mutex == NULL || mutex->p == NULL)
    return;
  mutex_impl_free(mutex->p);
  mutex->p = NULL;
}

/**
 * g_mutex_lock:
 * @mutex: a #GMutex
 *
 * Locks @mutex. If @mutex is already locked by another thread, the
 * current thread will block until @mutex is unlocked by the other
 * thread.
 *
 * <note>#GMutex is neither guaranteed to be recursive nor to be
 * non-recursive.  As such, calling g_mutex_lock() on a #GMutex that has
 * already been locked by the same thread results in undefined behaviour
 * (including but not limited to deadlocks).</note>
 */
void
g_mutex_lock(GMutex *mutex)
{
  int status;

  if G_UNLIKELY ((status = pthread_mutex_lock(mutex_acquire_impl(mutex))) != 0)
    thread_abort(status, "pthread_mutex_lock");
}

/**
 * g_mutex_unlock:
 * @mutex: a #GMutex
 *
 * Unlocks @mutex. If another thread is blocked in a g_mutex_lock()
 * call for @mutex, it will become unblocked and can lock @mutex itself.
 *
 * Calling g_mutex_unlock() on a mutex that is not locked by the
 * current thread leads to undefined behaviour.
 */
void
g_mutex_unlock(GMutex *mutex)
{
  int status;

  if G_UNLIKELY ((status = pthread_mutex_unlock(mutex_get_impl(mutex))) != 0)
    thread_abort(status, "pthread_mutex_unlock");
}

/**
 * g_mutex_trylock:
 * @mutex: a #GMutex
 *
 * Tries to lock @mutex. If @mutex is already locked by another thread,
 * it immediately returns %FALSE. Otherwise it locks @mutex and returns
 * %TRUE.
 *
 * <note>#GMutex is neither guaranteed to be recursive nor to be
 * non-recursive.  As such, calling g_mutex_lock() on a #GMutex that has
 * already been locked by the same thread results in undefined behaviour
 * (including but not limited to deadlocks or arbitrary return values).
 * </note>
 *
 * Returns: %TRUE if @mutex could be locked
 */
int
g_mutex_trylock(GMutex *mutex)
{
  int status;

  if G_LIKELY ((status = pthread_mutex_trylock(mutex_acquire_impl(mutex))) == 0)
    return 1;

  if G_UNLIKELY (status != EBUSY)
    thread_abort(status, "pthread_mutex_trylock");

  return 0;
}


//////////////////////////////////////////////////////////////////////////////////////
struct
{
	int create_count;
	int destroy_count;
} thread_mgr;

struct thread_s
{
	char name[32];
	GThreadFunc function;
	void* data;

	pthread_t thread_handle;
};

/**
 * @brief Create a new thread.
 * @param name Thread name (optional, can be NULL).
 * @param func Thread function to execute.
 * @param data User data passed to thread function.
 * @return Thread handle on success, NULL on failure.
 */
GThread * g_thread_new(const char *name, GThreadFunc func, void* data)
{
	struct thread_s *th = (struct thread_s*)malloc(sizeof(struct thread_s));
	if (NULL == th)
		return NULL;

	memset(th, 0, sizeof(struct thread_s));
	th->function = func;
	th->data = data;
	if (NULL != name)
	{
		strncpy(th->name, name, sizeof(th->name) - 1);
	}

	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
	int ret = pthread_create(&th->thread_handle, &attr, th->function, th->data);
	pthread_attr_destroy(&attr);
	if (ret != 0)
	{
		free(th);
		return NULL;
	}

	thread_mgr.create_count++;

	return (GThread)th;
}

/**
 * @brief Wait for thread to complete and free resources.
 * @param thread Thread handle to join.
 * @return Always returns NULL (return value from thread function is not preserved).
 */
void* g_thread_join(GThread *thread)
{
	struct thread_s *th = (struct thread_s*)thread;
	if(th == NULL)
	{
		return NULL;
	}

	pthread_join(th->thread_handle, NULL);
	free(th);

	thread_mgr.destroy_count++;
	
	return NULL;
}

