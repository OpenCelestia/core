// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * Unified error code base definitions for system/core.
 * Provides error code domain, module, and encoding definitions.
 *
 * Error code structure:
 * - Bit 31: Sign bit (1=error, 0=success)
 * - Bit 24-30: Domain (7 bits, 0-127)
 * - Bit 16-23: Module (8 bits, 0-255)
 * - Bit 0-15: Error code (16 bits, 0-65535)
 *
 * Encoding format:
 * - Success: 0
 * - Error: -(domain << 24 | module << 16 | error_code)
 *
 * Note: Module-specific error codes are defined in their respective module directories:
 * - system/core/config/config_error.h - Config module error codes
 * - system/core/log/log_error.h - Log module error codes
 * - system/core/thread/thread_error.h - Thread module error codes
 */

#ifndef SYSTEM_CORE_SYSTEM_ERROR_H
#define SYSTEM_CORE_SYSTEM_ERROR_H

#include <stdint.h>
#include <errno.h>

/* Forward declaration: SYSTEM_SUCCESS is also defined in system_types.h for backward compatibility */
#ifndef SYSTEM_SUCCESS
#define SYSTEM_SUCCESS    0
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Type Definition
 * ============================================================================ */
typedef int32_t system_error_t;

/* ============================================================================
 * Domain Definitions
 * ============================================================================ */
#define SYSTEM_DOMAIN       0x00    /* system/core system layer */
#define FRAMEWORK_DOMAIN    0x01    /* framework layer */
#define HARDWARE_DOMAIN     0x02    /* hardware layer */
/* 0x03-0x7F reserved for future expansion */

/* ============================================================================
 * system/core Domain Module Code Definitions
 * ============================================================================ */
#define SYSTEM_MODULE_CORE          0x00    /* Core module */
#define SYSTEM_MODULE_CONFIG        0x01    /* Configuration management module */
#define SYSTEM_MODULE_LOG           0x02    /* Log module */
#define SYSTEM_MODULE_THREAD        0x03    /* Thread module */
#define SYSTEM_MODULE_MEMORY        0x04    /* Memory module */
#define SYSTEM_MODULE_STORAGE       0x05    /* Storage module */
#define SYSTEM_MODULE_TIME          0x06    /* Time module */
#define SYSTEM_MODULE_CRYPTO        0x07    /* Crypto module */
#define SYSTEM_MODULE_UTILS         0x08    /* Utils module */
#define SYSTEM_MODULE_WATCHDOG      0x09    /* Watchdog module */
#define SYSTEM_MODULE_SOC_PLATFORM  0x0A    /* SoC platform abstraction module */
/* 0x0B-0xFF reserved for future expansion */

/* ============================================================================
 * Framework Domain Module Code Definitions
 * ============================================================================ */
#define FRAMEWORK_MODULE_NETWORK         0x00    /* Network module */
#define FRAMEWORK_MODULE_NOTIFICATION    0x01    /* Notification module */
#define FRAMEWORK_MODULE_MULTIMEDIA      0x02    /* Multimedia module */
#define FRAMEWORK_MODULE_RUNTIME         0x03    /* Runtime module */
#define FRAMEWORK_MODULE_DRIVER          0x04    /* Driver module (deprecated, use FRAMEWORK_MODULE_DEVICE) */
#define FRAMEWORK_MODULE_DEVICE          0x04    /* Device Service module */
#define FRAMEWORK_MODULE_GUI             0x05    /* GUI module (deprecated, use FRAMEWORK_MODULE_UI) */
#define FRAMEWORK_MODULE_UI              0x05    /* UI module */
#define FRAMEWORK_MODULE_AI              0x06    /* AI module */
#define FRAMEWORK_MODULE_STORAGE         0x07    /* Storage module */
#define FRAMEWORK_MODULE_GATEWAY         0x08    /* Gateway module (protocol layer) */
#define FRAMEWORK_MODULE_NEBULA_PROTOCOL 0x09    /* Nebula protocol module */
/* 0x0A-0xFF reserved for future expansion */

/* ============================================================================
 * Hardware Domain Module Code Definitions
 * ============================================================================ */
