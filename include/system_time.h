// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/time.
 *
 * Unified time utilities interfaces.
 */

#ifndef SYSTEM_CORE_SYSTEM_TIME_H
#define SYSTEM_CORE_SYSTEM_TIME_H

#include <time.h>
#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Time Module Base Error Codes ========== */
#define TIME_OK                      SYSTEM_SUCCESS
#define TIME_ERROR_INVALID_PARAM     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, ERROR_INVALID_PARAM)
#define TIME_ERROR_NOT_INIT          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, ERROR_NOT_INIT)
#define TIME_ERROR_TIMEOUT           SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, ERROR_TIMEOUT)
#define TIME_ERROR_OPERATION_FAILED  SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, ERROR_OPERATION_FAILED)

/* ========== Time Module Specific Error Codes ========== */
#define TIME_ERROR_INVALID_FORMAT        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, 0x0017)
#define TIME_ERROR_TIMER_CREATE_FAILED   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, 0x0018)
#define TIME_ERROR_TIMER_START_FAILED    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, 0x0019)
#define TIME_ERROR_TIMER_STOP_FAILED     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_TIME, 0x001A)

typedef system_error_t time_error_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief Get elapsed time since epoch in milliseconds.
 * @param out_time Output pointer to store elapsed time in milliseconds.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int system_get_time(unsigned long long *out_time);

/**
 * @brief Set system time.
 * @details Sets the system time if the difference between current time and input_time exceeds the tolerance value.
 * @param input_time Timestamp to set in milliseconds.
 * @param tolerance_value Tolerance value in seconds. If the difference is less than this, system time won't be updated.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int system_set_time(long long input_time, int tolerance_value);

/**
 * @brief Check if system time has been synchronized.
 * @return 1 if synchronized, 0 if not.
 */
int system_timed(void);

/**
 * @brief Get system uptime in milliseconds.
 * @return System uptime in milliseconds.
 */
long long system_get_sys_run_time64(void);

/**
 * @brief Get system uptime in seconds.
 * @return System uptime in seconds.
 */
long long system_get_sys_run_time_s(void);

/**
 * @brief Get system uptime in nanoseconds.
 * @return System uptime in nanoseconds.
 */
long long system_get_sys_run_time_ns(void);

/**
 * @brief Get current time since epoch in milliseconds.
 * @return Current time in milliseconds since epoch.
 */
long long system_get_date_time64(void);

/**
 * @brief Get local time (UTC+8) since epoch in seconds.
 * @return Local time in seconds since epoch.
 */
long long system_get_local_time64(void);

/**
 * @brief Get current time string in HH:mm:ss format.
 * @return Pointer to time string in HH:mm:ss format.
 */
char* system_get_hms_time64(void);

/**
 * @brief Convert time string to timestamp.
 * @details Parses time string in format "2016-04-06 10:06:06".
 * @param chTime Input time string.
 * @return Seconds since 1970-01-01 00:00:00 +0000 (UTC), 0 on failure.
 */
long long system_string_to_seconds(char* chTime);

/**
 * @brief Convert time string to timestamp.
 * @details Parses time string in format "2016-04-06T10:06:06".
 * @param chTime Input time string.
 * @return Seconds since 1970-01-01 00:00:00 +0000 (UTC), 0 on failure.
 */
long long system_string_to_secondsT(char* chTime);

/**
 * @brief Convert time components to timestamp.
 * @param iYear Year.
 * @param iMon Month (1-12).
 * @param iDay Day (1-31).
 * @param iH Hour (0-23).
 * @param iM Minute (0-59).
 * @param iS Second (0-59).
 * @return Seconds since 1970-01-01 00:00:00 +0000 (UTC), -1 on failure.
 */
long long system_time_to_seconds(int iYear, int iMon, int iDay, int iH, int iM, int iS);

/**
 * @brief Convert timestamp to time string.
 * @details Formats timestamp as "yyyy-MM-ddTHH:mm:ss".
 * @param secs Input timestamp in seconds.
 * @return Pointer to formatted time string.
 */
char* system_seconds_to_stringT(time_t secs);

/**
 * @brief Get current date-time string.
 * @details Returns current date-time in format "yyyy-MM-ddTHH:mm:ss".
 * @return Pointer to formatted date-time string.
 */
char* system_get_date_to_string(void);

/**
 * @brief Get current year, month and day.
 * @param pYear Output pointer for year.
 * @param pMon Output pointer for month.
 * @param pDay Output pointer for day.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on invalid parameter.
 */
int system_get_year_mon_day(int *pYear, int *pMon, int *pDay);

/**
 * @brief Sleep for specified milliseconds.
 * @param ms Milliseconds to sleep.
 * @return TIME_OK on success, TIME_ERROR_OPERATION_FAILED on failure.
 */
int system_sleep_ms(unsigned int ms);

/**
 * @brief Process time measurement macro.
 * @details Measures the execution time of a process in microseconds.
 *          Uses system_get_sys_run_time64() for timing.
 * @param process Process/statement to measure.
 * @return Execution time in microseconds.
 */
#define SYSTEM_PROCESS_TIME(process) \
		({\
			unsigned long long us = system_get_sys_run_time64() * 1000;\
			process;\
			system_get_sys_run_time64 ()* 1000 - us;\
		})

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_TIME_H */

