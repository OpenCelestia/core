// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System common macros.
 * This file aggregates general-purpose macros and includes specialized
 * macro headers for backward compatibility.
 * Can be included directly or indirectly via system_types.h.
 */

#ifndef SYSTEM_CORE_SYSTEM_MACROS_H
#define SYSTEM_CORE_SYSTEM_MACROS_H

#ifndef SYSTEM_CORE_SYSTEM_TYPES_H
#include "system_types.h"
#endif

#include <stdio.h>
#include <stdlib.h>

/* ============================================================================
 * Packed Structure Macro
 * ============================================================================ */

/**
 * @brief Packed structure attribute macro.
 * @details Forces structure members to be packed without padding.
 *          On non-WIN32 platforms, uses GCC __attribute__((__packed__)).
 */
#ifndef __PACKED__
#if !defined(WIN32)
	#define __PACKED__        __attribute__ ((__packed__))
#else
	#define __PACKED__
#endif
#endif

/* ============================================================================
 * System Call Macros
 * ============================================================================ */

/**
 * @brief System call macro.
 * @details Executes a system command and outputs the result.
 * @param __cmd Command string with format specifiers.
 */
#ifndef SYSCALL
#define SYSCALL(__cmd...) \
    do { \
        char __result[1024]; \
        snprintf(__result, sizeof(__result), ##__cmd); \
        printf("# %s\r\n", __result); \
        system(__result); \
    } while (0)
#endif

/* ============================================================================
 * Memory Class Macros
 * ============================================================================ */

/**
 * @brief Thread stack size by memory class (CONFIG_MEM_COMPACT or not).
 */
#if defined(CONFIG_MEM_COMPACT)
#define SYSTEM_STACK_SIZE(compact, normal)      (compact)
#define SYSTEM_STACK_COMPACT(attr, size)        ((void)pthread_attr_setstacksize((attr), (size)))
#else
#define SYSTEM_STACK_SIZE(compact, normal)      (normal)
/** Keep the platform default stack unless the product is memory compact. */
#define SYSTEM_STACK_COMPACT(attr, size)        ((void)(attr))
#endif

/* ============================================================================
 * Include Specialized Macro Headers (Backward Compatibility)
 * ============================================================================ */

/* Include assertion and expectation macros */
#ifndef SYSTEM_CORE_SYSTEM_ASSERT_H
#include "system_assert.h"
#endif

/* Include debug and checkpoint macros */
#ifndef SYSTEM_CORE_SYSTEM_DEBUG_H
#include "system_debug.h"
#endif

/* Include reentry protection macros */
#ifndef SYSTEM_CORE_SYSTEM_REENTRY_H
#include "system_reentry.h"
#endif

#endif /* SYSTEM_CORE_SYSTEM_MACROS_H */

