// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/log.
 *
 * Background log writer for system/core.
 * Flushes log messages from circular buffer to rotating log files.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <time.h>

#include "system_types.h"

/* ========== Cross-module Dependencies (Exception Cases) ========== */
/*
 * Dependency: system_thread.h
 * Reason: Log writing requires a background thread to flush log messages from buffer to files
 *         without blocking the main thread. Uses THREAD_RUN_* macros for thread lifecycle management.
 * Usage: THREAD_RUN_DEF/START/STOP/CHECK macros to manage log_write_file_th thread
 * Note: This is an exception to the rule that feature modules should not depend on each other.
 */
#include "system_thread.h"

/*
 * Dependency: circular_buffer.h
 * Reason: Log system uses circular buffer to implement producer-consumer pattern.
 *         Log generation threads (producers) and log write thread (consumer) are decoupled for better performance.
 * Usage: CIRBUF_HANDLE for log message buffer, circular_buffer_read() to read messages
 * Note: This is an exception to the rule that feature modules should not depend on each other.
 */
#include "circular_buffer.h"
#include "system_time.h"

#include "log.h"
/* Error codes are defined in log.h */

/* Log tag for background log writer module */
#define LOG_TAG "LOG_WRITE"

#define LOG_WRITE_FILE_NAME1 "DevLog_a.log"
#define LOG_WRITE_FILE_NAME2 "DevLog_b.log"
#define LOG_WRITE_FILE_LEN   (32 * 1024)

REENTRY_INIT(LogWrite);
THREAD_RUN_DEF(LogWrite);

typedef struct
{
	circular_buffer_handle_t 	handle;
	int 			iReaderId;
	char*			buff;
}log_write_mgr;

static log_write_mgr stLogWriteMgr = {0};

static int log_write_info_callback(int level, char *str_t, long lTimeUS,char* log,int iLogLen)
{
	if(stLogWriteMgr.handle == NULL)
	{
		return LOG_OK;
    }

	unsigned char *pBuffTmp = NULL;
    char LogArr[][7] = {"fatal:","error:","warn :","info :","debug:"};

	pBuffTmp = circular_buffer_get_write_buffer(stLogWriteMgr.handle,1024);
	if(pBuffTmp == NULL)
    {
        log_error("circular_buffer_get_write_buffer failed in log_write_info_callback, error_code=%d", 
                  LOG_ERROR_OPERATION_FAILED);
		return LOG_ERROR_OPERATION_FAILED;
    }

    int len = snprintf((char*)pBuffTmp ,1024,"%s[%s.%03ld] %s", LogArr[level+1],str_t,lTimeUS / 1000,log);
	circular_buffer_put_write_buffer(stLogWriteMgr.handle,len);

return LOG_OK;
}
/**
 * @brief Background log file writing thread entry function.
 * @details Internal function only, used within this file.
 *          Continuously reads log data from circular buffer and writes to file.
 * @param pParam Pointer to log_write_mgr structure.
 * @return Thread exit code.
 */
static int log_write_file_th(void *pParam)
{
    log_write_mgr *this = (log_write_mgr *)pParam;

	this->handle = circular_buffer_create(128 * 1024);
	if(this->handle == NULL)
	{
		log_error("new circular buffer error.");
		return LOG_OK;
	}
    char cFileName1[128] = {0};
    sprintf(cFileName1,"%s/%s",log_get_save_path(),LOG_WRITE_FILE_NAME1);

    char cFileName2[128] = {0};
    sprintf(cFileName2,"%s/%s",log_get_save_path(),LOG_WRITE_FILE_NAME2);

    FILE *fd = fopen(cFileName1, "a+");
    if(NULL == fd)
	{
        log_error("fopen failed in log_write_file_th: file=%s, error_code=%d", cFileName1, LOG_ERROR_OPERATION_FAILED);
        return LOG_ERROR_OPERATION_FAILED;
    }

	long long llTimeS = system_get_sys_run_time64();
	fseek (fd, 0, SEEK_END);
	unsigned int unFileLen = ftell (fd);

	char *data = NULL;
	unsigned int unDataSize;
	this->iReaderId = circular_buffer_reader_create(this->handle,"LogWriteSave");

	while(THREAD_RUN_CHECK(LogWrite))
	{
		int iRet = circular_buffer_get_data(this->handle,this->iReaderId, (unsigned char **)(&this->buff),&unDataSize,0);
		if(iRet < 0)
		{
			/* No data currently available, sleep briefly to avoid busy loop */
			system_sleep_ms(100);
			continue;
		}

        long long llTimeE = system_get_sys_run_time64();
        /* Reopen file every 30 seconds to ensure log file rotation */
        if(llTimeE - llTimeS > 30 * 1000)
        {
            llTimeS = system_get_sys_run_time64();
            if(fd)
            {
                fclose(fd);
                fd = NULL;
            }
            fd = fopen(cFileName1, "a+");
            if(fd)
            {
                fseek (fd, 0, SEEK_END);
                unFileLen = ftell (fd);
            }
        }
        
        int nLen = fwrite(this->buff,1,unDataSize, fd);
        if(nLen > 0)
        {
            unFileLen +=  nLen;
            if(unFileLen >= LOG_WRITE_FILE_LEN)
            {
                remove(cFileName2);
                fclose(fd);
                fd = NULL;
        
                rename( cFileName1,cFileName2);  
        
                fd = fopen(cFileName1, "a+");
                if(NULL == fd)
                {
                    log_error("cFileName1 fopen error. \n");
                    break;
                }
                unFileLen = 0;
            }
        }
	}

	circular_buffer_reader_destroy(this->handle,this->iReaderId);
	circular_buffer_destroy(this->handle);
    this->handle = NULL;
	memset(this,0,sizeof(log_write_mgr));

	return LOG_OK;
}
int log_write_init()
{
    REENTRY_CHECK(LogWrite);

    log_print_set_save_file_cb(log_write_info_callback);
    THREAD_RUN_START(LogWrite, log_write_file_th, &stLogWriteMgr, -1, -1);

    REENTRY_START(LogWrite);

    return LOG_OK;
}

int log_write_deinit()
{
    REENTRY_CHECK_INIT_RETURN(LogWrite);
    THREAD_RUN_STOP(LogWrite);
    REENTRY_STOP(LogWrite);

    return LOG_OK;
}

