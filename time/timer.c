// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/time.
 *
 * Timer module for system/core.
 * Provides periodic timer management based on a background thread.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <pthread.h>
#include <stdatomic.h>

#include "timer.h"
/* Error codes are defined in system_time.h */
#include "log.h"

/* LOG tag for the timer module */
#define LOG_TAG "TIME_TIMER"

/* ================ Timer Core Implementation ================ */

/* Timer task structure */
typedef struct timer_task_s {
    int (*callback)(void*);      /**< Callback function */
    void* arg;                    /**< Callback argument */
    uint64_t interval_ms;         /**< Execution interval (milliseconds) */
    uint64_t next_execution;      /**< Next execution time (milliseconds) */
    struct timer_task_s* next;    /**< Next task pointer */
} timer_task_t;

/* Timer manager structure */
typedef struct {
    timer_task_t* head;          /**< Task list head */
    pthread_t thread;             /**< Timer thread */
    volatile atomic_int running;  /**< Running flag */
    uint64_t start_time;         /**< Start time (milliseconds) */
    pthread_mutex_t lock;         /**< Task list mutex */
    pthread_cond_t cond;         /**< Condition variable for waking thread */
} timer_manager_t;

static timer_manager_t* g_timer_common_manager = NULL;




/**
 * @brief Get current time in milliseconds.
 * @return Current time in milliseconds.
 */
static uint64_t get_current_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

/**
 * @brief Create new timer task.
 * @param callback    Callback function.
 * @param arg         Callback argument.
 * @param interval_ms Execution interval in milliseconds.
 * @return Task handle on success, NULL on failure.
 */
timer_task_handle_t* timer_task_create(int (*callback)(void*), void* arg, int interval_ms)
{
    if (callback == NULL || interval_ms <= 0) {
        return NULL;
    }
    
    timer_task_t* task = (timer_task_t*)malloc(sizeof(timer_task_t));
    if (!task) {
        log_error("Memory allocation failed in timer_create_task: size=%zu", sizeof(timer_task_t));
        return NULL;
    }
    
    task->callback = callback;
    task->arg = arg;
    task->interval_ms = (uint64_t)interval_ms;
    task->next_execution = 0;
    task->next = NULL;
    return (timer_task_handle_t*)task;
}

/**
 * @brief Add task to manager (thread-safe).
 * @param manager Timer manager handle.
 * @param task    Task handle.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
int timer_task_add(timer_manager_handle_t* manager, timer_task_handle_t* task)
{
    timer_manager_t* mgr = (timer_manager_t*)manager;
    timer_task_t* tsk = (timer_task_t*)task;

    if (!mgr || !tsk) return TIME_ERROR_INVALID_PARAM;
    
    pthread_mutex_lock(&mgr->lock);
    
    // Initialize next execution time
    tsk->next_execution = get_current_time_ms() + tsk->interval_ms;
    
    // Add to list head
    tsk->next = mgr->head;
    mgr->head = tsk;
    
    // Wake timer thread to recalculate sleep time
    pthread_cond_signal(&mgr->cond);
    
    pthread_mutex_unlock(&mgr->lock);

    return TIME_OK;
}

/**
 * @brief Remove task from manager (thread-safe).
 * @param manager Timer manager handle.
 * @param task    Task handle.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
int timer_task_remove(timer_manager_handle_t* manager, timer_task_handle_t* task)
{
    timer_manager_t* mgr = (timer_manager_t*)manager;
    timer_task_t* tsk = (timer_task_t*)task;

    if (!mgr || !tsk) return TIME_ERROR_INVALID_PARAM;
    
    pthread_mutex_lock(&mgr->lock);
    
    timer_task_t** ptr = &mgr->head;
    while (*ptr) {
        if (*ptr == tsk) {
            *ptr = tsk->next;
            free(tsk);
            break;
        }
        ptr = &(*ptr)->next;
    }
    
    pthread_mutex_unlock(&mgr->lock);

    return TIME_OK;
}

/**
 * @brief Timer thread function - all tasks execute in this thread.
 * @param arg Timer manager pointer.
 * @return Thread exit code.
 */
