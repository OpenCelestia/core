// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/config.
 *
 * Extended cJSON interface implementations.
 * Provides helper functions for cJSON operations with default values and comment removal.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "system_config.h"
/* Error codes are defined in system_config.h */

#ifdef CONFIG_THIRD_PARTY_CJSON
#include "cJSON.h"
#endif

/**
 * @brief Remove comments (single-line and multi-line) from JSON string.
 * @details Strips both C++-style line comments (//) and C-style block comments
 *          while preserving string literals. Useful when reading relaxed-JSON
 *          configuration files that allow comments.
 * @param json_string Input JSON string.
 * @return Newly allocated string with comments removed on success
 *         (caller must free), NULL on failure.
 * @note Follows cJSON naming convention (cJSON_ prefix).
 */
char* cJSON_RemoveComments(const char* json_string)
{
    if (json_string == NULL) {
        return NULL;
    }

    size_t len = strlen(json_string);
    char* result = (char*)malloc(len + 1); /* Allocate sufficient memory */
    if (result == NULL) {
        return NULL;
    }

    int in_string = 0;         /* Whether inside string */
    int in_comment = 0;        /* 0: none, 1: single-line, 2: multi-line */
    char quote_char = 0;       /* Current string quote character */
    char prev = 0;             /* Previous character */
    char current;              /* Current character */
    size_t j = 0;              /* Result string index */

    for (size_t i = 0; i < len; i++) {
        current = json_string[i];
        if (in_comment) {
            /* Inside comment, wait for end marker */
            if (in_comment == 1) {
                /* Single-line comment: end at newline */
                if (current == '\n') {
                    in_comment = 0;
                    result[j++] = current; /* Keep newline */
                }
            } else if (in_comment == 2) {
                /* Multi-line comment: end at closing delimiter */
                if (prev == '*' && current == '/') {
                    in_comment = 0;
                    current = 0; /* Do not copy '/' */
                }
            }
        } else if (in_string) {
            /* Inside string literal */
            if (current == quote_char && prev != '\\') {
                in_string = 0; /* String ends */
            }
            result[j++] = current;
        } else {
            /* Not in string and not in comment */
            if (current == '\"') {
                in_string = 1;
                quote_char = current;
                result[j++] = current;
            } else if (current == '/' && (i + 1) < len) {
                /* Possible comment start */
                char next = json_string[i + 1];
                if (next == '/') {
                    in_comment = 1;
                    i++; /* Skip next '/' */
                    continue;
                } else if (next == '*') {
                    in_comment = 2;
                    i++; /* Skip '*' */
                    continue;
                } else {
                    /* Not a comment, normal character */
                    result[j++] = current;
                }
            } else {
                result[j++] = current;
            }
        }

        prev = current;
    }

    result[j] = '\0';
    return result;
}

#ifdef CONFIG_THIRD_PARTY_CJSON
/**
 * @brief Get integer value from cJSON object with default value.
 * @param object cJSON object to search in.
 * @param string Key name to look for.
 * @param defaultValue Default value to return if key not found or invalid.
 * @return Integer value if found and valid, otherwise defaultValue.
 * @note Follows cJSON naming convention (cJSON_ prefix, PascalCase for function name).
 */
int cJSON_GetItemInt(cJSON *object, const char *string, int defaultValue)
{
    if (object == NULL || string == NULL)
    {
        return defaultValue;
    }
    
    cJSON *item = cJSON_GetObjectItem(object, string);
    if (item == NULL)
    {
        return defaultValue;
    }
    
    if (cJSON_IsNumber(item))
    {
        return item->valueint;
    }
    
    return defaultValue;
}

/**
 * @brief Get string value from cJSON object with default value.
 * @param object cJSON object to search in.
 * @param string Key name to look for.
 * @param dst Destination buffer to store the string.
 * @param dstSize Size of the destination buffer.
 * @param defaultValue Default value to use if key not found or invalid.
 * @return 0 on success, -1 on failure.
 * @note Follows cJSON naming convention (cJSON_ prefix, PascalCase for function name).
 */
int cJSON_GetItemString(cJSON *object, const char *string, char *dst, int dstSize, const char *defaultValue)
{
    if (object == NULL || string == NULL || dst == NULL || dstSize <= 0)
    {
        if (defaultValue != NULL && dstSize > 0)
        {
            strncpy(dst, defaultValue, dstSize - 1);
            dst[dstSize - 1] = '\0';
        }
        return -1;
    }
    
    cJSON *item = cJSON_GetObjectItem(object, string);
    if (item == NULL || !cJSON_IsString(item))
    {
        if (defaultValue != NULL)
        {
            strncpy(dst, defaultValue, dstSize - 1);
            dst[dstSize - 1] = '\0';
        }
        return -1;
    }
    
    if (item->valuestring != NULL)
    {
        strncpy(dst, item->valuestring, dstSize - 1);
        dst[dstSize - 1] = '\0';
        return 0;
    }
    
    if (defaultValue != NULL)
    {
        strncpy(dst, defaultValue, dstSize - 1);
        dst[dstSize - 1] = '\0';
    }
    return -1;
}

/**
 * @brief Get integer array from cJSON object.
 * @param object cJSON object to search in.
 * @param string Key name to look for.
 * @param array Destination array to store integers.
 * @param arraySize Size of the destination array.
 * @return 0 on success, -1 on failure.
 * @note Follows cJSON naming convention (cJSON_ prefix, PascalCase for function name).
 */
int cJSON_GetArrayItemInt(cJSON *object, const char *string, int *array, int arraySize)
{
    if (object == NULL || string == NULL || array == NULL || arraySize <= 0)
    {
        return -1;
    }
    
    cJSON *item = cJSON_GetObjectItem(object, string);
    if (item == NULL || !cJSON_IsArray(item))
    {
        return -1;
    }
    
    int array_len = cJSON_GetArraySize(item);
    int copy_len = (array_len < arraySize) ? array_len : arraySize;
    
    for (int i = 0; i < copy_len; i++)
    {
        cJSON *array_item = cJSON_GetArrayItem(item, i);
        if (array_item != NULL && cJSON_IsNumber(array_item))
        {
            array[i] = array_item->valueint;
        }
        else
        {
            array[i] = 0;
        }
    }
    
    return 0;
}
#endif /* CONFIG_THIRD_PARTY_CJSON */

