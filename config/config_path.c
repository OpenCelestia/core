// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/config.
 *
 * Configuration path management implementation.
 */

#include "system_config.h"
/* Error codes are defined in system_config.h */
#include "log.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

/* Log tag: config path module */
#define LOG_TAG "CONFIG_PATH"

/**
 * @brief Path configuration structure.
 */
typedef struct {
    const char *default_path;    /**< Default path */
    char custom_path[PATH_MAX];   /**< Custom path (if set) */
    int is_custom;                /**< Whether to use custom path */
} config_path_info_t;

/* Path configuration table (default values defined in system_config.h) */
static config_path_info_t g_path_configs[CONFIG_PATH_TYPE_MAX] = {
    { CONFIG_DEFAULT_CONFIG_PATH, {0}, 0 },
    { CONFIG_DEFAULT_DATA_PATH,   {0}, 0 },
    { CONFIG_DEFAULT_LOG_PATH,    {0}, 0 },
    { CONFIG_DEFAULT_TMP_PATH,    {0}, 0 },
};

/**
 * @brief Get configuration path (internal function).
 * @param type Path type.
 * @return Configuration path string (ends with '/'), NULL on failure.
 * @note Returned string is static and does not need to be freed.
 */
static const char *config_get_path_internal(config_path_type_t type)
{
    if (type >= CONFIG_PATH_TYPE_MAX) {
        return NULL;
    }
    
    config_path_info_t *info = &g_path_configs[type];
    
    // Use custom path if set
    if (info->is_custom && info->custom_path[0] != '\0') {
        return info->custom_path;
    }
    
    // Otherwise use default path
    return info->default_path;
}

/**
 * @brief Get configuration path by type.
 * @param type Path type (CONFIG_PATH_TYPE_CONFIG, CONFIG_PATH_TYPE_DATA, etc.).
 * @return Configuration path string (ends with '/'), NULL on failure.
 * @note Returned string is static and does not need to be freed.
 */
const char *config_get_path_by_type(int type)
{
    return config_get_path_internal((config_path_type_t)type);
}

/**
 * @brief Set custom configuration path.
 * @param type Path type.
 * @param path Custom path (must end with '/').
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note If path is NULL, restore to default path.
 */
int config_set_path(int type, const char *path)
{
    if (type >= CONFIG_PATH_TYPE_MAX) {
        return CONFIG_ERROR_INVALID_PARAM;
    }
    
    config_path_info_t *info = &g_path_configs[type];
    
    if (path == NULL) {
        // Restore default path
        info->is_custom = 0;
        info->custom_path[0] = '\0';
        return CONFIG_OK;
    }
    
    // Check path length
    size_t len = strlen(path);
    if (len >= PATH_MAX) {
        log_error("Path too long in config_set_path: len=%zu, max=%d, error_code=%d", 
                  len, PATH_MAX, CONFIG_ERROR_INVALID_PATH);
        return CONFIG_ERROR_INVALID_PATH;
    }
    
    // Check if path ends with '/'
    if (len > 0 && path[len - 1] != '/') {
        log_error("Path must end with '/' in config_set_path: path=%s, error_code=%d", 
                  path, CONFIG_ERROR_INVALID_PATH);
        return CONFIG_ERROR_INVALID_PATH;
    }
    
    // Copy path
    strncpy(info->custom_path, path, sizeof(info->custom_path) - 1);
    info->custom_path[sizeof(info->custom_path) - 1] = '\0';
    info->is_custom = 1;
    
    return CONFIG_OK;
}

/**
 * @brief Build full configuration file path.
 * @param type     Path type (CONFIG_PATH_TYPE_CONFIG, etc.).
 * @param filename File name (e.g., "ptz.ini", "isp_config.ini").
 * @param out_path Output buffer.
 * @param out_size Output buffer size.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note Automatically handles path concatenation to ensure correct path.
 */
int config_build_path(int type, const char *filename, char *out_path, size_t out_size)
{
    if (filename == NULL || out_path == NULL || out_size == 0) {
        return CONFIG_ERROR_INVALID_PARAM;
    }
    
    const char *base_path = config_get_path_by_type(type);
    if (base_path == NULL) {
        log_error("Path not found in config_build_path: type=%d, error_code=%d", 
                  type, CONFIG_ERROR_NOT_FOUND);
        return CONFIG_ERROR_NOT_FOUND;
    }
    
    // Build full path
    int ret = snprintf(out_path, out_size, "%s%s", base_path, filename);
    if (ret < 0 || (size_t)ret >= out_size) {
        log_error("Path buffer too small in config_build_path: required=%d, available=%zu, error_code=%d", 
                  ret, out_size, CONFIG_ERROR_WRITE_FAILED);
        return CONFIG_ERROR_WRITE_FAILED;
    }
    
    return CONFIG_OK;
}

/**
 * @brief Build configuration file path (using default config path).
 * @param filename File name (e.g., "ptz.ini", "isp_config.ini").
 * @param out_path Output buffer.
 * @param out_size Output buffer size.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note Automatically handles path concatenation to ensure correct path.
 * @note This is the most commonly used interface, uses default config path.
 */
int config_build_file_path(const char *filename, char *out_path, size_t out_size)
{
    return config_build_path(CONFIG_PATH_TYPE_CONFIG, filename, out_path, out_size);
}