#define HARDWARE_MODULE_WIFI            0x00    /* WiFi module */
#define HARDWARE_MODULE_AUDIO           0x01    /* Audio module */
#define HARDWARE_MODULE_CAMERA          0x02    /* Camera module */
#define HARDWARE_MODULE_VISION          0x03    /* Vision module (ISP, Motion Detect) */
#define HARDWARE_MODULE_DISPLAY         0x04    /* Display module */
#define HARDWARE_MODULE_DRIVER          0x05    /* Driver module (GPIO, PWM, Motor, etc.) */
#define HARDWARE_MODULE_GPU             0x06    /* GPU module */
#define HARDWARE_MODULE_OSD             0x07    /* OSD module */
#define HARDWARE_MODULE_INPUT           0x08    /* Input module */
#define HARDWARE_MODULE_AI              0x09    /* AI module */
#define HARDWARE_MODULE_ETHERNET        0x0A    /* Ethernet module */
#define HARDWARE_MODULE_IPU             0x0B    /* IPU module (canvas blit) */
/* 0x0C-0xFF reserved for future expansion */

/* ============================================================================
 * Base Error Code Definitions (16-bit, 0-65535, shared by all modules)
 * ============================================================================ */
#define ERROR_SUCCESS                 0x0000
#define ERROR_INVALID_PARAM           0x0001
#define ERROR_NOT_INIT                0x0002
#define ERROR_MEMORY                  0x0003
#define ERROR_TIMEOUT                 0x0004
#define ERROR_NOT_FOUND               0x0005
#define ERROR_ALREADY_EXISTS          0x0006
#define ERROR_BUSY                    0x0007
#define ERROR_IO                      0x0008
#define ERROR_PERMISSION_DENIED       0x0009
#define ERROR_NOT_SUPPORTED           0x000A
#define ERROR_INVALID_STATE           0x000B
#define ERROR_OPERATION_FAILED        0x000C
#define ERROR_DEVICE_NOT_AVAILABLE    0x000D
#define ERROR_CONFIG_ERROR            0x000E
#define ERROR_NETWORK                 0x000F
#define ERROR_CONNECTION_FAILED        0x0010
#define ERROR_QUEUE_FULL              0x0011
#define ERROR_QUEUE_EMPTY             0x0012
#define ERROR_CLIENT_FULL             0x0013
#define ERROR_INVALID_TYPE            0x0014
#define ERROR_NETWORK_UNREACHABLE     0x0015
#define ERROR_INTERFACE_NOT_FOUND     0x0016
/* 0x0017-0xFFFF reserved for module-specific error codes */

/* ============================================================================
 * Error Code Encoding Macros
 * ============================================================================ */
/**
 * @brief Build error code.
 * @param domain Module domain (0-127).
 * @param module Module code (0-255).
 * @param error Error code (0-65535).
 * @return Encoded error code (negative value).
 */
#define SYSTEM_ERROR_CODE(domain, module, error) \
    (-((int32_t)((domain) << 24) | ((module) << 16) | (error)))

/**
 * @brief Extract module domain from error code.
 * @param err Error code.
 * @return Module domain value.
 */
#define SYSTEM_ERROR_GET_DOMAIN(err) \
    (((uint32_t)(-(err)) >> 24) & 0x7F)

/**
 * @brief Extract module code from error code.
 * @param err Error code.
 * @return Module code value.
 */
#define SYSTEM_ERROR_GET_MODULE(err) \
    (((uint32_t)(-(err)) >> 16) & 0xFF)

/**
 * @brief Extract error code value from error code.
 * @param err Error code.
 * @return Error code value.
 */
#define SYSTEM_ERROR_GET_ERROR(err) \
    ((uint32_t)(-(err)) & 0xFFFF)

/* ============================================================================
 * system/core Core Module Error Code Definitions
 * ============================================================================ */