static void* thread_wrapper(void* arg) {
    timer_manager_t* manager = (timer_manager_t*)arg;
    uint64_t current_time;
    uint64_t sleep_time;
    
    manager->start_time = get_current_time_ms();
    
    while (atomic_load(&manager->running)) {
        pthread_mutex_lock(&manager->lock);
        
        current_time = get_current_time_ms();
        sleep_time = UINT64_MAX;  // Initialize to maximum value
        
        // Traverse all tasks
        timer_task_t* task = manager->head;
        timer_task_t* prev = NULL;
        while (task) {
            // Check if execution is needed
            if (current_time >= task->next_execution) {
                // Execute callback directly in timer thread
                int (*callback)(void*) = task->callback;
                void* callback_arg = task->arg;
                
                // Update next execution time
                task->next_execution += task->interval_ms;
                
                // If task execution time is too long, skip expired executions
                if (task->next_execution <= current_time) {
                    task->next_execution = current_time + task->interval_ms;
                }
                
                // Unlock before executing callback to avoid deadlock
                pthread_mutex_unlock(&manager->lock);
                callback(callback_arg);
                pthread_mutex_lock(&manager->lock);
                
                // Re-acquire current time (callback may be time-consuming)
                current_time = get_current_time_ms();
                
                // Reset task pointer (list may have been modified)
                task = manager->head;
                while (task && task != prev) {
                    prev = task;
                    task = task->next;
                }
                if (!task) break;
            }
            
            // Calculate minimum sleep time needed
            if (task->next_execution > current_time) {
                uint64_t time_to_next = task->next_execution - current_time;
                if (time_to_next < sleep_time) {
                    sleep_time = time_to_next;
                }
            }
            
            prev = task;
            task = task->next;
        }
        
        // If no tasks, default sleep 100ms
        if (sleep_time == UINT64_MAX) {
            sleep_time = 100;
        }
        
        // Set condition variable timeout
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += sleep_time / 1000;
        ts.tv_nsec += (sleep_time % 1000) * 1000000;
        if (ts.tv_nsec >= 1000000000) {
            ts.tv_sec++;
            ts.tv_nsec -= 1000000000;
        }
        
        // Wait for timeout or condition variable signal (new task added)
        pthread_cond_timedwait(&manager->cond, &manager->lock, &ts);
        
        pthread_mutex_unlock(&manager->lock);
    }
    
    return NULL;
}

/**
 * @brief Initialize timer manager.
 * @param manager Timer manager pointer.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
static int timer_manager_init(timer_manager_t* manager) {
    if (!manager) return TIME_ERROR_INVALID_PARAM;
    
    manager->head = NULL;
    atomic_init(&manager->running, 0);
    manager->start_time = 0;
    
    if (pthread_mutex_init(&manager->lock, NULL) != 0) {
        log_error("pthread_mutex_init failed in timer_manager_init, error_code=%d", TIME_ERROR_OPERATION_FAILED);
        return TIME_ERROR_OPERATION_FAILED;
    }
    
    if (pthread_cond_init(&manager->cond, NULL) != 0) {
        pthread_mutex_destroy(&manager->lock);
        log_error("pthread_cond_init failed in timer_manager_init, error_code=%d", TIME_ERROR_OPERATION_FAILED);
        return TIME_ERROR_OPERATION_FAILED;
    }
    
    return TIME_OK;
}

/**
 * @brief Start timer manager.
 * @param manager Timer manager pointer.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
static int timer_manager_start(timer_manager_t* manager) {
    if (!manager || atomic_load(&manager->running)) return TIME_ERROR_INVALID_PARAM;
    
    atomic_store(&manager->running, 1);
    if (pthread_create(&manager->thread, NULL, thread_wrapper, manager) != 0) {
        atomic_store(&manager->running, 0);
        log_error("pthread_create failed in timer_manager_start, error_code=%d", TIME_ERROR_OPERATION_FAILED);
        return TIME_ERROR_OPERATION_FAILED;
    }
    
    return TIME_OK;
}

/**
 * @brief Stop timer manager.
 * @param manager Timer manager pointer.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
static int timer_manager_stop(timer_manager_t* manager) {
    if (!manager || !atomic_load(&manager->running)) return TIME_ERROR_INVALID_PARAM;
    
    atomic_store(&manager->running, 0);
    
    // Wake thread to exit
    pthread_mutex_lock(&manager->lock);
    pthread_cond_signal(&manager->cond);
    pthread_mutex_unlock(&manager->lock);
    
    pthread_join(manager->thread, NULL);
    
    // Clean up all tasks
    pthread_mutex_lock(&manager->lock);
    while (manager->head) {
        timer_task_t* next = manager->head->next;
        free(manager->head);
        manager->head = next;
    }
    pthread_mutex_unlock(&manager->lock);
    
    // Clean up synchronization objects
    pthread_mutex_destroy(&manager->lock);
    pthread_cond_destroy(&manager->cond);

    return TIME_OK;
}



/**
 * @brief Create timer manager.
 * @return Timer manager handle on success, NULL on failure.
 */
