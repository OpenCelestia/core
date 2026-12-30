// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/log.
 *
 * Core logging module for system/core.
 * Provides formatted logging APIs and filtering for all system components.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <sys/time.h>
#include <time.h>
#include <fcntl.h>
#include <unistd.h>

#include "log.h"

/* ========== Cross-module Dependencies (Exception Cases) ========== */
/*
 * Dependency: system_config.h
 * Reason: Log file path needs to be obtained from the unified config path
 *         management module at runtime. Supports configurable log paths,
 *         falls back to default /tmp/mnt/log/ if not configured.
 * Usage: config_get_path_by_type(CONFIG_PATH_TYPE_LOG) to get log root path.
 * Note: This is an exception to the rule that feature modules should not depend
 *       on each other, but is allowed for centralized log configuration.
 */
#include "system_config.h"
/* Error codes are defined in log.h */


LOG_PRINT_CB log_print_cb = NULL;
LOG_SAVE_CB log_save_cb = NULL;
static char cLogFilePath[64] = {0};

/* print color define */
#define NONE          "\033[0m"             //close
#define NONE_N        "\033[0m\n"           //close and new_line
#define RED           "\033[1;31m"          //red
#define LIGHT_RED     "\033[0;31m"          //light red
#define GREEN         "\033[1;32m"          //green
#define LIGHT_GREEN   "\033[0;32m"          //light green
#define BLUE          "\033[1;34m"          //blue
#define LIGHT_BLUE    "\033[0;34m"          //light blue
#define DARK_GREY     "\033[1;30m"          //dark grey
#define LIGHT_GREY    "\033[0;37m"          //light grey
#define CYAN          "\033[1;36m"          //syan
#define LIGHT_CYAN    "\033[0;36m"          //light cyan
#define PURPLE        "\033[1;35m"          //purple
#define LIGHT_PURPLE  "\033[0;35m"          //light purple
#define BROWN         "\033[0;33m"          //brown
#define YELLOW        "\033[1;33m"          //yellow
#define WHITE         "\033[1;37m"          //white

#define MAX_TRACE_SIZE          (16)
#define LOG_BUF_LEN             (1024)

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif


static log_filter_info log_filter = {0};

#if defined(KERNEL_AOS)
/* AOS console writer state (see log_print). */
#include <pthread.h>
static pthread_mutex_t s_log_console_lock = PTHREAD_MUTEX_INITIALIZER;
static int s_console_fd = -1;
#endif

