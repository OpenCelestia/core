// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * Unified logging system interfaces.
 * Provides log level definitions and logging functions.
 */

#ifndef SYSTEM_CORE_LOG_H
#define SYSTEM_CORE_LOG_H

#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Log Module Base Error Codes ========== */
#define LOG_OK                       SYSTEM_SUCCESS
#define LOG_ERROR_INVALID_PARAM      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, ERROR_INVALID_PARAM)
#define LOG_ERROR_NOT_INIT           SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, ERROR_NOT_INIT)
#define LOG_ERROR_MEMORY             SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, ERROR_MEMORY)
#define LOG_ERROR_OPERATION_FAILED   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, ERROR_OPERATION_FAILED)

/* ========== Log Module Specific Error Codes ========== */
#define LOG_ERROR_INVALID_LEVEL      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, 0x0017)
#define LOG_ERROR_FILE_OPEN_FAILED   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, 0x0018)
#define LOG_ERROR_WRITE_FAILED       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, 0x0019)
#define LOG_ERROR_BUFFER_FULL        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_LOG, 0x001A)

typedef system_error_t log_error_t;

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Log level enumeration.
 * @details Log levels from highest to lowest priority:
 *   1. LOG_FATAL: Fatal errors that cause system termination
 *   2. LOG_ERROR: Error conditions (system function failures, self-defined errors)
 *   3. LOG_WARNING: Warning conditions
 *   4. LOG_INFO: Normal but significant messages (e.g., watchdog feed)
 *   5. LOG_DEBUG: Debug messages
 *   6. LOG_VERBOSE: Verbose messages for detailed tracing
 */

enum COMMON_LOG_LEVEL {
    LOG_FATAL = -1,
    LOG_ERROR,
    LOG_WARNING,
    LOG_INFO,
    LOG_DEBUG,
    LOG_VERBOSE,
};

typedef struct
{
    int Level;
    char File[128];
    char Function[64];
    char KeyWord[64];

    int StartLine;
    int EndLine;

    long long StartT;
    long long EndT;
} log_filter_info;

typedef int (*LOG_PRINT_CB)(int level, char *str_t, long lTimeUS,char* log,int iLogLen);
typedef int (*LOG_SAVE_CB)(int level, char *str_t, long lTimeUS,char* log,int iLogLen);

int log_print_base(int level, const char* tag,  const char *file, const char *fun, int line, const char *fmt, ...)__attribute__((format(printf, 6, 7)));

int log_print_set_filter(log_filter_info *pLogFilterInfo);

int log_print_set_cb(LOG_PRINT_CB cb);
int log_print_set_save_file_cb(LOG_SAVE_CB cb);
char *log_get_save_path();

void log_set_level(int log_level);

/* ========== Log File Writing Interface ========== */
int log_write_init(void);
int log_write_deinit(void);

#define log_error(fmt, arg...) \
            log_print_base(LOG_ERROR, LOG_TAG, __FILE__,__FUNCTION__, __LINE__,fmt"\n", ##arg)
#define log_warn(fmt, arg...) \
            log_print_base( LOG_WARNING, LOG_TAG, __FILE__, __FUNCTION__, __LINE__,fmt"\n", ##arg)
#define log_info(fmt, arg...) \
            log_print_base(LOG_INFO, LOG_TAG,__FILE__, __FUNCTION__, __LINE__,fmt"\n",##arg)
#define log_debug(fmt, arg...) \
            log_print_base( LOG_DEBUG, LOG_TAG, __FILE__, __FUNCTION__, __LINE__, fmt"\n",##arg)
#define log_verbose(fmt, arg...) \
            log_print_base( LOG_VERBOSE, LOG_TAG, __FILE__, __FUNCTION__, __LINE__, fmt"\n",##arg)

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_LOG_H */

