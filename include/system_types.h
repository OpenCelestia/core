// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System type definitions.
 * - Use standard C types from <stdint.h> (uint32_t, int32_t, uint64_t, etc.).
 * - All legacy AK_* and g* typedefs have been removed.
 * - Keep type system consistent with the hardware layer.
 */
#ifndef SYSTEM_CORE_SYSTEM_TYPES_H
#define SYSTEM_CORE_SYSTEM_TYPES_H

#include <stdio.h>
#include <stdint.h>

/* ============================================================================
 * Basic Constant Definitions
 * ============================================================================ */

#ifndef SYSTEM_false
#define SYSTEM_false (0)
#endif

#ifndef SYSTEM_true
#define SYSTEM_true (1)
#endif

#define TRUE	1
#define FALSE	0

/* ============================================================================
 * Common Error Code Definitions
 * ============================================================================ */

#ifndef SYSTEM_SUCCESS
#define SYSTEM_SUCCESS    0
#endif

/* Note: SYSTEM_FAILED is now defined in system_error.h as a structured error code.
 * Include system_error.h to use SYSTEM_FAILED or use specific module error codes.
 */

/* ============================================================================
 * Function Pointer Type Definitions (Using Standard C Types)
 * ============================================================================ */

/**
 * @brief Comparison function pointer type.
 * @param a First parameter.
 * @param b Second parameter.
 * @return Negative if a < b, 0 if a == b, positive if a > b.
 */
typedef int (*SYSTEM_COMPARE_FUNCTION)(const void* a, const void* b);

/**
 * @brief Comparison function pointer type with user data.
 * @param a First parameter.
 * @param b Second parameter.
 * @param user_data User data.
 * @return Negative if a < b, 0 if a == b, positive if a > b.
 */
typedef int (*SYSTEM_COMPARE_DATA_FUNCTION)(const void* a, const void* b, void* user_data);

/**
 * @brief Equality check function pointer type.
 * @param a First parameter.
 * @param b Second parameter.
 * @return Non-zero if equal, 0 if not equal.
 */
typedef int (*SYSTEM_EQUAL_FUNCTION)(const void* a, const void* b);

/**
 * @brief Destroy notification function pointer type.
 * @param data Data to be destroyed.
 */
typedef void (*SYSTEM_DESTROY_NOTIFY_FUNCTION)(void* data);

/**
 * @brief Generic function pointer type.
 * @param data Data.
 * @param user_data User data.
 */
typedef void (*SYSTEM_FUNC_FUNCTION)(void* data, void* user_data);

/**
 * @brief Hash function pointer type.
 * @param key Key value.
 * @return Hash value.
 */
typedef unsigned int (*SYSTEM_HASH_FUNCTION)(const void* key);

/**
 * @brief Hash table traversal function pointer type.
 * @param key Key value.
 * @param value Value.
 * @param user_data User data.
 */
typedef void (*SYSTEM_HASH_FOREACH_FUNCTION)(void* key, void* value, void* user_data);

/* ============================================================================
 * System Call Macros
 * ============================================================================ */

/* Macro definitions migrated to system_macros.h */

/* ============================================================================
 * Debug and Checkpoint Macros
 * ============================================================================ */

/* (Debug/assertion related macros migrated to system_macros.h) */

/* ============================================================================
 * Assertion Macros
 * ============================================================================ */

/* Assertion macros have been moved to system_macros.h */

/* ============================================================================
 * Condition Test and Expectation Macros
 * ============================================================================ */
/* Condition test macros have been moved to system_macros.h */

/* ============================================================================
 * Reentry Protection Macros
 * ============================================================================ */
/* Reentry protection macros have been moved to system_macros.h */

/* ============================================================================
 * Thread Run Macros
 * ============================================================================ */

/* Thread run macros are defined in system_thread.h */

#ifndef SYSTEM_TYPES_DISABLE_MACROS
#include "system_macros.h"
#endif

#endif /* SYSTEM_CORE_SYSTEM_TYPES_H */
