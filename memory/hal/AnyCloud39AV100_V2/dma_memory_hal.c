// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * DMA memory HAL for AnyCloud39AV100_V2 (PDK ak_mem.h under
 * system/AnyCloud39AV100_V2/<SDK>/platform/include).
 */

#include "dma_memory_hal.h"
#include "ak_mem.h"
#include "ak_common.h"
#include "log.h"

#define LOG_TAG "MEMORY_DMA_HAL"

int hal_dma_alloc(uint32_t size, void **vaddr, uint64_t *paddr)
{
    if (size == 0 || vaddr == NULL || paddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }

    void *ptr = ak_mem_dma_alloc(MODULE_ID_APP, size);
    if (ptr == NULL) {
        log_error("DMA allocation failed, size: %u", size);
        return -1;
    }

    unsigned long phy = 0;
    if (ak_mem_dma_vaddr2paddr(ptr, &phy) != AK_SUCCESS) {
        ak_mem_dma_free(ptr);
        log_error("Failed to get physical address");
        return -1;
    }

    *vaddr = ptr;
    *paddr = (uint64_t)phy;
    return 0;
}

int hal_dma_free(void *vaddr)
{
    if (vaddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }

    return (ak_mem_dma_free(vaddr) == AK_SUCCESS) ? 0 : -1;
}

int hal_dma_vaddr2paddr(void *vaddr, uint64_t *paddr)
{
    if (vaddr == NULL || paddr == NULL) {
        log_error("Invalid parameter");
        return -1;
    }

    unsigned long phy = 0;
    int ret = ak_mem_dma_vaddr2paddr(vaddr, &phy);
    if (ret != AK_SUCCESS) {
        return -1;
    }
    *paddr = (uint64_t)phy;
    return 0;
}
