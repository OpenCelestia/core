// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/system_config.
 *
 * Unified configuration management interfaces.
 * - Wraps third-party iniparser APIs for INI-style configuration files.
 * - Provides regex-based helpers and high-level path management utilities.
 */

#ifndef SYSTEM_CORE_SYSTEM_CONFIG_H
#define SYSTEM_CORE_SYSTEM_CONFIG_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <regex.h>
#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Config Module Base Error Codes ========== */
#define CONFIG_OK                    SYSTEM_SUCCESS
#define CONFIG_ERROR_INVALID_PARAM   SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_INVALID_PARAM)
#define CONFIG_ERROR_NOT_INIT        SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_NOT_INIT)
#define CONFIG_ERROR_MEMORY          SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_MEMORY)
#define CONFIG_ERROR_NOT_FOUND       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_NOT_FOUND)
#define CONFIG_ERROR_CONFIG_ERROR    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_CONFIG_ERROR)
#define CONFIG_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, ERROR_OPERATION_FAILED)

/* ========== Config Module Specific Error Codes ========== */
#define CONFIG_ERROR_INVALID_PATH       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x0017)
#define CONFIG_ERROR_FILE_NOT_FOUND     SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x0018)
#define CONFIG_ERROR_PARSE_FAILED       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x0019)
#define CONFIG_ERROR_KEY_NOT_FOUND      SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x001A)
#define CONFIG_ERROR_SECTION_NOT_FOUND  SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x001B)
#define CONFIG_ERROR_WRITE_FAILED       SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_CONFIG, 0x001C)

typedef system_error_t config_error_t;

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief Opaque dictionary type used by iniparser.
 * @details Callers should treat this as an opaque handle and only use it
 *          through the provided iniparser_* APIs.
 */
typedef struct _dictionary_ dictionary;

/* ============================================================================
 * 1. Direct use of third-party iniparser interfaces (recommended)
 * ============================================================================ */

/**
 * @brief Set error callback for iniparser.
 * @param errback Callback function pointer (printf-like).
 */
void iniparser_set_error_callback(int (*errback)(const char *, ...));

/**
 * @brief Get number of sections in a dictionary.
 */
int iniparser_getnsec(const dictionary * d);

/**
 * @brief Get section name by index.
 */
const char * iniparser_getsecname(const dictionary * d, int n);

/**
 * @brief Dump dictionary to an INI file.
 */
void iniparser_dump_ini(const dictionary * d, FILE * f);

/**
 * @brief Dump a single section to an INI file.
 */
void iniparser_dumpsection_ini(const dictionary * d, const char * s, FILE * f);

/**
 * @brief Dump dictionary to a file pointer (for debugging).
 */
void iniparser_dump(const dictionary * d, FILE * f);

/**
 * @brief Get number of keys in a section.
 */
int iniparser_getsecnkeys(const dictionary * d, const char * s);

/**
 * @brief Get all key names in a section.
 */
const char ** iniparser_getseckeys(const dictionary * d, const char * s, const char ** keys);

/**
 * @brief Get string value from dictionary.
 */
const char * iniparser_getstring(const dictionary * d, const char * key, const char * def);

/**
 * @brief Get integer value from dictionary.
 */
int iniparser_getint(const dictionary * d, const char * key, int notfound);

/**
 * @brief Get long integer value from dictionary.
 */
long int iniparser_getlongint(const dictionary * d, const char * key, long int notfound);

/**
 * @brief Get double value from dictionary.
 */
double iniparser_getdouble(const dictionary * d, const char * key, double notfound);

/**
 * @brief Get boolean value from dictionary.
 */
int iniparser_getboolean(const dictionary * d, const char * key, int notfound);

/**
 * @brief Set string value.
 */
int iniparser_set(dictionary * ini, const char * entry, const char * val);

/**
 * @brief Set integer value.
 */
int iniparser_seti(dictionary * ini, const char * entry, int val);

/**
 * @brief Set double value.
 */
int iniparser_set_double(dictionary * ini, const char * entry, double val);

/**
 * @brief Remove an entry from dictionary.
 */
void iniparser_unset(dictionary * ini, const char * entry);

/**
 * @brief Check if an entry exists.
 */
int iniparser_find_entry(const dictionary * ini, const char * entry);

