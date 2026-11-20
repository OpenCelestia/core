// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * DMA memory management for system/core.
 * Provides unified DMA memory allocation interface.
 */

#include "system_memory.h"
#include "dma_memory_hal.h"  /* HAL interface header (in same directory) */
#include "log.h"
/* Error codes are defined in system_memory.h */

/* Note: Platform-specific HAL implementation is in memory/hal/$(CONFIG_SOC_PLATFORM)/dma_memory_hal.c
 * The HAL functions are implemented per platform and linked at compile time.
 * CONFIG_SOC_PLATFORM is defined in project Makefile (e.g., -DAnyCloud39AV200)
 */

#define LOG_TAG "MEMORY_DMA"

void* system_dma_alloc(uint32_t size)
{
    void *vaddr = NULL;
    uint64_t paddr = 0;
    
    if (system_dma_alloc_ex(size, &vaddr, &paddr) != MEMORY_OK) {
        return NULL;
    }
    
    return vaddr;
}

int system_dma_alloc_ex(uint32_t size, void **vaddr, uint64_t *paddr)
{
    if (size == 0 || vaddr == NULL || paddr == NULL) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    
    int ret = hal_dma_alloc(size, vaddr, paddr);
    if (ret != 0) {
        log_error("DMA allocation failed: %d", ret);
        return MEMORY_ERROR_ALLOC_FAILED;
    }
    
    return MEMORY_OK;
}

int system_dma_free(void *vaddr)
{
    if (vaddr == NULL) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    
    int ret = hal_dma_free(vaddr);
    if (ret != 0) {
        log_error("DMA free failed: %d", ret);
        return MEMORY_ERROR_FREE_FAILED;
    }
    
    return MEMORY_OK;
}

int system_dma_vaddr2paddr(void *vaddr, uint64_t *paddr)
{
    if (vaddr == NULL || paddr == NULL) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    
    int ret = hal_dma_vaddr2paddr(vaddr, paddr);
    if (ret != 0) {
        log_error("DMA vaddr2paddr failed: %d", ret);
        return MEMORY_ERROR_OPERATION_FAILED;
    }
    
    return MEMORY_OK;
}

