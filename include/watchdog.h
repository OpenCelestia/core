// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/watchdog.
 *
 * Low-level watchdog HAL — pure device wrapper.
 * No threads, no config files, no framework dependencies.
 * For the lifecycle-managed watchdog service (feed thread, reboot reason,
 * enable/disable), see framework/runtime/watchdog/.
 */
#ifndef SYSTEM_CORE_WATCHDOG_H
#define SYSTEM_CORE_WATCHDOG_H

#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Watchdog Module Base Error Codes ========== */
#define WATCHDOG_OK                       SYSTEM_SUCCESS
#define WATCHDOG_ERROR_INVALID_PARAM      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_WATCHDOG, ERROR_INVALID_PARAM)
#define WATCHDOG_ERROR_IO                 SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_WATCHDOG, ERROR_IO)
#define WATCHDOG_ERROR_OPERATION_FAILED   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_WATCHDOG, ERROR_OPERATION_FAILED)

/* ========== Watchdog Module Specific Error Codes ========== */
#define WATCHDOG_ERROR_OPEN_FAILED        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_WATCHDOG, 0x0017)
#define WATCHDOG_ERROR_FEED_FAILED        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_WATCHDOG, 0x0018)

typedef system_error_t watchdog_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief Open the watchdog device.
 * @param timeout_sec  Timeout in seconds (must be > 0). Opens /dev/watchdog and sets timeout.
 * @param fd           Output file descriptor on success.
 * @return WATCHDOG_OK on success, error code on failure.
 */
int dev_watchdog_open(int timeout_sec, int *fd);

/**
 * @brief Close the watchdog device.
 * @details Sets the timeout to "endless" before closing to avoid an unexpected reboot.
 * @param fd  Pointer to file descriptor (set to -1 on success).
 * @return WATCHDOG_OK on success, error code on failure.
 */
int dev_watchdog_close(int *fd);

/**
 * @brief Feed the watchdog (keep-alive ioctl).
 * @param fd  Open file descriptor.
 * @return WATCHDOG_OK on success, WATCHDOG_ERROR_FEED_FAILED on failure.
 */
int dev_watchdog_feed(int fd);

/**
 * @brief Set the watchdog timeout.
 * @param fd           Open file descriptor.
 * @param timeout_sec  Timeout in seconds (must be > 0).
 * @return WATCHDOG_OK on success, error code on failure.
 */
int dev_watchdog_set_timeout(int fd, int timeout_sec);

/**
 * @brief Trigger an immediate system reboot.
 * @details Calls reboot(2) directly. Does not record a reboot reason.
 */
void dev_watchdog_force_reboot(void);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_WATCHDOG_H */
