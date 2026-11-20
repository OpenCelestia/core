// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory/hal/AnyCloud39AV200.
 *
 * DMA memory HAL implementation for AnyCloud39AV200 platform.
 * Platform-specific DMA memory operations.
 */

#include "dma_memory_hal.h"  /* HAL interface header (in memory/ directory, included via -I$(MODULE_ROOT)/memory) */
#include "ak_mem.h"
#include "ak_common.h"
#include "log.h"

#define LOG_TAG "MEMORY_DMA_HAL"

/**
 * @brief Allocate DMA memory (HAL implementation)
 * @param size Size in bytes
 * @param vaddr Output virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_alloc(uint32_t size, void **vaddr, uint64_t *paddr)
{
    if (size == 0 || vaddr == NULL || paddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }
    
    void *ptr = AK_BASE_MemDmaAlloc(MODULE_ID_APP, size);
    if (ptr == NULL) {
        log_error("DMA allocation failed, size: %u", size);
        return -1;
    }
    
    int ret = AK_BASE_MemDmaVaddr2Paddr(ptr, paddr);
    if (ret != AK_SUCCESS) {
        AK_BASE_MemDmaFree(ptr);
        log_error("Failed to get physical address");
        return -1;
    }
    
    *vaddr = ptr;
    return 0;
}

/**
 * @brief Free DMA memory (HAL implementation)
 * @param vaddr Virtual address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_free(void *vaddr)
{
    if (vaddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }
    
    AK_BASE_MemDmaFree(vaddr);
    return 0;
}

/**
 * @brief Convert virtual address to physical address (HAL implementation)
 * @param vaddr Virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_vaddr2paddr(void *vaddr, uint64_t *paddr)
{
    if (vaddr == NULL || paddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }
    
    int ret = AK_BASE_MemDmaVaddr2Paddr(vaddr, paddr);
    return (ret == AK_SUCCESS) ? 0 : -1;
}

