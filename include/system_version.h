// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * System core version definitions.
 * Provides version macros and helper functions for compile-time and runtime checks.
 */

#ifndef SYSTEM_CORE_SYSTEM_VERSION_H
#define SYSTEM_CORE_SYSTEM_VERSION_H

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Version Macros
 * ============================================================================
 *
 * The version here reflects the system/core layer version and follows
 * semantic-style versioning: MAJOR.MINOR.PATCH.
 *
 * For this codebase (celestia_V0.12), we map:
 *   MAJOR = 0
 *   MINOR = 12
 *   PATCH = 0
 */

#define SYSTEM_CORE_VERSION_MAJOR 0
#define SYSTEM_CORE_VERSION_MINOR 12
#define SYSTEM_CORE_VERSION_PATCH 0

/**
 * @brief Packed integer version (for numeric comparisons).
 * @details Encodes major, minor and patch into a single 32-bit integer:
 *          (MAJOR << 16) | (MINOR << 8) | PATCH.
 */
#define SYSTEM_CORE_VERSION_CODE \
    ((SYSTEM_CORE_VERSION_MAJOR << 16) | \
     (SYSTEM_CORE_VERSION_MINOR << 8)  | \
      SYSTEM_CORE_VERSION_PATCH)

/**
 * @brief Helper macro to build version code from components.
 */
#define SYSTEM_CORE_MAKE_VERSION(major, minor, patch) \
    (((major) << 16) | ((minor) << 8) | (patch))

/**
 * @brief Get system/core version as a string literal.
 * @return Constant string in the form "MAJOR.MINOR.PATCH".
 */
static inline const char* system_core_version_string(void)
{
    return "0.12.0";
}

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_VERSION_H */


