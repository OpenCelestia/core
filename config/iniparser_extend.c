// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/config.
 *
 * Extended iniparser interface implementations.
 * Provides helper functions for iniparser operations with additional types and utilities.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "config_internal.h"
#include "system_config.h"
#include "log.h"

/* Define LOG_TAG after all includes (headers should not define LOG_TAG) */
#define LOG_TAG "INIPARSER_EXTEND"

/**
 * @brief Set long integer configuration value.
 * @param ini    Dictionary object.
 * @param entry  Entry name (format: section:key).
 * @param val    Long integer value.
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, set + type abbreviation).
 */
int iniparser_setl(dictionary *ini, const char *entry, long int val)
{
    char val_str[64];
    snprintf(val_str, sizeof(val_str), "%ld", val);
    return iniparser_set(ini, entry, val_str);
}

/**
 * @brief Set boolean configuration value.
 * @param ini    Dictionary object.
 * @param entry  Entry name (format: section:key).
 * @param val    Boolean value (0=false, non-zero=true).
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, set + type abbreviation).
 */
int iniparser_setb(dictionary *ini, const char *entry, int val)
{
    return iniparser_set(ini, entry, val ? "true" : "false");
}

/**
 * @brief Add a new section to the dictionary.
 * @param ini     Dictionary object.
 * @param section Section name.
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix).
 * @note Implemented based on iniparser_set(), sets section:NULL.
 */
int iniparser_add_section(dictionary *ini, const char *section)
{
    return iniparser_set(ini, section, NULL);
}

/**
 * @brief Remove a section from the dictionary.
 * @param ini     Dictionary object.
 * @param section Section name.
 * @note Follows iniparser naming convention (iniparser_ prefix).
 * @note Implemented based on iniparser_unset().
 */
void iniparser_remove_section(dictionary *ini, const char *section)
{
    iniparser_unset(ini, section);
}

/**
 * @brief Get string configuration value with duplication.
 * @param ini Dictionary object.
 * @param key Key name (format: section:key).
 * @param def Default value.
 * @return Newly allocated string on success, NULL on failure (caller must free).
 * @note Follows iniparser naming convention (iniparser_ prefix, getstring + suffix).
 * @note Implemented based on iniparser_getstring() + strdup().
 */
char* iniparser_getstring_dup(const dictionary *ini, const char *key, const char *def)
{
    const char *value = iniparser_getstring(ini, key, def);
    return value ? strdup(value) : NULL;
}

/**
 * @brief Get integer value from dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param notfound Default value if key is not found.
 * @return Integer value on success, notfound on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
int iniparser_dict_getint(const dictionary *ini, const char *section, const char *key, int notfound)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return notfound;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_getint(ini, entry, notfound);
}

/**
 * @brief Get string value from dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param def Default value if key is not found.
 * @return String value on success, def on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
const char* iniparser_dict_getstring(const dictionary *ini, const char *section, const char *key, const char *def)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return def;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_getstring(ini, entry, def);
}

/**
 * @brief Get long integer value from dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param notfound Default value if key is not found.
 * @return Long integer value on success, notfound on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
long int iniparser_dict_getlongint(const dictionary *ini, const char *section, const char *key, long int notfound)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return notfound;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_getlongint(ini, entry, notfound);
}

/**
 * @brief Get double value from dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param notfound Default value if key is not found.
 * @return Double value on success, notfound on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
double iniparser_dict_getdouble(const dictionary *ini, const char *section, const char *key, double notfound)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return notfound;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_getdouble(ini, entry, notfound);
}

/**
 * @brief Get boolean value from dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param notfound Default value if key is not found.
 * @return Boolean value on success, notfound on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
int iniparser_dict_getboolean(const dictionary *ini, const char *section, const char *key, int notfound)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return notfound;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_getboolean(ini, entry, notfound);
}

/**
 * @brief Set integer value in dictionary (dictionary-based interface with separate section and key).
 * @param ini Dictionary object.
 * @param section Section name.
 * @param key Key name.
 * @param val Integer value to set.
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, dict_ + operation).
 * @note This function combines section and key into "section:key" format internally.
 */
int iniparser_dict_setint(dictionary *ini, const char *section, const char *key, int val)
{
    if (ini == NULL || section == NULL || key == NULL) {
        return -1;
    }
    
    char entry[256];
    snprintf(entry, sizeof(entry), "%s:%s", section, key);
    return iniparser_seti(ini, entry, val);
}

/* ============================================================================
 * 4. File-based iniparser interfaces (convenience wrappers)
 * ============================================================================ */

/**
 * @brief Get string value from INI file (file-based convenience interface).
 * @param file      INI file path.
 * @param section   Section name.
 * @param key       Key name.
 * @param pStrBuf   Output buffer.
 * @param nBufLen   Buffer length.
 * @param def       Default value if key is not found.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note This function loads the file, reads the value, and frees the dictionary.
 * @note This is a file-level operation, different from iniparser_getstring() and iniparser_dict_getstring().
 */
