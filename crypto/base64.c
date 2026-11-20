// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/crypto.
 *
 * Base64 encoding/decoding implementation for system/core.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base64.h"
/* Error codes are defined in base64.h */
#include "log.h"
#include "system_types.h"

/* Log tag: base64 module */
#define LOG_TAG "CRYPTO_BASE64"

static const uint8_t k_base64_table[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/**
 * @brief Calculate base64 encoded length for given input length.
 * @param input_length Input data length in bytes.
 * @return Required output buffer size including null terminator.
 */
static size_t base64_encoded_length(size_t input_length) {
    return (input_length * 4 / 3 + 4) + 1; /* includes trailing '\0' */
}

/**
 * @brief Encode binary data to base64 string.
 * @param input           Pointer to input binary data.
 * @param input_length    Length of input data in bytes.
 * @param output          Output buffer for base64 string.
 * @param output_capacity Capacity of output buffer in bytes.
 * @return 0 on success, CRYPTO_ERROR_INVALID_PARAM on invalid parameter,
 *         CRYPTO_ERROR_MEMORY on insufficient output buffer.
 */
int base64_encode(const uint8_t *input, size_t input_length, uint8_t *output, size_t output_capacity)
{
    const uint8_t *cursor = NULL;
    const uint8_t *end = NULL;
    uint8_t *pos = NULL;

    if (input == NULL || output == NULL) {
        return CRYPTO_ERROR_INVALID_PARAM;
    }

    if (input_length == 0) {
        if (output_capacity == 0) {
            return CRYPTO_ERROR_INVALID_PARAM;
        }
        output[0] = '\0';
        return 0;
    }

    if (output_capacity < base64_encoded_length(input_length)) {
        log_error("Output buffer too small in base64_encode: required=%zu, available=%zu, error_code=%d", 
                  base64_encoded_length(input_length), output_capacity, CRYPTO_ERROR_MEMORY);
        return CRYPTO_ERROR_MEMORY;
    }

    cursor = input;
    end = input + input_length;
    pos = output;

    while (end - cursor >= 3) {
        *pos++ = k_base64_table[cursor[0] >> 2];
        *pos++ = k_base64_table[((cursor[0] & 0x03) << 4) | (cursor[1] >> 4)];
        *pos++ = k_base64_table[((cursor[1] & 0x0f) << 2) | (cursor[2] >> 6)];
        *pos++ = k_base64_table[cursor[2] & 0x3f];
        cursor += 3;
    }

    if (end - cursor) {
        *pos++ = k_base64_table[cursor[0] >> 2];
        if (end - cursor == 1) {
            *pos++ = k_base64_table[(cursor[0] & 0x03) << 4];
            *pos++ = '=';
        } else {
            *pos++ = k_base64_table[((cursor[0] & 0x03) << 4) |
                                    (cursor[1] >> 4)];
            *pos++ = k_base64_table[(cursor[1] & 0x0f) << 2];
        }
        *pos++ = '=';
    }

    *pos = '\0';
    return (int)(pos - output);
}

/**
 * @brief Build base64 decoding lookup table.
 * @param table Output table array (256 bytes).
 */
static void base64_build_decoding_table(uint8_t table[256])
{
    memset(table, 0x80, 256);
    for (size_t i = 0; i < sizeof(k_base64_table) - 1; i++) {
        table[k_base64_table[i]] = (uint8_t)i;
    }
    table['='] = 0;
}

/**
 * @brief Decode base64 string to binary data.
 * @param input           Pointer to input base64 string.
 * @param input_length    Length of input string in bytes.
 * @param output          Output buffer for binary data.
 * @param output_capacity Capacity of output buffer in bytes.
 * @return Number of bytes decoded on success, CRYPTO_ERROR_INVALID_PARAM on invalid parameter,
 *         CRYPTO_ERROR_INVALID_DATA on invalid base64 format, CRYPTO_ERROR_MEMORY on insufficient output buffer,
 *         CRYPTO_ERROR_DECODE_FAILED on decode failure.
 */
int base64_decode(const uint8_t *input, size_t input_length, uint8_t *output, size_t output_capacity)
{
    uint8_t decode_table[256];
    uint8_t block[4];
    uint8_t quartet[4];
    uint8_t *pos = NULL;
    size_t quartet_len = 0;
    size_t padding_aware_len = 0;

    if (input == NULL || output == NULL) {
        return CRYPTO_ERROR_INVALID_PARAM;
    }

    if (input_length == 0) {
        if (output_capacity == 0) {
            return CRYPTO_ERROR_INVALID_PARAM;
        }
        output[0] = '\0';
        return 0;
    }

    base64_build_decoding_table(decode_table);

    for (size_t i = 0; i < input_length; i++) {
        if (decode_table[input[i]] != 0x80) {
            padding_aware_len++;
        }
    }

    if (padding_aware_len == 0 || (padding_aware_len % 4) != 0) {
        log_error("Invalid base64 data format in base64_decode: padding_aware_len=%zu, error_code=%d", 
                  padding_aware_len, CRYPTO_ERROR_INVALID_DATA);
        return CRYPTO_ERROR_INVALID_DATA;
    }

    size_t expected_len = padding_aware_len / 4 * 3;
    if (output_capacity < expected_len) {
        log_error("Output buffer too small in base64_decode: required=%zu, available=%zu, error_code=%d", 
                  expected_len, output_capacity, CRYPTO_ERROR_MEMORY);
        return CRYPTO_ERROR_MEMORY;
    }

    pos = output;
    quartet_len = 0;
    for (size_t i = 0; i < input_length; i++) {
        uint8_t value = decode_table[input[i]];
        if (value == 0x80) {
            continue;
        }

        quartet[quartet_len] = input[i];
        block[quartet_len] = value;
        quartet_len++;

        if (quartet_len == 4) {
            *pos++ = (uint8_t)((block[0] << 2) | (block[1] >> 4));
            *pos++ = (uint8_t)((block[1] << 4) | (block[2] >> 2));
            *pos++ = (uint8_t)((block[2] << 6) | block[3]);
            quartet_len = 0;
        }
    }

    if (quartet_len != 0) {
        log_error("Base64 decode failed in base64_decode: incomplete quartet, error_code=%d", 
                  CRYPTO_ERROR_DECODE_FAILED);
        return CRYPTO_ERROR_DECODE_FAILED;
    }

    if (quartet[2] == '=') {
        pos -= 2;
    } else if (quartet[3] == '=') {
        pos--;
    }

    return (int)(pos - output);
}
