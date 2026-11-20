// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/crypto.
 *
 * Base64 encoding/decoding module interfaces.
 */

#ifndef SYSTEM_CORE_BASE64_H
#define SYSTEM_CORE_BASE64_H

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
 * @brief Encode data to Base64 format.
 * @param input           Input data buffer.
 * @param input_length    Input data length in bytes.
 * @param output          Output buffer for Base64 encoded string.
 * @param output_capacity Output buffer capacity in bytes.
 * @return Number of encoded bytes (>=0) on success, CRYPTO_ERROR_* (<0) on failure.
 */
int base64_encode(const uint8_t *input, size_t input_length, uint8_t *output, size_t output_capacity);

/**
 * @brief Decode Base64 string to data.
 * @param input           Input Base64 string (must be valid, no spaces/newlines).
 * @param input_length    Input string length in bytes.
 * @param output          Output buffer for decoded data.
 * @param output_capacity Output buffer capacity in bytes.
 * @return Number of decoded bytes (>=0) on success, CRYPTO_ERROR_* (<0) on failure.
 */
int base64_decode(const uint8_t *input, size_t input_length, uint8_t *output, size_t output_capacity);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_BASE64_H */
