// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/config.
 *
 * Configuration management module internal header.
 * References third-party iniparser and dictionary headers from third_party.
 */

#ifndef SYSTEM_CORE_CONFIG_INTERNAL_H
#define SYSTEM_CORE_CONFIG_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

// Include third-party iniparser headers
// Note: These headers are installed from third_party/iniparser to THIRD_PARTY_INSTALL_DIR
#include "dictionary.h"
#include "iniparser.h"

/* ============================================================================
 * Memory Utilities
 * ============================================================================ */

/**
 * @brief Free pointer and set it to NULL.
 * @param ptr Pointer to free.
 */
#ifndef FREE_POINT
#define FREE_POINT(ptr)      \
    do {                     \
        if ((ptr) != NULL) { \
            free(ptr);       \
            (ptr) = NULL;    \
        }                    \
    } while (0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_CONFIG_INTERNAL_H */