/**
 * @brief Load an INI file into a dictionary.
 */
dictionary * iniparser_load(const char * ininame);

/**
 * @brief Free a dictionary object.
 */
void iniparser_freedict(dictionary * d);

/**
 * @brief Save dictionary to a file.
 */
int iniparser_save_file(dictionary * ini, const char * pFileName);

/**
 * @brief Create a new empty dictionary.
 */
dictionary * dictionary_new(size_t size);

/* ============================================================================
 * 2. Additional helper APIs built on top of iniparser
 * ============================================================================ */

/**
 * @brief Set long integer configuration value.
 * @param ini   Dictionary object.
 * @param entry Entry name in the form "section:key".
 * @param val   Long integer value to set.
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, set + type abbreviation).
 */
int iniparser_setl(dictionary *ini, const char *entry, long int val);

/**
 * @brief Set boolean configuration value.
 * @param ini   Dictionary object.
 * @param entry Entry name in the form "section:key".
 * @param val   Boolean value (0 = false, non-zero = true).
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, set + type abbreviation).
 */
int iniparser_setb(dictionary *ini, const char *entry, int val);

/**
 * @brief Add a new section to the dictionary.
 * @param ini     Dictionary object.
 * @param section Section name.
 * @return 0 on success, -1 on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix).
 */
int iniparser_add_section(dictionary *ini, const char *section);

/**
 * @brief Remove a section from the dictionary.
 * @param ini     Dictionary object.
 * @param section Section name.
 * @note Follows iniparser naming convention (iniparser_ prefix).
 */
void iniparser_remove_section(dictionary *ini, const char *section);

/**
 * @brief Get string configuration value with duplication.
 * @param ini Dictionary object.
 * @param key Key name in the form "section:key".
 * @param def Default value if key is not found.
 * @return Newly allocated string on success, or NULL on failure.
 * @note Follows iniparser naming convention (iniparser_ prefix, getstring + suffix).
 * @note Caller is responsible for freeing the returned string.
 */
char* iniparser_getstring_dup(const dictionary *ini, const char *key, const char *def);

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
int iniparser_dict_getint(const dictionary *ini, const char *section, const char *key, int notfound);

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
const char* iniparser_dict_getstring(const dictionary *ini, const char *section, const char *key, const char *def);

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
long int iniparser_dict_getlongint(const dictionary *ini, const char *section, const char *key, long int notfound);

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
double iniparser_dict_getdouble(const dictionary *ini, const char *section, const char *key, double notfound);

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
int iniparser_dict_getboolean(const dictionary *ini, const char *section, const char *key, int notfound);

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
int iniparser_dict_setint(dictionary *ini, const char *section, const char *key, int val);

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
                              char *pStrBuf, int nBufLen, const char *def);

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
int iniparser_file_getint(const char *file, const char *section, const char *key, int def);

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
int iniparser_file_setstring(const char *file, const char *section, const char *key, const char *str);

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
int iniparser_file_setint(const char *file, const char *section, const char *key, int val);

/* ============================================================================
 * 3. Advanced features: regex-based configuration parsing
 * ============================================================================ */

/* Regular expression helper definitions and interfaces */
#define CONFIG_REGEX_LOG_BUFFER_FULL "Target buffer is FULL."
#define CONFIG_REGEX_RESULT_MAX_LEN     4096
#define CONFIG_REGEX_PATTERN_MAX_LEN    1024
#define CONFIG_REGEX_ERROR_MAX_LEN      1024
#define CONFIG_REGEX_DEFAULT_STYLE      (REG_EXTENDED | REG_NEWLINE)

typedef enum {
    CONFIG_REGEX_ACTION_PATTERN_MATCH_ALL,
    CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE,
    CONFIG_REGEX_ACTION_PATTERN_DELETE_ALL,
    CONFIG_REGEX_ACTION_PATTERN_DELETE_ONE,
    CONFIG_REGEX_ACTION_PATTERN_REPLACE_ALL,
    CONFIG_REGEX_ACTION_PATTERN_REPLACE_ONE,
    CONFIG_REGEX_ACTION_COMPILED_MATCH_ALL,
    CONFIG_REGEX_ACTION_COMPILED_MATCH_ONE,
    CONFIG_REGEX_ACTION_COMPILED_DELETE_ALL,
    CONFIG_REGEX_ACTION_COMPILED_DELETE_ONE,
    CONFIG_REGEX_ACTION_COMPILED_REPLACE_ALL,
    CONFIG_REGEX_ACTION_COMPILED_REPLACE_ONE,
} config_regex_action_e;

