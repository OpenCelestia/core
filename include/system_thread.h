// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/thread.
 *
 * Unified thread module interfaces, including thread management and RW-lock APIs.
 */

#ifndef SYSTEM_CORE_SYSTEM_THREAD_H
#define SYSTEM_CORE_SYSTEM_THREAD_H

#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Thread Module Base Error Codes ========== */
#define THREAD_OK                    SYSTEM_SUCCESS
#define THREAD_ERROR_INVALID_PARAM   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, ERROR_INVALID_PARAM)
#define THREAD_ERROR_NOT_INIT        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, ERROR_NOT_INIT)
#define THREAD_ERROR_MEMORY          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, ERROR_MEMORY)
#define THREAD_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, ERROR_OPERATION_FAILED)

/* ========== Thread Module Specific Error Codes ========== */
#define THREAD_ERROR_CREATE_FAILED        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, 0x0017)
#define THREAD_ERROR_JOIN_FAILED          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, 0x0018)
#define THREAD_ERROR_MUTEX_INIT_FAILED    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, 0x0019)
#define THREAD_ERROR_MUTEX_LOCK_FAILED    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, 0x001A)
#define THREAD_ERROR_COND_INIT_FAILED     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_THREAD, 0x001B)

typedef system_error_t thread_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

#ifdef OS_NAME_RTT
#else
#include <sys/prctl.h>
#endif

#if !defined(WIN32)
	#define __PACKED__        __attribute__ ((__packed__))
#else
	#define __PACKED__
#endif

/* ========== Thread Management Interface ========== */

typedef int (*thread_function_t)(void* param);

int thread_init(void);
int thread_deinit(void);

int thread_create(int *handle, thread_function_t function, void *param, const char *name, int stack_size, int priority);
int thread_destroy(int handle);
int thread_get_info(char *buffer, int buffer_len);
int thread_check_in(int handle);

/**
 * @brief Set the current thread's name (for debug / top). Does not require thread_init().
 * @param name Short name (Linux prctl limit 15 chars + '\\0').
 * @return THREAD_OK on success.
 */
int thread_set_current_name(const char *name);

#define THREAD_RUN_DEF(ThreadName)	static int thread_run_##ThreadName = 0;\
                                    static int thread_handle_##ThreadName = 0;

#define THREAD_RUN_START(ThreadName, function, param, stack_size, priority)\
			do{ \
				thread_run_##ThreadName = 1; \
				thread_create(&thread_handle_##ThreadName, function, param, #ThreadName, stack_size, priority); \
			}while(0);

#define THREAD_RUN_STOP(ThreadName)	\
			do{ \
				if(thread_run_##ThreadName != 0) \
				{ \
					thread_run_##ThreadName = 0; \
					if (thread_handle_##ThreadName >= 1) \
						thread_destroy(thread_handle_##ThreadName); \
					thread_handle_##ThreadName = 0; \
				} \
			}while(0);

#define THREAD_RUN_CHECK(ThreadName)		(thread_run_##ThreadName != 0 && thread_check_in(thread_handle_##ThreadName))


/* ========== Read-Write Lock Interface ========== */

typedef void* rw_lock_t;

/**
 * @brief Initialize read-write lock.
 * @return Read-write lock handle on success, NULL on failure.
 */
rw_lock_t* rw_lock_create(void);

/**
 * @brief Destroy read-write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_destroy(rw_lock_t *lock);

/**
 * @brief Acquire read lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_read_lock(rw_lock_t *lock);

/**
 * @brief Try to acquire read lock.
 * @param lock Read-write lock handle.
 * @return 0 on success, non-zero on failure.
 */
int rw_lock_try_read_lock(rw_lock_t *lock);

/**
 * @brief Release read lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_read_unlock(rw_lock_t *lock);

/**
 * @brief Acquire write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_write_lock(rw_lock_t *lock);

/**
 * @brief Try to acquire write lock.
 * @param lock Read-write lock handle.
 * @return 0 on success, non-zero on failure.
 */
int rw_lock_try_write_lock(rw_lock_t *lock);

/**
 * @brief Release write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_write_unlock(rw_lock_t *lock);

/* Note: legacy thread_new/thread_delete and rwlock_* macros have been removed.
 * Please use thread_create/thread_destroy and rw_lock_* APIs directly.
 */

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_THREAD_H */

