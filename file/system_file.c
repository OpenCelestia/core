// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/file.
 *
 * System file operations implementation.
 * - Provides simple file read/write wrappers with unified error codes.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "system_file.h"
#include "system_error.h"
#include "log.h"



/* Log tag: Storage file utilities */
#define LOG_TAG "system_file"

/**
 * @brief Read data from a file.
 * @param file_path  Path to the file to read.
 * @param buffer     Buffer to store read data.
 * @param size       Maximum number of bytes to read.
 * @return Number of bytes read on success, negative error code on failure.
 */
int system_file_read(const char *file_path, char *buffer, size_t size)
{
    FILE *fp = NULL;
    size_t read_size = 0;

    if (file_path == NULL || buffer == NULL || size == 0) {
        return SYSTEM_ERROR_INVALID_PARAM;
    }

    fp = fopen(file_path, "rb");
    if (fp == NULL) {
        log_error("fopen(%s, rb) failed", file_path);
        return SYSTEM_ERROR_FILE_OPEN_FAILED;
    }

    read_size = fread(buffer, 1, size, fp);
    fclose(fp);

    return (int)read_size;
}

/**
 * @brief Write data to a file.
 * @param file_path  Path to the file to write.
 * @param buffer     Buffer containing data to write.
 * @param size       Number of bytes to write.
 * @return Number of bytes written on success, negative error code on failure.
 */
int system_file_write(const char *file_path, const char *buffer, size_t size)
{
    FILE *fp = NULL;
    size_t write_size = 0;

    if (file_path == NULL || buffer == NULL || size == 0) {
        return SYSTEM_ERROR_INVALID_PARAM;
    }

    fp = fopen(file_path, "wb");
    if (fp == NULL) {
        log_error("fopen(%s, wb) failed", file_path);
        return SYSTEM_ERROR_FILE_OPEN_FAILED;
    }

    write_size = fwrite(buffer, 1, size, fp);
    fclose(fp);

    return (int)write_size;
}

/**
 * @brief Read all data from a file.
 * @param file_path  Path to the file to read.
 * @param buffer     Buffer to store read data.
 * @param max_len    Maximum buffer length.
 * @return Number of bytes read on success, negative error code on failure.
 */
int system_file_read_all(const char *file_path, char *buffer, size_t max_len)
{
    FILE *fp = NULL;
    size_t read_size = 0;
    long file_size = 0;

    if (file_path == NULL || buffer == NULL || max_len == 0) {
        return SYSTEM_ERROR_INVALID_PARAM;
    }

    fp = fopen(file_path, "rb");
    if (fp == NULL) {
        log_error("fopen(%s, rb) failed", file_path);
        return SYSTEM_ERROR_FILE_OPEN_FAILED;
    }

    /* Get file size */
    fseek(fp, 0, SEEK_END);
    file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (file_size < 0) {
        fclose(fp);
        return SYSTEM_ERROR_FILE_OPEN_FAILED;
    }

    /* Read up to max_len bytes */
    read_size = fread(buffer, 1, (size_t)file_size < max_len ? (size_t)file_size : max_len - 1, fp);
    buffer[read_size] = '\0';  /* Null terminate */
    fclose(fp);

    return (int)read_size;
}

/**
 * @brief Get file size in bytes.
 * @param pc_file File path.
 * @return File size in bytes on success, -1 on failure.
 */
int system_get_file_size(char *pc_file)
{
    struct stat stat_buf ;
    memset( &stat_buf , 0 , sizeof( struct stat ) ) ;
    if( stat( pc_file , &stat_buf ) < 0 )
	{
        return -1 ;
    }
    return stat_buf.st_size ;
}

// eg: /ss/xxx/jjj/abc.mp4  ---->   abc.mp4
int system_get_file_name(char *pInput,char *pOutput,int iOutLen)
{
	if(pInput == NULL || pOutput == NULL || iOutLen <= 0)
	{
		return -1;
	}
	int i = 0;
	printf("input:%s \n",pInput);
	for(i = strlen(pInput) - 1; i >= 0; i--)
	{
		if(pInput[i] == '/')
		{
			break;
		}
	}

	if(i == -1)
	{
		i = 0;
		strncpy(pOutput,pInput,strlen(pInput) );
		printf("out:%s \n",pOutput);
		return 0;
	}
	
	if( strlen(pInput + i + 1) <= iOutLen )
	{
		strncpy(pOutput,pInput + i + 1,strlen(pInput + i + 1) );
		printf("out:%s \n",pOutput);
		return 0;
	}
	else
	{
		return -1;
	}

}

// eg: /ss/xxx/jjj/abc.mp4  ---->   /ss/xxx/jjj/
int system_get_file_path(char *pInput,char *pOutput,int iOutLen)
{
	if(pInput == NULL || pOutput == NULL || iOutLen <= 0)
	{
		return -1;
	}
	int i = 0;
	printf("input:%s \n",pInput);
	for(i = strlen(pInput) - 1; i >= 0; i--)
	{
		if(pInput[i] == '/')
		{
			break;
		}
	}

	if(i == -1)
	{
		i = 0;
		return -1;
	}
	
	if(i+1 <= iOutLen )
	{
		strncpy(pOutput,pInput,i+1);
		printf("out:%s \n",pOutput);
		return 0;
	}
	else
	{
		return -1;
	}

}

/**
 * @brief Check if file exists (internal function).
 * @param path File path to check.
 * @return 1 if file exists, 0 if not.
 * @note Internal function, not exposed in header file.
 */
static int system_has_file(char * path)
{
	if(access(path, F_OK) == 0)
	{
		return 1;
	}
	else
		return 0;
}