timer_manager_handle_t* timer_manager_create(void) {
    timer_manager_t* manager = (timer_manager_t*)malloc(sizeof(timer_manager_t));
    if (!manager) {
        log_error("Memory allocation failed in timer_manager_create: size=%zu, error_code=%d", 
                  sizeof(timer_manager_t), TIME_ERROR_OPERATION_FAILED);
        return NULL;
    }
    if (timer_manager_init(manager) != TIME_OK) {
        free(manager);
        return NULL;
    }
    if (timer_manager_start(manager) != TIME_OK) {
        timer_manager_stop(manager);
        free(manager);
        return NULL;
    }
    return (timer_manager_handle_t*)manager;
}

/**
 * @brief Destroy timer manager.
 * @param manager Timer manager handle.
 */
void timer_manager_destroy(timer_manager_handle_t* manager) {
    if (manager) {
        timer_manager_stop((timer_manager_t*)manager); // Ensure stopped
        free(manager);
    }
}


/**
 * @brief Add task to common timer manager.
 * @param callback    Callback function.
 * @param arg         Callback argument.
 * @param interval_ms Execution interval in milliseconds.
 * @return Task handle on success, NULL on failure.
 */
timer_task_handle_t* timer_task_add_common(int (*callback)(void*), void* arg, int interval_ms)
{
    if (g_timer_common_manager == NULL) {
        return NULL;
    }
    
    timer_task_handle_t* task = timer_task_create(callback, arg, interval_ms);
    if (task == NULL) {
        return NULL;
    }

    if (timer_task_add((timer_manager_handle_t*)g_timer_common_manager, task) != TIME_OK) {
        free(task);
        return NULL;
    }

    return task;
}

/**
 * @brief Remove task from common timer manager and free task memory.
 * @param task Task handle.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
int timer_task_remove_common(timer_task_handle_t* task)
{
    if (g_timer_common_manager == NULL) {
        log_error("Timer manager not initialized in timer_task_remove_common, error_code=%d", TIME_ERROR_NOT_INIT);
        return TIME_ERROR_NOT_INIT;
    }
    return timer_task_remove((timer_manager_handle_t*)g_timer_common_manager, task);
}

/**
 * @brief Initialize common timer manager.
 * @return TIME_OK on success, TIME_ERROR_* on failure.
 */
int timer_init(void)
{
    if (g_timer_common_manager == NULL) {
        g_timer_common_manager = (timer_manager_t*)timer_manager_create();
        if (g_timer_common_manager == NULL) {
            log_error("timer_manager_create failed in timer_init, error_code=%d", TIME_ERROR_OPERATION_FAILED);
            return TIME_ERROR_OPERATION_FAILED;
        }
    }

    return TIME_OK;
}

/**
 * @brief Deinitialize common timer manager.
 * @return TIME_OK on success.
 */
int timer_deinit(void)
{
    if (g_timer_common_manager) {
        timer_manager_destroy((timer_manager_handle_t*)g_timer_common_manager);
        g_timer_common_manager = NULL;
    }

    return TIME_OK;
}