typedef enum {
    CONFIG_REGEX_SPLIT_NONE,
    CONFIG_REGEX_SPLIT_FRONT,
    CONFIG_REGEX_SPLIT_TAIL,
    CONFIG_REGEX_SPLIT_MIDDLE,
    CONFIG_REGEX_SPLIT_FULL,
} config_regex_split_option_e;

typedef enum {
    CONFIG_REGEX_EXEC_ALL,
    CONFIG_REGEX_EXEC_ONE,
} config_regex_exec_option_e;

/**
 * @brief Read file content.
 * @param pc_filename File name.
 * @param pi_filesize Output file size pointer.
 * @return File content pointer on success, NULL on failure (caller must free).
 */
char *config_regex_read_file(char *filename, int *file_size);

/**
 * @brief Get string value from configuration content using regex.
 * @param pc_conf Configuration content (string).
 * @param pc_key Key name.
 * @param ppc_val Output value pointer.
 * @return 0 on success, non-zero on failure.
 */
int config_regex_get_string(char *conf, char *key, char **value);

/**
 * @brief Get integer value from configuration content using regex.
 * @param pc_conf Configuration content (string).
 * @param pc_key Key name.
 * @param pi_val Output value pointer.
 * @return 0 on success, non-zero on failure.
 */
int config_regex_get_int(char *conf, char *key, int *value);

/**
 * @brief Remove comments from JSON string (e.g. // line comments and C-style block comments).
 * @details This helper is intended for relaxed-JSON style configuration files
 *          that allow comments. It strips comments while preserving string
 *          literals, so the result can be passed to a strict JSON parser.
 * @param json_string Input JSON string.
 * @return Newly allocated string with comments removed on success,
 *         or NULL on failure (caller must free memory).
 * @note Follows cJSON naming convention (cJSON_ prefix).
 */
char* cJSON_RemoveComments(const char *json_string);

#ifdef CONFIG_THIRD_PARTY_CJSON
/* Forward declaration for cJSON type */
struct cJSON;

/**
 * @brief Get integer value from cJSON object with default value.
 * @param object cJSON object to search in.
 * @param string Key name to look for.
 * @param defaultValue Default value to return if key not found or invalid.
 * @return Integer value if found and valid, otherwise defaultValue.
 * @note Follows cJSON naming convention (cJSON_ prefix, PascalCase for function name).
 */
int cJSON_GetItemInt(struct cJSON *object, const char *string, int defaultValue);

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
int cJSON_GetItemString(struct cJSON *object, const char *string, char *dst, int dstSize, const char *defaultValue);

/**
 * @brief Get integer array from cJSON object.
 * @param object cJSON object to search in.
 * @param string Key name to look for.
 * @param array Destination array to store integers.
 * @param arraySize Size of the destination array.
 * @return 0 on success, -1 on failure.
 * @note Follows cJSON naming convention (cJSON_ prefix, PascalCase for function name).
 */
int cJSON_GetArrayItemInt(struct cJSON *object, const char *string, int *array, int arraySize);
#endif /* CONFIG_THIRD_PARTY_CJSON */

/**
 * @brief Match regular expression pattern against buffer.
 * @details Supports both pre-compiled regex objects and pattern strings.
 *          Can extract matched segments with various split options.
 * @param regex_in Optional pre-compiled regex object (NULL to use pattern).
 * @param pattern Regex pattern string (used when regex_in is NULL).
 * @param flags Regex compilation flags (REG_EXTENDED, REG_NEWLINE, etc.).
 * @param buffer Input buffer to search.
 * @param result Output buffer for matched results.
 * @param result_len Length of result buffer.
 * @param split Separator string between results (can be NULL).
 * @param split_option Split mode (SPLIT_NONE, SPLIT_FRONT, SPLIT_TAIL, etc.).
 * @param exec_option Execution mode (EXEC_ALL, EXEC_ONE).
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 */
int config_regex_match(regex_t *regex_in, char *pattern, int flags,
                       char *buffer, char *result, int result_len,
                       char *split, int split_option,
                       int exec_option);

