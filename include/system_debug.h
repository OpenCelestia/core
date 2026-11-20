// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System debug and checkpoint macros.
 * Provides debugging utilities for code tracing and checkpoint marking.
 */

#ifndef SYSTEM_CORE_SYSTEM_DEBUG_H
#define SYSTEM_CORE_SYSTEM_DEBUG_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Debug and Checkpoint Macros
 * ============================================================================ */

/**
 * @brief Code runtime checkpoint macro.
 * @details Executing this macro will output the file name and line number
 *          of the code location. Mainly used for locating code execution
 *          position during debugging.
 */
#define SYSTEM_CHECK_POINT() \
    do { \
        printf("\r\n--  @  %s:%d \r\n", __FILE__, __LINE__); \
    } while (0)

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_DEBUG_H */

