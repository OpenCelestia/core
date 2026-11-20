// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * DMA memory HAL interface.
 * Platform-specific HAL implementations should implement these functions.
 */

#ifndef SYSTEM_CORE_DMA_MEMORY_HAL_H
#define SYSTEM_CORE_DMA_MEMORY_HAL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Allocate DMA memory (HAL implementation)
 * @param size Size in bytes
 * @param vaddr Output virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_alloc(uint32_t size, void **vaddr, uint64_t *paddr);

/**
 * @brief Free DMA memory (HAL implementation)
 * @param vaddr Virtual address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_free(void *vaddr);

/**
 * @brief Convert virtual address to physical address (HAL implementation)
 * @param vaddr Virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int hal_dma_vaddr2paddr(void *vaddr, uint64_t *paddr);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_DMA_MEMORY_HAL_H */