/**
 * @brief Replace matched regular expression pattern in buffer.
 * @details Supports both pre-compiled regex objects and pattern strings.
 *          Can replace all matches or just the first match.
 * @param regex_in Optional pre-compiled regex object (NULL to use pattern).
 * @param pattern Regex pattern string (used when regex_in is NULL).
 * @param flags Regex compilation flags (REG_EXTENDED, REG_NEWLINE, etc.).
 * @param buffer Input buffer to search and replace.
 * @param result Output buffer for replaced result.
 * @param result_len Length of result buffer.
 * @param replacement Replacement string.
 * @param exec_option Execution mode (EXEC_ALL, EXEC_ONE).
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 */
int config_regex_replace(regex_t *regex_in, char *pattern, int flags,
                         char *buffer, char *result, int result_len,
                         char *replacement, int exec_option);

/**
 * @brief Extract values using multiple regular expressions.
 * @details Applies multiple regex patterns sequentially to extract values.
 *          Each pattern can extract a portion of the result from previous pattern.
 * @param buffer Input buffer to search.
 * @param result_in Output buffer for extracted result.
 * @param result_len Length of result buffer.
 * @param regex_count Number of regex patterns to apply.
 * @param ... Variable arguments: pattern1, flags1, pattern2, flags2, ...
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 */
int config_regex_extract(char *buffer, char *result_in, int result_len, int regex_count, ...);

/* --------------------------------------------------------------------------
 * Compatibility layer (will be removed in future versions)
 * -------------------------------------------------------------------------- */
#ifndef CONFIG_DISABLE_REGEX_LEGACY_APIS
#define ERGEX_HING_BUFFFULL CONFIG_REGEX_LOG_BUFFER_FULL
#define CONF_LEN_RES        CONFIG_REGEX_RESULT_MAX_LEN
#define CONF_LEN_PATTERN    CONFIG_REGEX_PATTERN_MAX_LEN
#define CONF_LEN_ERROR      CONFIG_REGEX_ERROR_MAX_LEN
#define CONF_REG_STYLE      CONFIG_REGEX_DEFAULT_STYLE

#define ACTION_PTRN_MATCH_ALL      CONFIG_REGEX_ACTION_PATTERN_MATCH_ALL
#define ACTION_PTRN_MATCH_ONE      CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE
#define ACTION_PTRN_DELETE_ALL     CONFIG_REGEX_ACTION_PATTERN_DELETE_ALL
#define ACTION_PTRN_DELETE_ONE     CONFIG_REGEX_ACTION_PATTERN_DELETE_ONE
#define ACTION_PTRN_REPLACE_ALL    CONFIG_REGEX_ACTION_PATTERN_REPLACE_ALL
#define ACTION_PTRN_REPLACE_ONE    CONFIG_REGEX_ACTION_PATTERN_REPLACE_ONE
#define ACTION_COMP_MATCH_ALL      CONFIG_REGEX_ACTION_COMPILED_MATCH_ALL
#define ACTION_COMP_MATCH_ONE      CONFIG_REGEX_ACTION_COMPILED_MATCH_ONE
#define ACTION_COMP_DELETE_ALL     CONFIG_REGEX_ACTION_COMPILED_DELETE_ALL
#define ACTION_COMP_DELETE_ONE     CONFIG_REGEX_ACTION_COMPILED_DELETE_ONE
#define ACTION_COMP_REPLACE_ALL    CONFIG_REGEX_ACTION_COMPILED_REPLACE_ALL
#define ACTION_COMP_REPLACE_ONE    CONFIG_REGEX_ACTION_COMPILED_REPLACE_ONE

#define SPLIT_NONE    CONFIG_REGEX_SPLIT_NONE
#define SPLIT_FRONT   CONFIG_REGEX_SPLIT_FRONT
#define SPLIT_TAIL    CONFIG_REGEX_SPLIT_TAIL
#define SPLIT_MIDDLE  CONFIG_REGEX_SPLIT_MIDDLE
#define SPLIT_FULL    CONFIG_REGEX_SPLIT_FULL

#define EXEC_ALL CONFIG_REGEX_EXEC_ALL
#define EXEC_ONE CONFIG_REGEX_EXEC_ONE

