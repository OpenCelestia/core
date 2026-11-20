// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/str.
 *
 * String utilities implementation.
 * Provides helper functions for case conversion and safe string operations.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "string_utils.h"
/* Error codes are defined in string_utils.h */
#include "log.h"

/* Log tag: string utilities module */
#define LOG_TAG "STRING_UTILS"

/**
 * @brief Convert string to uppercase.
 * @param str String to convert (modified in place).
 * @return STRING_UTILS_OK on success, STRING_UTILS_ERROR_INVALID_PARAM on parameter error.
 */
int string_toupper(char* str)
{
	if (str == NULL) {
		return STRING_UTILS_ERROR_INVALID_PARAM;
	}
	
	int len = (int)strlen(str);
	for (int i = 0; i < len; i++) {
		if (str[i] >= 'a' && str[i] <= 'z') {
			str[i] -= 32;
		}
	}
	
	return STRING_UTILS_OK;
}

/**
 * @brief Find string in buffer.
 * @param buf         Buffer to search in.
 * @param buf_len     Buffer length.
 * @param finding_str String to find.
 * @param finding_len Finding string length.
 * @param direction   Search direction (0=forward, non-0=backward).
 * @return Index of found string on success, -1 on failure.
 */
int string_find(const char* buf, int buf_len, const char* finding_str, int finding_len, int direction)
{
    if (buf == NULL || finding_str == NULL || buf_len <= 0 || finding_len <= 0) {
        return -1;
    }
    
    if (finding_len > buf_len) {
        return -1;
    }
    
    int i, j;
    if (direction == 0) {
        // Forward search
        for (i = 0; i < buf_len - finding_len + 1; i++) {
            for (j = 0; j < finding_len; j++) {
                if (buf[i + j] != finding_str[j]) {
                    break;
                }
                if (j == finding_len - 1) {
                    return i;
                }
            }
        }
    } else {
        // Backward search
        for (i = buf_len - finding_len; i >= 0; i--) {
            for (j = 0; j < finding_len; j++) {
                if (buf[i + j] != finding_str[j]) {
                    break;
                }
                if (j == finding_len - 1) {
                    return i;
                }
            }
        }
    }
    return -1;
}

/**
 * @brief Find process by name.
 * @param process_name Process name to search for.
 * @return Number of matching processes on success, -1 on failure.
 */
int process_find(const char* process_name)
{   
	if (process_name == NULL) {
		return -1;
	}
	
	FILE* fp;
	int count = -1;
	char buf[128];
	char command[256];
	
	snprintf(command, sizeof(command), "ps -ef | grep %s | grep -v grep | wc -l", process_name);
	if ((fp = popen(command, "r")) == NULL) {
		return -1;
	}
 
	if (fgets(buf, sizeof(buf), fp) != NULL) {
		count = atoi(buf);
	}
	
	pclose(fp);
	return count;
}