static int log_print(int level, const char* tag, char *str_t, long time_usec,char *buf)
{
#if defined(__has_include)
#if __has_include("config.h")
#include "config.h"
#endif
#endif
#if defined(KERNEL_AOS)
    /* AOS: stdout is often unbound, so write plain lines to /dev/console
     * (same path as boot_mark_early). No ANSI: escape fragments corrupt the
     * serial terminal. s_log_console_lock serializes writes; AOS serial
     * output shreds when two threads race mid-line. Other products keep the
     * colored printf below. */
    char full_buf[LOG_BUF_LEN + 128];
    int full_len;

    (void)level;
#ifdef CONFIG_LOG_RING_DEV
    /* mira: app logs go to /dev/mira_log (kernel chardev into the console
     * ring, the single queue kernel prints use). The closed /dev/console
     * stack appends CRLF per write (blank lines) and /dev/uart0 interleaves
     * with polling putch writers. Format keeps no trailing \n. */
    full_len = snprintf(full_buf, sizeof(full_buf), "[%s][%s %03ld] %s",
                        tag, str_t, time_usec / 1000, buf);
#else
    full_len = snprintf(full_buf, sizeof(full_buf), "[%s][%s %03ld] %s\n",
                        tag, str_t, time_usec / 1000, buf);
#endif
    if (full_len <= 0)
        return LOG_OK;
    if ((size_t)full_len >= sizeof(full_buf))
        full_len = (int)sizeof(full_buf) - 1;

    pthread_mutex_lock(&s_log_console_lock);
#ifdef CONFIG_LOG_RING_DEV
    if (s_console_fd < 0)
        s_console_fd = open("/dev/mira_log", O_WRONLY | O_NOCTTY);
    if (s_console_fd >= 0) {
        while (full_len > 0 && (full_buf[full_len - 1] == '\n' ||
                                full_buf[full_len - 1] == '\r'))
            full_len--;
        /* ring drain (uart_write) does no CR expansion: explicit \r\n */
        if (full_len >= (int)sizeof(full_buf) - 2)
            full_len = (int)sizeof(full_buf) - 3;
        full_buf[full_len++] = '\r';
        full_buf[full_len++] = '\n';
        full_buf[full_len] = '\0';
        if (write(s_console_fd, full_buf, (size_t)full_len) < 0) {
            close(s_console_fd);
            s_console_fd = -1;
        }
        pthread_mutex_unlock(&s_log_console_lock);
        return LOG_OK;
    }
    /* /dev/console fallback: put a \n back or its lines merge */
    if (full_len > 0 && full_buf[full_len - 1] != '\n' &&
        full_len < (int)sizeof(full_buf) - 1) {
        full_buf[full_len++] = '\n';
        full_buf[full_len] = '\0';
    }
#endif
    if (s_console_fd < 0)
        s_console_fd = open("/dev/console", O_WRONLY | O_NOCTTY);
    if (s_console_fd >= 0) {
        if (write(s_console_fd, full_buf, (size_t)full_len) < 0) {
            close(s_console_fd);
            s_console_fd = -1;
        }
    } else {
        (void)write(STDERR_FILENO, full_buf, (size_t)full_len);
    }
    pthread_mutex_unlock(&s_log_console_lock);
    return LOG_OK;
#else
/* color select and syslog write judge */
    switch (level) {
    case LOG_FATAL:
        /* error print, red color */
        printf(PURPLE"[%s][%s %03ld] %s"NONE, tag, str_t, time_usec/1000, buf);
        break;
    case LOG_ERROR:
        /* error print, red color */
        printf(LIGHT_RED"[%s][%s %03ld] %s"NONE, tag, str_t, time_usec/1000, buf);
        break;
    case LOG_WARNING:
        /* fatal print, yellow color */
        printf(YELLOW"[%s][%s %03ld] %s"NONE, tag,  str_t, time_usec/1000, buf);
        break;
    case LOG_INFO:
        /* info print, blue color */
        printf(LIGHT_GREEN"[%s][%s %03ld] %s"NONE, tag, str_t, time_usec/1000, buf);
        break;
    case LOG_DEBUG:
        /* Debug level: white color output */
        printf(WHITE"[%s][%s %03ld] %s"NONE, tag, str_t, time_usec/1000, buf);
        break;
    case LOG_VERBOSE:
        /* Verbose level: white color output */
        printf(WHITE"[%s][%s %03ld] %s"NONE, tag, str_t, time_usec/1000, buf);
        break;
    default:
        break;
    }
    return LOG_OK;
#endif
}

static int log_print_filter(int level,long long ptime,char* buf)
{

    if(ptime > 946684800)
    {
        if(log_filter.StartT != 0 && log_filter.EndT != 0)
        {
            if(ptime < log_filter.StartT || ptime > log_filter.EndT)
            {
                return LOG_ERROR_OPERATION_FAILED;
            }
        }
    }
    if((strlen(log_filter.KeyWord) > 0))
    {
        if(strstr(buf,log_filter.KeyWord) == NULL)
        {
            return LOG_ERROR_OPERATION_FAILED;
        }
    }
    
    return LOG_OK;
}

