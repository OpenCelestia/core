// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/thread.
 *
 * Thread management module for system/core.
 * Provides unified thread creation, tracking and information utilities.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "system_thread.h"
/* Error codes are defined in system_thread.h */
#include "system_types.h"
#include "log.h"

#include "gthread.h"

/* LOG tag for the thread management module */
#define LOG_TAG "THREAD"

#define THREAD_NAME_MAX_LEN	16
#define THREAD_MAX_COUNT 100

REENTRY_INIT(thread);

typedef struct
{
	char 			name[THREAD_NAME_MAX_LEN];
	pthread_t		sys_thread_handle;	//system handle
	int				thread_handle;	//
	int 			thread_index;	//
	int				priority;	// Thread priority
	int				stack_size;		// Stack size
	void*			param;		//
	thread_function_t function;		//
	long long       alive_time;//
} thread_info_t;

static struct
{
	int				max_used_id;				// ID increments continuously
	GMutex			mutex; 				// Management lock

	thread_info_t threads[THREAD_MAX_COUNT];
} g_thread_manager;


int thread_init(void)
{
	REENTRY_CHECK(thread);

	g_mutex_init(&g_thread_manager.mutex);

	int i = 0;
	for(i = 0; i < THREAD_MAX_COUNT; i++)
	{
		memset(&g_thread_manager.threads[i], 0, sizeof(thread_info_t));
		g_thread_manager.threads[i].thread_index = 0;
		g_thread_manager.threads[i].thread_handle = -1;
	}
	REENTRY_START(thread);
	return THREAD_OK;
}

int thread_deinit(void)
{
	REENTRY_CHECK_INIT_RETURN(thread);
	g_mutex_clear(&g_thread_manager.mutex);
	REENTRY_STOP(thread);
	return THREAD_OK;
}


static int thread_run_wrapper(void *param)
{
	int thread_id = (int)(intptr_t)param;
	if(thread_id < 0 || thread_id >= THREAD_MAX_COUNT)
	{
		log_error("thread_run_wrapper invalid thread_id=%d", thread_id);
		return THREAD_ERROR_INVALID_PARAM;
	}

	thread_info_t *info = &g_thread_manager.threads[thread_id];

#ifdef OS_NAME_RTT
    pthread_setname_np(info->sys_thread_handle, info->name);
#else
    prctl(PR_SET_NAME, info->name);
#endif

	int ret = info->function(info->param);

	log_debug("thread '%s' exit, ret=%d", info->name, ret);

	return THREAD_OK;

}


int thread_create(int *handle, thread_function_t function, void *param, const char *name, int stack_size, int priority)
{
	REENTRY_CHECK_INIT_RETURN(thread);

	if(handle == NULL || function == NULL)
	{
		log_error("thread_create invalid param: handle=%p function=%p", handle, function);
		return THREAD_ERROR_INVALID_PARAM;
	}
	thread_info_t *info = NULL;
	int index = -1;
	int ret = -1;
	*handle = 0;

	g_mutex_lock(&g_thread_manager.mutex);

	for(int i = 1; i < THREAD_MAX_COUNT; i++)
	{
		if(g_thread_manager.threads[i].thread_index == 0)
		{
			g_thread_manager.max_used_id++;
			g_thread_manager.threads[i].thread_handle = g_thread_manager.max_used_id;
			index = i;
			break;
		}
	}

	if(index < 0)
	{
		g_mutex_unlock(&g_thread_manager.mutex);
		log_error("thread_create failed: reach max thread count=%d", THREAD_MAX_COUNT);
		return THREAD_ERROR_OPERATION_FAILED;
	}

	info = &g_thread_manager.threads[index];

	strncpy(info->name, name ? name : "thread", sizeof(info->name) - 1);
	info->thread_index = index;
	info->param = param;
	info->function = function;

	pthread_attr_t attr;
	pthread_attr_init(&attr);
	/* stack_size<=0 default: 32KB when CONFIG_MEM_COMPACT, else 100KB. */
#if defined(__has_include)
#if __has_include("config.h")
#include "config.h"
#endif
#endif
#if defined(CONFIG_MEM_COMPACT) && (CONFIG_MEM_COMPACT - 0 != 0)
#define THREAD_STACK_DEFAULT	(32 * 1024)
#else
#define THREAD_STACK_DEFAULT	(100 * 1024)
#endif
	int size;
	if (stack_size <= 0) {
		size = THREAD_STACK_DEFAULT;
	} else {
		size = stack_size;
		if (size < 16 * 1024) {
			size = 16 * 1024;
		}
	}
	info->stack_size = size;
	info->priority = priority;

	pthread_attr_setstacksize(&attr, (size_t)size);
	/* Note: Thread is created as joinable by default, allowing thread_join() to work properly */

    if (priority >= 1 && priority <= 99) {
        struct sched_param sched_par;
        sched_par.sched_priority = priority;
        ret = pthread_attr_setschedparam(&attr, &sched_par);
		if(ret)
		{
			info->thread_index = 0;
			info->thread_handle = 0;
			g_mutex_unlock(&g_thread_manager.mutex);
			log_error("pthread_attr_setschedparam failed in thread_create: %s, error_code=%d", 
			          strerror(ret), THREAD_ERROR_OPERATION_FAILED);
			pthread_attr_destroy(&attr);
			return THREAD_ERROR_OPERATION_FAILED;
        }
    }

	ret = pthread_create(&(info->sys_thread_handle), &attr, (void *(*)(void *))thread_run_wrapper, (void *)(intptr_t)index);
	pthread_attr_destroy(&attr);
	if(ret)
	{
		info->thread_index = 0;
		info->thread_handle = 0;
		g_mutex_unlock(&g_thread_manager.mutex);
		log_error("pthread_create failed in thread_create: ret=%d, error_code=%d", ret, THREAD_ERROR_CREATE_FAILED);
		return THREAD_ERROR_CREATE_FAILED;
	}

	*handle = info->thread_handle;

	g_mutex_unlock(&g_thread_manager.mutex);

	log_debug("thread '%s' created, handle=%d index=%d", info->name, info->thread_handle, info->thread_index);

	return THREAD_OK;
}



