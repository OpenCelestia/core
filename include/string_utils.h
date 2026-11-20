// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/str.
 *
 * String utilities interfaces.
 * Provides helper functions for case conversion and safe string operations.
 */
#ifndef SYSTEM_CORE_STRING_UTILS_H
#define SYSTEM_CORE_STRING_UTILS_H

#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== String Utils Module Base Error Codes ========== */
#define STRING_UTILS_OK                     SYSTEM_SUCCESS
#define STRING_UTILS_ERROR_INVALID_PARAM    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_INVALID_PARAM)
#define STRING_UTILS_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_OPERATION_FAILED)

/* ========== String Utils Module Specific Error Codes ========== */
#define STRING_UTILS_ERROR_TOO_LONG      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, 0x0019)

typedef system_error_t string_utils_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief Convert string to uppercase.
 * @param str Input/output string pointer.
 * @return STRING_UTILS_OK on success, STRING_UTILS_ERROR_INVALID_PARAM on invalid parameter.
 */
int string_toupper(char* str);

/**
 * @brief Find string in buffer.
 * @param buf Buffer to search in.
 * @param buf_len Buffer length.
 * @param finding_str String to find.
 * @param finding_len Length of string to find.
 * @param direction Search direction: 0 for forward, 1 for backward.
 * @return Position index if found, -1 if not found.
 */
int string_find(const char* buf, int buf_len, const char* finding_str, int finding_len, int direction);

/**
 * @brief Find process by name.
 * @param process_name Process name to search for.
 * @return Number of matching processes, -1 on failure.
 */
int process_find(const char* process_name);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_STRING_UTILS_H */

