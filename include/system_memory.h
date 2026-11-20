// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * Memory management module header.
 * Provides unified allocation and free APIs, with optional debug statistics.
 */

#ifndef SYSTEM_CORE_SYSTEM_MEMORY_H
#define SYSTEM_CORE_SYSTEM_MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Memory Module Base Error Codes ========== */
#define MEMORY_OK                    SYSTEM_SUCCESS
#define MEMORY_ERROR_INVALID_PARAM   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, ERROR_INVALID_PARAM)
#define MEMORY_ERROR_NOT_INIT        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, ERROR_NOT_INIT)
#define MEMORY_ERROR_MEMORY          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, ERROR_MEMORY)
#define MEMORY_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, ERROR_OPERATION_FAILED)

/* ========== Memory Module Specific Error Codes ========== */
#define MEMORY_ERROR_ALLOC_FAILED        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, 0x0017)
#define MEMORY_ERROR_FREE_FAILED         SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, 0x0018)
#define MEMORY_ERROR_BUFFER_OVERFLOW     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, 0x0019)
#define MEMORY_ERROR_BUFFER_UNDERFLOW    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, 0x001A)
#define MEMORY_ERROR_INVALID_POINTER     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_MEMORY, 0x001B)

typedef system_error_t memory_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief Allocate memory with zero initialization.
 * @details This function allocates memory and initializes it to zero.
 *          It also tracks allocation statistics when CFG_MEM_MGR is defined.
 * @param iSize Size of memory to allocate in bytes.
 * @param pfun Function name where allocation occurs (usually __FUNCTION__).
 * @param iLine Line number where allocation occurs (usually __LINE__).
 * @return Pointer to allocated memory on success, NULL on failure.
 */
void* system_malloc_do(int iSize, const char *pfun, int iLine);

/**
 * @brief Allocate memory macro.
 * @details Convenience macro that automatically passes __FUNCTION__ and __LINE__.
 * @param x Size of memory to allocate in bytes.
 */
#define system_malloc(x) system_malloc_do(x, __FUNCTION__, __LINE__)

/**
 * @brief Free allocated memory.
 * @param p Pointer to memory to free. Can be NULL.
 * @return 0 on success, error code on failure.
 */
int system_free(void* p);

/**
 * @brief Initialize memory management system.
 * @details Must be called before using memory management functions.
 *          When CFG_MEM_MGR is defined, initializes mutex and statistics tracking.
 * @return 0 on success, error code on failure.
 */
int system_mem_init(void);

/**
 * @brief Deinitialize memory management system.
 * @details Cleans up memory management resources.
 * @return 0 on success, error code on failure.
 */
int system_mem_deinit(void);

/**
 * @brief Get memory management statistics.
 * @param pBuff Buffer to store statistics string.
 * @param iBufLen Length of the buffer.
 * @return 0 on success, error code on failure.
 */
int system_mem_get_info(char *pBuff, int iBufLen);

/* ========== DMA Memory Management Interface ========== */

/**
 * @brief Allocate DMA memory
 * @param size Size in bytes
 * @return Virtual address on success, NULL on failure
 * @note Physical address can be obtained via system_dma_vaddr2paddr()
 */
void* system_dma_alloc(uint32_t size);

/**
 * @brief Allocate DMA memory with physical address
 * @param size Size in bytes
 * @param vaddr Output virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int system_dma_alloc_ex(uint32_t size, void **vaddr, uint64_t *paddr);

/**
 * @brief Free DMA memory
 * @param vaddr Virtual address
 * @return 0 on success, negative error code on failure
 */
int system_dma_free(void *vaddr);

/**
 * @brief Convert virtual address to physical address
 * @param vaddr Virtual address
 * @param paddr Output physical address
 * @return 0 on success, negative error code on failure
 */
int system_dma_vaddr2paddr(void *vaddr, uint64_t *paddr);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_MEMORY_H */

