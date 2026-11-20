// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System assertion macros.
 * Provides runtime assertion and expectation checking macros.
 */

#ifndef SYSTEM_CORE_SYSTEM_ASSERT_H
#define SYSTEM_CORE_SYSTEM_ASSERT_H

#include <stdio.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Assertion Macros
 * ============================================================================ */

/**
 * @brief Runtime assertion macro.
 * @details If the expression evaluates to false, the program will terminate
 *          with an error message. Typically used for unit testing and
 *          rigorous logic validation. Assertions should be disabled in
 *          production code.
 * @param exp Expression to assert.
 */
#define SYSTEM_ASSERT(exp) \
    do { \
        if (!(exp)) { \
            printf("\"%s()\" Assertion Condition ( \"%s\" ) @ %d.\n", \
                   __PRETTY_FUNCTION__, #exp, __LINE__); \
            exit(1); \
        } \
    } while (0)

/**
 * @brief Assert that condition is true.
 * @param condition Condition to check.
 */
#define SYSTEM_ASSERT_TRUE(condition) \
    SYSTEM_ASSERT(condition)

/**
 * @brief Assert that condition is false.
 * @param condition Condition to check.
 */
#define SYSTEM_ASSERT_FALSE(condition) \
    SYSTEM_ASSERT(!(condition))

/* ============================================================================
 * Expectation Macros (Non-fatal Assertions)
 * ============================================================================ */

#ifndef SYSTEM_CORE_SYSTEM_TYPES_H
#include "system_types.h"
#endif

/**
 * @brief Condition test macro.
 * @details Tests if the condition is true. If false, optionally outputs
 *          a log message based on the verbose flag.
 * @param condition Condition to test.
 * @param __verbose Whether to output detailed log.
 * @return SYSTEM_true if condition is true, SYSTEM_false otherwise.
 */
#define SYSTEM_TEST(condition, __verbose) \
    ((condition) ? SYSTEM_true : \
        ((__verbose) ? \
            (printf("\033[40;31m\"%s:%d\" Condition ( \"%s\" ) Failed.\n\033[0m", \
                    __FILE__, __LINE__, #condition), SYSTEM_false) : SYSTEM_false))

/**
 * @brief Expect condition to be true (with verbose output).
 * @param condition Condition to check.
 * @return SYSTEM_true or SYSTEM_false.
 */
#define SYSTEM_EXPECT(condition) \
    SYSTEM_TEST(condition, SYSTEM_true)

/**
 * @brief Expect condition and return if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_RETURN(condition) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_false)) { \
            return; \
        } \
    } while (0)

/**
 * @brief Expect condition and return value if false.
 * @param condition Condition to check.
 * @param ret Return value if condition is false.
 */
#define SYSTEM_EXPECT_RETURN_VAL(condition, ret) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_false)) { \
            return (ret); \
        } \
    } while (0)

/**
 * @brief Expect condition and jump to label if false.
 * @param condition Condition to check.
 * @param location Label to jump to if condition is false.
 */
#define SYSTEM_EXPECT_JUMP(condition, location) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_false)) { \
            goto location; \
        } \
    } while (0)

/**
 * @brief Expect condition and break if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_BREAK(condition) \
    if (!SYSTEM_TEST(condition, SYSTEM_false)) { \
        break; \
    }

/**
 * @brief Expect condition and continue if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_CONTINUE(condition) \
    if (!SYSTEM_TEST(condition, SYSTEM_false)) { \
        continue; \
    }

/**
 * @brief Expect condition with verbose output and return if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_VERBOSE_RETURN(condition) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_true)) { \
            return; \
        } \
    } while (0)

/**
 * @brief Expect condition with verbose output and return value if false.
 * @param condition Condition to check.
 * @param ret Return value if condition is false.
 */
#define SYSTEM_EXPECT_VERBOSE_RETURN_VAL(condition, ret) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_true)) { \
            return (ret); \
        } \
    } while (0)

/**
 * @brief Expect condition with verbose output and jump to label if false.
 * @param condition Condition to check.
 * @param location Label to jump to if condition is false.
 */
#define SYSTEM_EXPECT_VERBOSE_JUMP(condition, location) \
    do { \
        if (!SYSTEM_TEST(condition, SYSTEM_true)) { \
            goto location; \
        } \
    } while (0)

/**
 * @brief Expect condition with verbose output and break if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_VERBOSE_BREAK(condition) \
    if (!SYSTEM_TEST(condition, SYSTEM_true)) { \
        break; \
    }

/**
 * @brief Expect condition with verbose output and continue if false.
 * @param condition Condition to check.
 */
#define SYSTEM_EXPECT_VERBOSE_CONTINUE(condition) \
    if (!SYSTEM_TEST(condition, SYSTEM_true)) { \
        continue; \
    }

/**
 * @brief Check return value and return error if non-zero.
 * @param condition Function call or expression that returns an error code.
 */
#define SYSTEM_CHECK0_RET_ERROR(condition) \
    do { \
        int iRet = (condition); \
        if (iRet != 0) { \
            printf("\n%s fun=%s line=%d iRet = %d  \n%s", \
                   "\033[40;31m", __FUNCTION__, __LINE__, iRet, "\033[0m"); \
            return (iRet); \
        } \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_ASSERT_H */