#define SYSTEM_SUCCESS               0
#define SYSTEM_FAILED                SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_OPERATION_FAILED)
#define SYSTEM_ERROR_INVALID_PARAM   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_INVALID_PARAM)
#define SYSTEM_ERROR_NOT_INIT        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_NOT_INIT)
#define SYSTEM_ERROR_MEMORY          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_MEMORY)
#define SYSTEM_ERROR_TIMEOUT         SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_TIMEOUT)
#define SYSTEM_ERROR_NOT_FOUND       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_NOT_FOUND)
#define SYSTEM_ERROR_ALREADY_EXISTS  SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_ALREADY_EXISTS)
#define SYSTEM_ERROR_BUSY            SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_BUSY)
#define SYSTEM_ERROR_IO              SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_IO)
#define SYSTEM_ERROR_PERMISSION_DENIED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_PERMISSION_DENIED)
#define SYSTEM_ERROR_NOT_SUPPORTED   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_NOT_SUPPORTED)
#define SYSTEM_ERROR_INVALID_STATE   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_INVALID_STATE)
#define SYSTEM_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_OPERATION_FAILED)
#define SYSTEM_ERROR_DEVICE_NOT_AVAILABLE SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_DEVICE_NOT_AVAILABLE)
#define SYSTEM_ERROR_CONFIG_ERROR    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_CONFIG_ERROR)
#define SYSTEM_ERROR_NETWORK         SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_NETWORK)
#define SYSTEM_ERROR_CONNECTION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_CONNECTION_FAILED)
#define SYSTEM_ERROR_QUEUE_FULL      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_QUEUE_FULL)
#define SYSTEM_ERROR_QUEUE_EMPTY    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_QUEUE_EMPTY)
#define SYSTEM_ERROR_CLIENT_FULL     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_CLIENT_FULL)
#define SYSTEM_ERROR_INVALID_TYPE    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_INVALID_TYPE)
#define SYSTEM_ERROR_NETWORK_UNREACHABLE SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_NETWORK_UNREACHABLE)
#define SYSTEM_ERROR_INTERFACE_NOT_FOUND SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, ERROR_INTERFACE_NOT_FOUND)
/* ============================================================================
 * File Operation Specific Error Codes (0x0017 - 0x001F)
 * ============================================================================ */
 #define SYSTEM_ERROR_FILE_NOT_FOUND        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, 0x0017)
 #define SYSTEM_ERROR_FILE_OPEN_FAILED      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, 0x0018)
 #define SYSTEM_ERROR_FILE_READ_FAILED      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, 0x0019)
 #define SYSTEM_ERROR_FILE_WRITE_FAILED     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, 0x001A)
/* ============================================================================
 * Error Code Utility Functions
 * ============================================================================ */
/**
 * @brief Convert standard errno to system error code.
 * @param errno_value Standard errno value.
 * @return System error code.
 */
static inline system_error_t system_error_from_errno(int errno_value) {
    if (errno_value == 0) {
        return SYSTEM_SUCCESS;
    }
    
    uint32_t error_code = ERROR_OPERATION_FAILED;
    switch (errno_value) {
        case EINVAL:
            error_code = ERROR_INVALID_PARAM;
            break;
        case ENOMEM:
            error_code = ERROR_MEMORY;
            break;
        case ETIMEDOUT:
            error_code = ERROR_TIMEOUT;
            break;
        case ENOENT:
            error_code = ERROR_NOT_FOUND;
            break;
        case EEXIST:
            error_code = ERROR_ALREADY_EXISTS;
            break;
        case EBUSY:
            error_code = ERROR_BUSY;
            break;
        case EIO:
            error_code = ERROR_IO;
            break;
        case EPERM:
        case EACCES:
            error_code = ERROR_PERMISSION_DENIED;
            break;
        case ENOSYS:
            error_code = ERROR_NOT_SUPPORTED;
            break;
        default:
            error_code = ERROR_OPERATION_FAILED;
            break;
    }
    
    return SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CORE, error_code);
}

/**
 * @brief Get error code description string.
 * @param error Error code.
 * @return Error description string.
 */
const char* system_error_to_string(system_error_t error);

/**
 * @brief Check if error code belongs to specified domain.
 * @param err Error code.
 * @param domain Module domain.
 * @return 1 if belongs, 0 if not.
 */
static inline int system_error_is_domain(system_error_t err, uint32_t domain) {
    return SYSTEM_ERROR_GET_DOMAIN(err) == domain;
}

/**
 * @brief Check if error code belongs to specified module.
 * @param err Error code.
 * @param domain Module domain.
 * @param module Module code.
 * @return 1 if belongs, 0 if not.
 */
static inline int system_error_is_module(system_error_t err, uint32_t domain, uint32_t module) {
    return system_error_is_domain(err, domain) && (SYSTEM_ERROR_GET_MODULE(err) == module);
}

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_ERROR_H */

