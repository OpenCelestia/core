// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System reentry protection macros.
 * Provides macros for preventing reentrant function calls.
 *
 * @note Macros that use log_error (REENTRY_CHECK, REENTRY_CHECK_INIT_RETURN,
 *       REENTRY_CHECK_INIT_RETURN_NULL) require log.h to be included and
 *       LOG_TAG to be defined before using these macros.
 */

#ifndef SYSTEM_CORE_SYSTEM_REENTRY_H
#define SYSTEM_CORE_SYSTEM_REENTRY_H

#ifndef SYSTEM_CORE_SYSTEM_TYPES_H
#include "system_types.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Reentry Protection Macros
 * ============================================================================ */

/**
 * @brief Initialize reentry protection for a module.
 * @details Declares a static reentry flag variable for the specified module.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_INIT(ModuleName) \
    static int Reentry##ModuleName = 0;

/**
 * @brief Start reentry protection.
 * @details Increments the reentry counter for the module.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_START(ModuleName) \
    do { \
        Reentry##ModuleName++; \
    } while (0)

/**
 * @brief Stop reentry protection.
 * @details Resets the reentry counter for the module.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_STOP(ModuleName) \
    do { \
        Reentry##ModuleName = 0; \
    } while (0)

/**
 * @brief Check reentry protection and return if already in use.
 * @details If the module is already in use, logs an error and returns 0.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_CHECK(ModuleName) \
    do { \
        if (Reentry##ModuleName) { \
            log_error("%s[%d]\n", #ModuleName, __LINE__); \
            return 0; \
        } \
    } while (0)

/**
 * @brief Check reentry protection without logging.
 * @details If the module is already in use, returns 0 without logging.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_CHECK_NO_PRINT(ModuleName) \
    do { \
        if (Reentry##ModuleName) { \
            return 0; \
        } \
    } while (0)

/**
 * @brief Get reentry initialization status.
 * @details Returns the current reentry counter value.
 * @param ModuleName Module name identifier.
 * @return Reentry counter value (0 if not initialized, >0 if in use).
 */
#define REENTRY_GET_INIT_STATUS(ModuleName) \
    (Reentry##ModuleName)

/**
 * @brief Check if module is initialized and return error if not.
 * @details If the module is not initialized (counter is 0), logs an error
 *          and returns -1.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_CHECK_INIT_RETURN(ModuleName) \
    do { \
        if (Reentry##ModuleName == 0) { \
            log_error("%s %s[%d] No Init.please check.\n", \
                      __FUNCTION__, #ModuleName, __LINE__); \
            return -1; \
        } \
    } while (0)

/**
 * @brief Check if module is initialized and return NULL if not.
 * @details If the module is not initialized (counter is 0), logs an error
 *          and returns NULL.
 * @param ModuleName Module name identifier.
 */
#define REENTRY_CHECK_INIT_RETURN_NULL(ModuleName) \
    do { \
        if (Reentry##ModuleName == 0) { \
            log_error("%s %s[%d] No Init.please check.\n", \
                      __FUNCTION__, #ModuleName, __LINE__); \
            return NULL; \
        } \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_REENTRY_H */

