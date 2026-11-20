// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/time.
 *
 * System time operations implementation.
 * Provides helper functions to get timestamps, format time, and handle delays.
 */

#include <stdio.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <string.h>

#include "system_time.h"
/* Error codes are defined in system_time.h */
#include "log.h"

/* Log tag: time utilities module */
#define LOG_TAG "TIME_UTILS"

/* Global variable area */
static int g_iTimed = 0;

/**
 * @brief Set system time (in milliseconds).
 * @param input_time      Timestamp to set, in milliseconds.
 * @param tolerance_value Tolerance value in seconds. If the difference between current system timestamp and preset time is less than tolerance, system time will not be set.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on parameter error.
 */
int system_set_time(long long input_time, int tolerance_value)
{
    unsigned long long current_time = 0;
    if (system_get_time(&current_time) != TIME_OK) {
        return TIME_ERROR_OPERATION_FAILED;
    }

    struct timeval set_tv;
    set_tv.tv_sec = input_time / 1000;
    set_tv.tv_usec = (input_time % 1000) * 1000;

    if (current_time > input_time) {
        if ((current_time - input_time) > (unsigned long long)tolerance_value * 1000) {
            if (settimeofday(&set_tv, NULL) != 0) {
                return TIME_ERROR_OPERATION_FAILED;
            }
        }
    } else {
        if ((input_time - current_time) > (unsigned long long)tolerance_value * 1000) {
            if (settimeofday(&set_tv, NULL) != 0) {
                return TIME_ERROR_OPERATION_FAILED;
            }
        }
    }

    g_iTimed = 1;
    
    return TIME_OK;
}

int system_timed(void)
{
    return g_iTimed;
}

/**
 * @brief Get current time elapsed since GMT (in milliseconds).
 * @param out_time Output pointer to store elapsed time.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on parameter error.
 */
int system_get_time(unsigned long long *out_time)
{
    if (out_time == NULL) {
        return TIME_ERROR_INVALID_PARAM;
    }

    struct timeval tv;
    if (gettimeofday(&tv, NULL) != 0) {
        return TIME_ERROR_OPERATION_FAILED;
    }

    *out_time = (unsigned long long)tv.tv_sec * 1000 + (long long)tv.tv_usec / 1000;

    return TIME_OK;  
}

/**
 * @brief Get system running time (in milliseconds).
 * @return System running time in milliseconds, -1 on failure.
 */
long long system_get_sys_run_time64(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    return (long long)ts.tv_sec * 1000 + (long long)ts.tv_nsec / 1000000;
}

long long system_get_sys_run_time_ns(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    return (long long)ts.tv_sec * 1000000000LL + (long long)ts.tv_nsec;
}

long long system_get_sys_run_time_s(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
        return -1;
    }
    return (long long)ts.tv_sec;
}


/**
 * @brief Get local time (UTC+8) elapsed since GMT (in seconds).
 * @return Local time in seconds, -1 on failure.
 */
long long system_get_local_time64(void)
{
    time_t t;
    if (time(&t) == (time_t)-1) {
        return -1;
    }
    return (long long)t + 8 * 3600;
}

/**
 * @brief Get current time elapsed since GMT (in milliseconds).
 * @return Current time in milliseconds, -1 on failure.
 */
long long system_get_date_time64(void)
{
    struct timeval tv;
    if (gettimeofday(&tv, NULL) != 0) {
        return -1;
    }
    return (long long)tv.tv_sec * 1000 + (long long)tv.tv_usec / 1000;
}

/**
 * @brief Get current time string (format: HH:mm:ss).
 * @return Current time string (format: HH:mm:ss), NULL on failure.
 */
char* system_get_hms_time64(void)
{
    time_t current_time;
    struct tm *time_info;
    static char time_str[32];
    
    if (time(&current_time) == (time_t)-1) {
        return NULL;
    }
    
    time_info = gmtime(&current_time);
    if (time_info == NULL) {
        return NULL;
    }
    
    snprintf(time_str, sizeof(time_str), "%02d:%02d:%02d", 
             time_info->tm_hour, time_info->tm_min, time_info->tm_sec);
    
    return time_str;
}


/**
 * @brief Convert string to timestamp (format: 2016-04-06 10:06:06).
 * @param chTime Time string.
 * @return Seconds from 1970-01-01 00:00:00 +0000 (UTC), 0 on failure.
 */
long long system_string_to_seconds(char* chTime)
{
    if (chTime == NULL || strlen(chTime) != strlen("2016-04-06 10:06:06")) {
        return 0;
    }
        
    struct tm ts = {0};
    if (sscanf(chTime, "%04d-%02d-%02d %02d:%02d:%02d", 
               &ts.tm_year, &ts.tm_mon, &ts.tm_mday, 
               &ts.tm_hour, &ts.tm_min, &ts.tm_sec) != 6) {
        return 0;
    }

    ts.tm_year -= 1900;
    ts.tm_mon -= 1;
    time_t tt = mktime(&ts);
    return (tt == (time_t)-1) ? 0 : (long long)tt;
}