int log_print_base (int level, const char *tag, const char *file, const char *fun, int line, const char *fmt, ...)
{
    if (level > log_filter.Level)
    {
        return LOG_ERROR_OPERATION_FAILED;
    }

    if(log_filter.StartLine >= 0 && log_filter.EndLine > 0)
    {
        if(line < log_filter.StartLine || line > log_filter.EndLine)
        {
            return LOG_ERROR_OPERATION_FAILED;
        }
    }
    if(strlen(log_filter.Function) > 0)
    {
        if(strcmp(log_filter.Function,fun) != 0)
        {
            return LOG_ERROR_OPERATION_FAILED;
        }
    }

    char *p = NULL;
    int offset = 0;
    const char* pFileName = strrchr(file,'/');
    if(pFileName != NULL)
    {
        pFileName += 1;
    }
    else
    {
        pFileName = file;
    }
    if(strlen(log_filter.File) > 0)
    {
        if(strcmp(log_filter.File,pFileName) != 0)
        {
            return LOG_ERROR_OPERATION_FAILED;
        }
    }

    char buf[LOG_BUF_LEN] = {0};
    char ex_buf[256] = {0};
    sprintf(ex_buf,"[%s %s %d]:",pFileName,fun,line);
    int len = strlen(ex_buf);
    va_list args;

    va_start(args, fmt);
    int actual_len = vsnprintf(buf, LOG_BUF_LEN, fmt, args);
    va_end(args);

    if (actual_len + len > LOG_BUF_LEN)
    {
        offset = actual_len / LOG_BUF_LEN;
        p = (char *)malloc((offset + 1 + len) * LOG_BUF_LEN * sizeof(char));
        if (p == NULL)
        {
            return LOG_ERROR_MEMORY;
        }
        memset(p, 0, (offset + 1 + len) * LOG_BUF_LEN * sizeof(char));
        va_start(args, fmt);
        actual_len = vsnprintf(p, (offset + 1) * LOG_BUF_LEN, fmt, args);
        va_end(args);
    }
    struct timeval tv;
    time_t ptime;
    long time_usec;
    char str_t[26] = {0};
    struct tm *p_time;

    gettimeofday(&tv, NULL);

    ptime = tv.tv_sec;
    time_usec = tv.tv_usec;

    p_time = localtime(&ptime);

    strftime(str_t, 26, "%Y-%m-%d %H:%M:%S", p_time);

    time_t t;
    int ret = log_print_filter(level, time(&t),(actual_len > LOG_BUF_LEN) ? p : buf);
    if(ret != 0)
    {
        return LOG_ERROR_OPERATION_FAILED;
    }
    else
    {
        if(actual_len > LOG_BUF_LEN)
        {
            memmove(p + len,p,strlen(p) + 1);
            memcpy(p,ex_buf,len);
        }
        else
        {
            memmove(buf + len,buf,strlen(buf) + 1);
            memcpy(buf,ex_buf,len);
        }
    }
    if(log_print_cb != NULL)
    {
        log_print_cb(level, str_t, time_usec, (actual_len > LOG_BUF_LEN) ? p : buf,(actual_len) > LOG_BUF_LEN ? LOG_BUF_LEN : actual_len + len);
    }

    if(log_save_cb != NULL)
    {
        log_save_cb(level, str_t, time_usec, (actual_len > LOG_BUF_LEN) ? p : buf,(actual_len) > LOG_BUF_LEN ? LOG_BUF_LEN : actual_len + len);
    }

    log_print( level, tag, str_t, time_usec, (actual_len > LOG_BUF_LEN) ? p : buf);

    fflush(stdout);
    fflush(stderr);

    if (NULL != p)
    {
        free(p);
        p = NULL;
    }

    return LOG_OK;
}

int log_print_set_filter(log_filter_info *pLogFilterInfo)
{
    if(pLogFilterInfo == NULL)
    {
        return LOG_ERROR_OPERATION_FAILED;
    }

    if(memcmp(pLogFilterInfo,&log_filter,sizeof(log_filter_info)) == 0)
    {
        printf("input param is similar.\n");
        return LOG_OK;
    }

    memset(&log_filter,0,sizeof(log_filter_info));
    memcpy(&log_filter,pLogFilterInfo,sizeof(log_filter_info));

    return LOG_OK;
}

int log_print_set_cb(LOG_PRINT_CB cb)
{
    log_print_cb = cb;
    return LOG_OK;
}
int log_print_set_save_file_cb(LOG_SAVE_CB cb)
{
    log_save_cb = cb;
    return LOG_OK;
}

char *log_get_save_path()
{
    static int iRead = 0;

    if(iRead == 0)
    {
        const char *path = config_get_path_by_type(CONFIG_PATH_TYPE_LOG);
        const char *default_path = "/tmp/mnt/log/";

        /* Use configured log path if available, otherwise fallback to default. */
        if (path == NULL || path[0] == '\0')
        {
            path = default_path;
        }

        /* Copy to static buffer and ensure null-terminated. */
        strncpy(cLogFilePath, path, sizeof(cLogFilePath) - 1);
        cLogFilePath[sizeof(cLogFilePath) - 1] = '\0';

        printf("cLogFilePath:%s \n", cLogFilePath);

        /* Ensure log directory exists. */
        char cmd[192] = {0};
        snprintf(cmd, sizeof(cmd), "mkdir -p %s", cLogFilePath);
        system(cmd);
        iRead = 1;
    }

    return cLogFilePath;
}


void log_set_level(int log_level)
{
    log_filter_info stLogFilterInfo = {0};
    stLogFilterInfo.Level = log_level;

    log_print_set_filter(&stLogFilterInfo);
}



/* end of file */
