// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * System memory management implementation.
 * Provides unified allocation and free APIs, with optional debug statistics.
 */

/* ============================================================================
 * Include Files
 * ============================================================================ */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

#include "system_types.h"
#include "gthread.h"
#include "system_memory.h"  /* Error codes are defined here */
#include "log.h"

/* Log tag: memory management module */
#define LOG_TAG "MEMORY"

/* ============================================================================
 * Macro Definitions
 * ============================================================================ */
/* Disabled by default, enable MEMORY_DEBUG_ENABLE in compile options as needed */
/* #define MEMORY_DEBUG_ENABLE 1 */

typedef struct
{
	uint64_t total_allocated_bytes;
	int alloc_count;
	int alloc_failed_count;
	
	uint64_t total_freed_bytes;
	int free_count;
	int free_failed_count;
	GMutex mutex;
} memory_manager_t;

static memory_manager_t g_memory_manager;

typedef struct
{
	int magic;
	size_t size;
	
	#ifdef MEMORY_DEBUG_ENABLE
	int line;
	char function_name[32];
	#endif
} memory_block_header_t;

REENTRY_INIT(system_mem);

/* ============================================================================
 * Function Implementations
 * ============================================================================ */
#ifndef CFG_MEM_MGR
void* system_malloc_do(int iSize,const char *pfun,int iLine)
{
	void* p = malloc(iSize);
	if(p)
	{
		memset(p,0,iSize);
	}
	
	return p;
}

int system_free(void* p)
{
	free(p);
	return MEMORY_OK;
}

int system_mem_init()
{
	return MEMORY_OK;
}
int system_mem_get_info(char *pBuff,int iBufLen)
{
	return MEMORY_ERROR_INVALID_PARAM;
}
int system_mem_deinit()
{
	return MEMORY_OK;
}

#else

void* system_malloc_do(int iSize,const char *pfun,int iLine)
{
	REENTRY_CHECK_INIT_RETURN_NULL(system_mem);

	void* pRet = NULL;
	memory_block_header_t* header = (memory_block_header_t*)malloc(iSize + sizeof(memory_block_header_t));
	g_mutex_lock(&g_memory_manager.mutex);

	if(header == NULL)
	{
		g_memory_manager.alloc_failed_count++;
		g_mutex_unlock(&g_memory_manager.mutex);
		return NULL;
	}

	g_memory_manager.alloc_count++;
	g_memory_manager.total_allocated_bytes += iSize;

	header->magic = 0xaabbccdd;
	header->size = iSize;
#ifdef MEMORY_DEBUG_ENABLE
	header->line = iLine;
	memset(header->function_name, 0, sizeof(header->function_name));
	memcpy(header->function_name, pfun, strlen(pfun) > sizeof(header->function_name) ? sizeof(header->function_name) : strlen(pfun));
	log_debug("system_malloc: fun=%s line=%d size=%zu header=%p",
	          header->function_name, header->line, header->size, header);
#endif

	pRet = (char*)header + sizeof(memory_block_header_t);
	memset(pRet, 0, iSize);
	g_mutex_unlock(&g_memory_manager.mutex);
	return pRet;
}

int system_free(void* p)
{
	REENTRY_CHECK_INIT_RETURN(system_mem);

	memory_block_header_t *header = NULL;
	g_mutex_lock(&g_memory_manager.mutex);
	if(p == NULL)
	{
		g_memory_manager.free_failed_count++;
		g_mutex_unlock(&g_memory_manager.mutex);
		return MEMORY_ERROR_INVALID_PARAM;
	}

	header = (memory_block_header_t*)((char*)p - sizeof(memory_block_header_t));

#ifdef MEMORY_DEBUG_ENABLE
	log_debug("system_free: fun=%s line=%d size=%zu header=%p",
	          header->function_name, header->line, header->size, header);
#endif

	g_memory_manager.free_count++;
	g_memory_manager.total_freed_bytes += header->size;
	g_memory_manager.total_allocated_bytes -= header->size;
	g_mutex_unlock(&g_memory_manager.mutex);
	free((void*)header);

	return MEMORY_OK;
}


int system_mem_init()
{
	REENTRY_CHECK(system_mem);
	g_mutex_init(&g_memory_manager.mutex);

	REENTRY_START(system_mem);

	return MEMORY_OK;
}

int system_mem_get_info(char *pBuff,int iBufLen)
{
	REENTRY_CHECK_INIT_RETURN(system_mem);
	if(pBuff != NULL && iBufLen > 0)
	{
		g_mutex_lock(&g_memory_manager.mutex);
		snprintf(pBuff, iBufLen, "total_allocated_bytes:%llu free_count:%d free_failed_count:%d alloc_count:%d alloc_failed_count:%d total_freed_bytes:%llu!!!\n",
		(unsigned long long)g_memory_manager.total_allocated_bytes, g_memory_manager.free_count, g_memory_manager.free_failed_count, g_memory_manager.alloc_count,
		g_memory_manager.alloc_failed_count, (unsigned long long)g_memory_manager.total_freed_bytes);
		g_mutex_unlock(&g_memory_manager.mutex);	
		return MEMORY_OK;
	}

	return MEMORY_ERROR_INVALID_PARAM;
}
int system_mem_deinit()
{
	REENTRY_CHECK_INIT_RETURN(system_mem);
	g_mutex_clear(&g_memory_manager.mutex);
	REENTRY_STOP(system_mem);
	return MEMORY_OK;
}
#endif

