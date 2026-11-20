// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/time.
 *
 * Unified timer module interfaces.
 */

#ifndef SYSTEM_CORE_TIMER_H
#define SYSTEM_CORE_TIMER_H

#include "system_time.h"  /* For TIME_OK and TIME_ERROR_* definitions */

#ifdef __cplusplus
extern "C" {
#endif

// Timer task handle (opaque pointer, internal structure not exposed)
typedef void* timer_task_handle_t;

// Timer manager handle (opaque pointer, internal structure not exposed)
typedef void* timer_manager_handle_t;

/**
 * @brief Initialize timer module.
 * @return TIME_OK on success.
 */
int timer_init(void);

/**
 * @brief Deinitialize timer module.
 * @return TIME_OK on success.
 */
int timer_deinit(void);

/**
 * @brief Create timer manager instance (allocates memory).
 * @return Manager handle on success, NULL on failure.
 */
timer_manager_handle_t* timer_manager_create(void);

/**
 * @brief Destroy timer manager (frees memory).
 * @param manager Manager handle.
 */
void timer_manager_destroy(timer_manager_handle_t* manager);

/**
 * @brief Create new timer task.
 * @param callback Callback function.
 * @param arg Callback argument.
 * @param interval_ms Interval time in milliseconds.
 * @return Task handle on success, NULL on failure.
 */
timer_task_handle_t* timer_task_create(int (*callback)(void*), void* arg, int interval_ms);

/**
 * @brief Add task to manager (thread-safe).
 * @param manager Manager handle.
 * @param task Task handle.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int timer_task_add(timer_manager_handle_t* manager, timer_task_handle_t* task);

/**
 * @brief Remove task (thread-safe) and free task memory.
 * @param manager Manager handle.
 * @param task Task handle.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int timer_task_remove(timer_manager_handle_t* manager, timer_task_handle_t* task);

/**
 * @brief Add task to common manager.
 * @param callback Callback function.
 * @param arg Task argument.
 * @param interval_ms Execution interval in milliseconds.
 * @return Task handle on success, NULL on failure.
 */
timer_task_handle_t* timer_task_add_common(int (*callback)(void*), void* arg, int interval_ms);

/**
 * @brief Remove task from common manager and free task memory.
 * @param task Task handle.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int timer_task_remove_common(timer_task_handle_t* task);

/* ========== Legacy API Compatibility ========== */
#ifndef TIMER_DISABLE_LEGACY_APIS
typedef timer_task_handle_t TimerTaskH;
typedef timer_manager_handle_t TimerManagerH;
#define timer_manager_new timer_manager_create
#define timer_manager_free timer_manager_destroy
#define timer_create_task timer_task_create
#define timer_add_task timer_task_add
#define timer_remove_task timer_task_remove
#define timer_add_task_common timer_task_add_common
#define timer_remove_task_common timer_task_remove_common
#endif /* TIMER_DISABLE_LEGACY_APIS */

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_TIMER_H */

