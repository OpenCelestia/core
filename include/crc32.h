// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/crypto.
 *
 * CRC32 checksum module interfaces.
 */

#ifndef SYSTEM_CORE_CRC32_H
#define SYSTEM_CORE_CRC32_H

#include <stddef.h>
#include <stdint.h>
#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Crypto Module Base Error Codes ========== */
#define CRYPTO_OK                    SYSTEM_SUCCESS
#define CRYPTO_ERROR_INVALID_PARAM   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, ERROR_INVALID_PARAM)
#define CRYPTO_ERROR_MEMORY          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, ERROR_MEMORY)
#define CRYPTO_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, ERROR_OPERATION_FAILED)

/* ========== Crypto Module Specific Error Codes ========== */
#define CRYPTO_ERROR_INVALID_DATA        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, 0x0017)
#define CRYPTO_ERROR_ENCODE_FAILED       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, 0x0018)
#define CRYPTO_ERROR_DECODE_FAILED       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, 0x0019)
#define CRYPTO_ERROR_CHECKSUM_MISMATCH   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CRYPTO, 0x001A)

typedef system_error_t crypto_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief CRC32 context structure.
 */
typedef struct {
    uint32_t value;
} crc32_context_t;

/**
 * @brief Initialize CRC32 context.
 * @param ctx Pointer to CRC32 context structure.
 * @return 0 on success, CRYPTO_ERROR_INVALID_PARAM on invalid parameter.
 */
int crc32_context_init(crc32_context_t *ctx);

/**
 * @brief Update CRC32 context with data.
 * @param ctx    Pointer to CRC32 context structure.
 * @param data   Pointer to input data buffer.
 * @param length Size of input data in bytes.
 * @return 0 on success, CRYPTO_ERROR_INVALID_PARAM on invalid parameter.
 */
int crc32_context_update(crc32_context_t *ctx, const void *data, size_t length);

/**
 * @brief Finalize CRC32 computation and get result.
 * @param ctx Pointer to CRC32 context structure.
 * @param crc Output pointer to store CRC32 value.
 * @return 0 on success, CRYPTO_ERROR_INVALID_PARAM on invalid parameter.
 */
int crc32_context_final(crc32_context_t *ctx, uint32_t *crc);

/**
 * @brief Compute CRC32 checksum for data buffer.
 * @param data   Pointer to input data buffer.
 * @param length Size of input data in bytes.
 * @return CRC32 checksum value, 0 if data is NULL.
 */
uint32_t crc32_compute(const void *data, size_t length);

/* Legacy compatibility */
typedef crc32_context_t CRC32_CTX;
static inline int crc32_init(CRC32_CTX *ctx) {
    return crc32_context_init(ctx);
}
static inline int crc32_update(CRC32_CTX *ctx, const void *buf, size_t size) {
    return crc32_context_update(ctx, buf, size);
}
static inline int crc32_final(CRC32_CTX *ctx, unsigned int *crc) {
    uint32_t result = 0;
    int ret = crc32_context_final(ctx, &result);
    if (ret == 0 && crc != NULL) {
        *crc = result;
    }
    return ret;
}
static inline unsigned int crc32(const void *buf, size_t size) {
    return crc32_compute(buf, size);
}

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_CRC32_H */