/**
 * @brief Convert string to timestamp (format: 2016-04-06T10:06:06).
 * @param chTime Time string.
 * @return Seconds from 1970-01-01 00:00:00 +0000 (UTC), 0 on failure.
 */
long long system_string_to_secondsT(char* chTime)
{
    if (chTime == NULL || strlen(chTime) != strlen("2016-04-06T10:06:06")) {
        return 0;
    }

    struct tm ts = {0};
    if (sscanf(chTime, "%04d-%02d-%02dT%02d:%02d:%02d", 
               &ts.tm_year, &ts.tm_mon, &ts.tm_mday, 
               &ts.tm_hour, &ts.tm_min, &ts.tm_sec) != 6) {
        return 0;
    }

    ts.tm_year -= 1900;
    ts.tm_mon -= 1;
    time_t tt = mktime(&ts);
    return (tt == (time_t)-1) ? 0 : (long long)tt;
}

/**
 * @brief Convert time parameters to timestamp.
 * @param iYear Year.
 * @param iMon  Month.
 * @param iDay  Day.
 * @param iH    Hour.
 * @param iM    Minute.
 * @param iS    Second.
 * @return Seconds from 1970-01-01 00:00:00 +0000 (UTC), -1 on failure.
 */
long long system_time_to_seconds(int iYear, int iMon, int iDay, int iH, int iM, int iS)
{
    if (iYear <= 0) {
        return -1;
    }
    if (iMon < 1 || iMon > 12) {
        return -1;
    }
    if (iDay < 1 || iDay > 31) {
        return -1;
    }
    if (iH < 0 || iH > 23) {
        return -1;
    }
    if (iM < 0 || iM > 59 || iS < 0 || iS > 59) {
        return -1;
    }

    struct tm ts = {0};
    ts.tm_year = iYear - 1900;
    ts.tm_mon = iMon - 1;  // 0-11
    ts.tm_mday = iDay;
    ts.tm_hour = iH;
    ts.tm_min = iM;
    ts.tm_sec = iS;

    time_t tt = mktime(&ts);
    return (tt == (time_t)-1) ? -1 : (long long)tt;
}

/**
 * @brief Convert timestamp to string (format: yyyy-MM-ddTHH:mm:ss).
 * @param secs Timestamp.
 * @return Time string, NULL on failure.
 */
char* system_seconds_to_stringT(time_t secs)
{
    static char time_str[20] = {0};

    struct tm *value = localtime(&secs);
    if (value == NULL) {
        return NULL;
    }
    
    snprintf(time_str, sizeof(time_str), "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d",
             (1900 + value->tm_year), (value->tm_mon + 1), value->tm_mday,
             value->tm_hour, value->tm_min, value->tm_sec);

    return time_str;
}

/**
 * @brief Get current date-time string (format: yyyy-MM-ddTHH:mm:ss).
 * @return Date-time string, NULL on failure.
 */
char* system_get_date_to_string(void)
{
    static char time_str[20] = {0};
    time_t t = time(NULL);
    
    if (t == (time_t)-1) {
        return NULL;
    }

    struct tm *value = localtime(&t);
    if (value == NULL) {
        return NULL;
    }
    
    snprintf(time_str, sizeof(time_str), "%.4d-%.2d-%.2dT%.2d:%.2d:%.2d",
             (1900 + value->tm_year), (value->tm_mon + 1), value->tm_mday,
             value->tm_hour, value->tm_min, value->tm_sec);

    return time_str;
}

/**
 * @brief Get current year, month and day.
 * @param pYear Output pointer for year.
 * @param pMon  Output pointer for month.
 * @param pDay  Output pointer for day.
 * @return TIME_OK on success, TIME_ERROR_INVALID_PARAM on parameter error.
 */
int system_get_year_mon_day(int *pYear, int *pMon, int *pDay)
{
    time_t t = time(NULL);
    if (t == (time_t)-1) {
        return TIME_ERROR_OPERATION_FAILED;
    }

    struct tm *value = localtime(&t);
    if (value == NULL) {
        return TIME_ERROR_OPERATION_FAILED;
    }

    if (pYear) {
        *pYear = 1900 + value->tm_year;
    }

    if (pMon) {
        *pMon = value->tm_mon + 1;
    }

    if (pDay) {
        *pDay = value->tm_mday;
    }

    return TIME_OK;
}

/**
 * @brief Sleep for specified milliseconds.
 * @param ms Milliseconds to sleep.
 * @return TIME_OK on success, TIME_ERROR_OPERATION_FAILED on failure.
 */
int system_sleep_ms(unsigned int ms)
{
    if (ms == 0) {
        return TIME_OK;
    }
    
    // Use usleep to implement millisecond-level sleep
    // usleep parameter is in microseconds, 1 millisecond = 1000 microseconds
    if (usleep(ms * 1000) == 0) {
        return TIME_OK;
    }
    
    return TIME_ERROR_OPERATION_FAILED;
}