static inline char *read_file(char *filename, int *filesize) {
    return config_regex_read_file(filename, filesize);
}

static inline int get_conf_str(char *conf, char *key, char **value) {
    return config_regex_get_string(conf, key, value);
}

static inline int get_conf_int(char *conf, char *key, int *value) {
    return config_regex_get_int(conf, key, value);
}

static inline int regexpr_match(regex_t *compiled, char *pattern, int flags,
                                char *source, char *dest, int dest_len,
                                char *split, int split_option, int exec_option) {
    return config_regex_match(compiled, pattern, flags, source, dest, dest_len,
                              split, split_option, exec_option);
}

static inline int regexpr_replace(regex_t *compiled, char *pattern, int flags,
                                  char *source, char *dest, int dest_len,
                                  char *replacement, int exec_option) {
    return config_regex_replace(compiled, pattern, flags, source, dest, dest_len,
                                replacement, exec_option);
}

#define regexpr_get(...) config_regex_extract(__VA_ARGS__)
#endif /* CONFIG_DISABLE_REGEX_LEGACY_APIS */

// ============================================================================
/* ========== Configuration Path Management ========== */
// ============================================================================

/**
 * @brief Configuration path type enumeration.
 * @details Defines different types of paths used by the configuration system.
 */
typedef enum {
    CONFIG_PATH_TYPE_CONFIG = 0,  /**< Configuration file path, default CONFIG_DEFAULT_CONFIG_PATH */
    CONFIG_PATH_TYPE_DATA,        /**< Data file path, default CONFIG_DEFAULT_DATA_PATH */
    CONFIG_PATH_TYPE_LOG,         /**< Log file path, default CONFIG_DEFAULT_LOG_PATH */
    CONFIG_PATH_TYPE_TMP,         /**< Temporary file path, default CONFIG_DEFAULT_TMP_PATH */
    CONFIG_PATH_TYPE_MAX
} config_path_type_t;

/**
 * @brief Configuration path default values (can be overridden at runtime via config_set_path).
 */
#define CONFIG_DEFAULT_CONFIG_PATH "/etc/config/"
#define CONFIG_DEFAULT_DATA_PATH   "/var/data/"
#define CONFIG_DEFAULT_LOG_PATH    "/var/log/"
#define CONFIG_DEFAULT_TMP_PATH    "/tmp/"

/**
 * @brief Get configuration path by type.
 * @param type Path type (CONFIG_PATH_TYPE_CONFIG, CONFIG_PATH_TYPE_DATA, etc.).
 * @return Configuration path string (ends with '/'), NULL on failure.
 * @note The returned string is static and does not need to be freed.
 */
const char *config_get_path_by_type(int type);

/**
 * @brief Set custom configuration path.
 * @param type Path type.
 * @param path Custom path (must end with '/').
 * @return 0 on success, -1 on failure.
 * @note If path is NULL, restore to default path.
 */
int config_set_path(int type, const char *path);

/**
 * @brief Build full configuration file path.
 * @param type Path type (CONFIG_PATH_TYPE_CONFIG, etc.).
 * @param filename File name (e.g., "ptz.ini", "isp_config.ini").
 * @param out_path Output buffer.
 * @param out_size Output buffer size.
 * @return 0 on success, -1 on failure.
 * @note Automatically handles path concatenation to ensure correct path.
 */
int config_build_path(int type, const char *filename, char *out_path, size_t out_size);

/**
 * @brief Build full configuration file path (using default config path).
 * @param filename File name (e.g., "ptz.ini", "isp_config.ini").
 * @param out_path Output buffer.
 * @param out_size Output buffer size.
 * @return 0 on success, -1 on failure.
 * @note Automatically handles path concatenation to ensure correct path.
 * @note This is the most commonly used interface, uses default config path (/etc/config/).
 * @example
 *   char path[256];
 *   if (config_build_file_path("ptz.ini", path, sizeof(path)) == 0) {
 *       dictionary *ini = iniparser_load(path);
 *   }
 */
int config_build_file_path(const char *filename, char *out_path, size_t out_size);

// ============================================================================
/* Legacy interface compatibility layer has been removed.
 * Callers should use iniparser_* interfaces directly.
 */
// ============================================================================

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_CONFIG_H */