int iniparser_file_getstring(const char *file, const char *section, const char *key, 
                              char *pStrBuf, int nBufLen, const char *def)
{
    dictionary *ini = NULL;
    int ret = CONFIG_OK;

    ini = iniparser_load(file);
    if (ini == NULL)
    {
        log_warn( "failed to load file: %s\n", file);
        if (def && pStrBuf)
            memcpy(pStrBuf, def, strlen(def) + 1);
        return CONFIG_ERROR_PARSE_FAILED;
    }

    char szFullName[64] = {0};
    snprintf(szFullName, sizeof(szFullName), "%s:%s", section, key);

    const char *pStrTmp = iniparser_getstring(ini, szFullName, def);
    if (pStrTmp != NULL)
    {
        int nLen = strlen(pStrTmp) + 1;
        nLen = nLen <= nBufLen ? nLen : nBufLen;
        memcpy(pStrBuf, pStrTmp, nLen);
    }
    else
    {
        log_error( "cannot find key: %s\n", szFullName);
        ret = CONFIG_ERROR_KEY_NOT_FOUND;
    }

    iniparser_freedict(ini);
    return ret;
}

/**
 * @brief Get integer value from INI file (file-based convenience interface).
 * @param file      INI file path.
 * @param section   Section name.
 * @param key       Key name.
 * @param def       Default value if key is not found.
 * @return Integer value on success, def on failure.
 * @note This function loads the file, reads the value, and frees the dictionary.
 * @note This is a file-level operation, different from iniparser_getint() and iniparser_dict_getint().
 */
int iniparser_file_getint(const char *file, const char *section, const char *key, int def)
{
    char StrBuf[32] = {0};
    char strDefault[32] = {0};
    sprintf(strDefault, "%d", def);
    int ret = iniparser_file_getstring(file, section, key, StrBuf, sizeof(StrBuf), strDefault);
    if (ret == CONFIG_OK)
        return atoi(StrBuf);
    else
        return def;
}

/**
 * @brief Set string value in INI file (file-based convenience interface).
 * @param file      INI file path.
 * @param section   Section name.
 * @param key       Key name.
 * @param str       String value to set.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note This function loads the file, sets the value, saves it, and frees the dictionary.
 * @note This is a file-level operation, different from iniparser_set() and iniparser_dict_setint().
 */
int iniparser_file_setstring(const char *file, const char *section, const char *key, const char *str)
{
    dictionary *ini = NULL;
    int ret = CONFIG_OK;

    ini = iniparser_load(file);
    if (ini == NULL)
    {
        log_warn( "failed to load file: %s\n", file);
        return CONFIG_ERROR_PARSE_FAILED;
    }

    char szFullName[64] = {0};
    snprintf(szFullName, sizeof(szFullName), "%s:%s", section, key);
    ret = iniparser_set(ini, szFullName, str);
    if (ret != 0)
    {
        iniparser_freedict(ini);
        return CONFIG_ERROR_OPERATION_FAILED;
    }

    FILE *fp = fopen(file, "w+");
    if (!fp)
    {
        log_error( "Open file %s failed\n", file);
        iniparser_freedict(ini);
        return CONFIG_ERROR_WRITE_FAILED;
    }
    else
    {
        iniparser_dump_ini(ini, fp);
        fclose(fp);
        iniparser_freedict(ini);
    }

    return ret;
}

/**
 * @brief Set integer value in INI file (file-based convenience interface).
 * @param file      INI file path.
 * @param section   Section name.
 * @param key       Key name.
 * @param val       Integer value to set.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 * @note This function loads the file, sets the value, saves it, and frees the dictionary.
 * @note This is a file-level operation, different from iniparser_seti() and iniparser_dict_setint().
 */
int iniparser_file_setint(const char *file, const char *section, const char *key, int val)
{
    dictionary *ini = NULL;
    int ret = CONFIG_OK;

    ini = iniparser_load(file);
    if (ini == NULL)
    {
        log_warn( "failed to load file: %s\n", file);
        return CONFIG_ERROR_PARSE_FAILED;
    }

    char szFullName[64] = {0};
    snprintf(szFullName, sizeof(szFullName), "%s:%s", section, key);

    char tmp_str[64];
    sprintf(tmp_str, "%d", val);
    ret = iniparser_set(ini, szFullName, tmp_str);
    if (ret != 0)
    {
        iniparser_freedict(ini);
        return CONFIG_ERROR_OPERATION_FAILED;
    }

    FILE *fp = fopen(file, "w+");
    if (!fp)
    {
        log_error( "Open file %s failed\n", file);
        iniparser_freedict(ini);
        return CONFIG_ERROR_WRITE_FAILED;
    }
    else
    {
        iniparser_dump_ini(ini, fp);
        fclose(fp);
        iniparser_freedict(ini);
    }

    return ret;
}