// Blocking mode
int thread_destroy(int handle)
{
	REENTRY_CHECK_INIT_RETURN(thread);

	if(handle < 1)
	{
		log_error("thread_destroy invalid handle: %d, error_code=%d", handle, THREAD_ERROR_INVALID_PARAM);
		return THREAD_ERROR_INVALID_PARAM;
	}
	g_mutex_lock(&g_thread_manager.mutex);
	int index = -1;
	for(int i = 1; i < THREAD_MAX_COUNT; i++)
	{
		if(handle == g_thread_manager.threads[i].thread_handle)
		{
			index = i;
			break;
		}
	}
	
	g_mutex_unlock(&g_thread_manager.mutex);
	if(index < 0)
	{
		log_error("thread_destroy error, handle: %d not found, error_code=%d", handle, THREAD_ERROR_OPERATION_FAILED);
		return THREAD_ERROR_OPERATION_FAILED;
	}
	thread_info_t *info = &g_thread_manager.threads[index];
	log_debug("thread_destroy: index=%d name=%s handle=%d", index, info->name, info->thread_handle);
	pthread_join(info->sys_thread_handle, NULL);

	g_mutex_lock(&g_thread_manager.mutex);
	memset(info, 0, sizeof(thread_info_t));
	info->thread_handle = -1;
	g_mutex_unlock(&g_thread_manager.mutex);

	log_debug("thread_destroy complete: handle=%d index=%d", handle, index);
	return THREAD_OK;
}


int thread_get_info(char *buffer, int buffer_len)
{
	REENTRY_CHECK_INIT_RETURN(thread);

	if(buffer != NULL && buffer_len > 0)
	{
		const char *format_str = "No:%5d Name:%16s Hd:%5d Index:%5d SysH:%10p Size:%10d Pri:%5d state: %s\n";
        const char *alive_state[3] = {"     N/A","   Alive","No-Alive"};
		int len = 0;
		g_mutex_lock(&g_thread_manager.mutex);
		int count = 0;
        int state_index = 0;

		for(int i = 1; i < THREAD_MAX_COUNT; i++)
		{
			if(g_thread_manager.threads[i].thread_handle >= 1)
			{
                if(g_thread_manager.threads[i].alive_time == 0)
                {
                    state_index = 0;
                }
                else
                {
                    state_index = 2;
                    if((long long)time(NULL) - g_thread_manager.threads[i].alive_time < 10) // smaller then 10s is alive
                    {
                        state_index = 1;
                    }
                }
				len += snprintf(buffer + len, (size_t)buffer_len, format_str,
					count++, g_thread_manager.threads[i].name, g_thread_manager.threads[i].thread_handle, g_thread_manager.threads[i].thread_index, 
					(void *)g_thread_manager.threads[i].sys_thread_handle, g_thread_manager.threads[i].stack_size, g_thread_manager.threads[i].priority, alive_state[state_index]);
				if (len >= buffer_len)
				{
					break;
				}
			}
		}

		g_mutex_unlock(&g_thread_manager.mutex);
		return THREAD_OK;
	}

	log_error("thread_get_info invalid parameter: buffer=%p, buffer_len=%d, error_code=%d", 
	          buffer, buffer_len, THREAD_ERROR_INVALID_PARAM);
	return THREAD_ERROR_INVALID_PARAM;
}
int thread_check_in(int handle)
{
	REENTRY_CHECK_INIT_RETURN(thread);

    if(handle < 1 || handle >= THREAD_MAX_COUNT)
    {
        return 1;
    }

	g_mutex_lock(&g_thread_manager.mutex);

	int index = -1;
	for(int i = 1; i < THREAD_MAX_COUNT; i++)
	{
		if(handle == g_thread_manager.threads[i].thread_handle)
		{
			index = i;
			break;
		}
	}
	g_mutex_unlock(&g_thread_manager.mutex);

	if(index < 0)
	{
		return 0;
	}

	g_thread_manager.threads[index].alive_time = (long long)time(NULL);

	return 1;
}

int thread_set_current_name(const char *name)
{
	if (name == NULL || name[0] == '\0') {
		return THREAD_ERROR_INVALID_PARAM;
	}
#ifdef OS_NAME_RTT
	if (pthread_setname_np(pthread_self(), name) != 0) {
		return THREAD_ERROR_OPERATION_FAILED;
	}
	return THREAD_OK;
#else
	if (prctl(PR_SET_NAME, (unsigned long)name, 0, 0, 0) != 0) {
		return THREAD_ERROR_OPERATION_FAILED;
	}
	return THREAD_OK;
#endif
}
