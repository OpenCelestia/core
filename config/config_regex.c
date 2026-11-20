// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/config.
 *
 * Regular expression utilities for configuration parsing.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <regex.h>
#include "system_config.h"
/* Error codes are defined in system_config.h */
#include "config_internal.h"
#include "log.h"

/* Log tag: config regex module */
#define LOG_TAG "CONFIG_REGEX"

static char g_config_regex_value_buffer[CONFIG_REGEX_RESULT_MAX_LEN];
static int g_config_regex_value_offset = 0;

static unsigned int config_regex_get_file_size(const char *filename)
{
    struct stat stat_buf;
    if (stat(filename, &stat_buf) < 0) {
        return 0;
    }
    return (unsigned int)stat_buf.st_size;
}

/**
 * @brief Read file content into buffer.
 * @param filename  Input file name.
 * @param file_size Output pointer to store file size.
 * @return Pointer to file content buffer on success, NULL on failure.
 * @note Caller must free the returned buffer.
 */
char *config_regex_read_file(char *filename, int *file_size)
{
    int config_size = 0;
    int fd = 0;
    int read_bytes = 0;
    char *buffer = NULL;

    memset(g_config_regex_value_buffer, 0, CONFIG_REGEX_RESULT_MAX_LEN);

    config_size = (int)config_regex_get_file_size(filename);
    if (config_size == 0) {
        return NULL;
    }

    fd = open(filename, O_RDONLY);
    if (fd > 0) {
        *file_size = config_size;
        buffer = (char *)calloc(1, (size_t)config_size + 1);
        read_bytes = (int)read(fd, buffer, config_size);
        close(fd);
        if (read_bytes == config_size) {
            return buffer;
        } else {
            free(buffer);
            return NULL;
        }
    }
    return NULL;
}

/**
 * @brief Get string value from configuration using regex.
 * @param conf  Configuration content.
 * @param key   Key name to search for.
 * @param value Output pointer to store value string.
 * @return CONFIG_OK on success, CONFIG_ERROR_* on failure.
 */
int config_regex_get_string(char *conf, char *key, char **value)
{
    char result[CONFIG_REGEX_RESULT_MAX_LEN];
    char pattern[CONFIG_REGEX_PATTERN_MAX_LEN];
    int matched_len = 0;

    snprintf(pattern, sizeof(pattern), "^%s\\s*=.*", key);

    matched_len = config_regex_extract(conf, result, sizeof(result), 3,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, pattern, CONFIG_REGEX_DEFAULT_STYLE,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, "=[^=]+$", CONFIG_REGEX_DEFAULT_STYLE,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, "[0-9a-zA-Z/._]+", CONFIG_REGEX_DEFAULT_STYLE);
    if ((matched_len > 0) && (g_config_regex_value_offset + matched_len < CONFIG_REGEX_RESULT_MAX_LEN)) {
        *value = g_config_regex_value_buffer + g_config_regex_value_offset;
        memcpy(*value, result, matched_len);
        g_config_regex_value_offset += (matched_len + 1);
        printf("key= '%s' val= '%s'\n", key, *value);
        return CONFIG_OK;
    }
    log_error("Regex match failed in config_regex_get_string: key=%s, error_code=%d", 
              key ? key : "NULL", CONFIG_ERROR_OPERATION_FAILED);
    return CONFIG_ERROR_OPERATION_FAILED;
}

int config_regex_get_int(char *conf, char *key, int *value)
{
    char result[CONFIG_REGEX_RESULT_MAX_LEN];
    char pattern[CONFIG_REGEX_PATTERN_MAX_LEN];
    int matched_len = 0;

    snprintf(pattern, sizeof(pattern), "^%s\\s*=.*", key);

    matched_len = config_regex_extract(conf, result, sizeof(result), 3,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, pattern, CONFIG_REGEX_DEFAULT_STYLE,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, "=[^=]+$", CONFIG_REGEX_DEFAULT_STYLE,
                                       CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE, "[0-9]+", CONFIG_REGEX_DEFAULT_STYLE);
    if (matched_len > 0) {
        *value = atoi(result);
        printf("key= '%s' val= %d\n", key, *value);
        return CONFIG_OK;
    }
    log_error("Regex match failed in config_regex_get_int: key=%s, error_code=%d", 
              key ? key : "NULL", CONFIG_ERROR_OPERATION_FAILED);
    return CONFIG_ERROR_OPERATION_FAILED;
}

/**
 * @brief Match regular expression on buffer and optionally join results with a separator.
 * @details This is a low-level helper used by higher-level config APIs. It supports
 *          different split options to control how matched segments are concatenated
 *          in the result buffer.
 * @param p_regex_t_in   Optional pre-compiled regex object (can be NULL).
 * @param pc_pattern     Regex pattern string (used when p_regex_t_in is NULL).
 * @param i_flags        Regex compilation flags (REG_EXTENDED, REG_NEWLINE, etc.).
 * @param pc_buff        Input buffer to search.
 * @param pc_res         Output buffer to store concatenated match results.
 * @param i_len_res      Length of output buffer in bytes.
 * @param pc_split       Separator string inserted between results (can be NULL).
 * @param i_split_option Split option (CONFIG_REGEX_SPLIT_*).
 * @param i_exec_option  Execution option (CONFIG_REGEX_EXEC_*).
 * @return Length of the result string on success, 0 on failure.
 */
int config_regex_match( regex_t *p_regex_t_in , char *pc_pattern , int i_flags , \
    char *pc_buff , char *pc_res , int i_len_res , char *pc_split , \
    int i_split_option , int i_exec_option )
{
    int i_status , i_len_match = 0 , i_len_return = 0 , i_len_split = 0 ;
    regex_t regex_t_pattern , *p_regex_t_now = NULL ;
    char ac_error[ CONFIG_REGEX_ERROR_MAX_LEN ] , *pc_now = pc_buff , c_buff_full = 0 ;
    regmatch_t regmatch_t_res ;

    if ( p_regex_t_in != NULL ) {
        p_regex_t_now = p_regex_t_in ;
    }
    else if ((i_status = regcomp( &regex_t_pattern , pc_pattern , i_flags)) \
        == 0 ) {
        p_regex_t_now = &regex_t_pattern ;
    }
    else {
        regerror( i_status , &regex_t_pattern , ac_error , CONFIG_REGEX_ERROR_MAX_LEN ) ;
        printf( "i_status= %d pc_pattern= '%s' ac_error= '%s'\n" ,
                i_status , pc_pattern , ac_error );
        return 0 ;
    }

    if ( i_split_option != CONFIG_REGEX_SPLIT_NONE ) {
        i_len_split = strlen( pc_split ) ;
        if ( i_len_split <= 0 ) {
            i_split_option = CONFIG_REGEX_SPLIT_NONE ;
        }
    }

    // Return string length
    i_len_return = 0 ;
    while ( ( i_status = regexec( p_regex_t_now , pc_now , 1 , \
        &regmatch_t_res , 0 ) ) == 0 ) {
        if ( ( i_len_match = regmatch_t_res.rm_eo - \
            regmatch_t_res.rm_so ) <= 0 ) {
            // Matched string length is 0
            break ;
        }

        switch( i_split_option ) {
            case CONFIG_REGEX_SPLIT_FULL :
                if ( ( i_len_return + i_len_split ) < i_len_res ) {
                    if ( i_len_return == 0 ) {
                        memcpy( pc_res + i_len_return, pc_split, i_len_split);
                        i_len_return += i_len_split;
                    }
                }
                else {
                    c_buff_full = 1 ;
                }
                break ;
            case CONFIG_REGEX_SPLIT_FRONT :
                if ( ( i_len_return + i_len_split ) < i_len_res ) {
                    memcpy( pc_res + i_len_return , pc_split , i_len_split);
                    i_len_return += i_len_split;
                }
                else {
                    c_buff_full = 1 ;
                }
                break ;
            case CONFIG_REGEX_SPLIT_MIDDLE :
                if ( ( i_len_return + i_len_split ) < i_len_res ) {
                    if ( i_len_return != 0 ) {
                        memcpy( pc_res + i_len_return, pc_split, i_len_split);
                        i_len_return += i_len_split;
                    }
                }
                else {
                    c_buff_full = 1 ;
                }
                break ;
        }

        if( c_buff_full != 1 ) {
            if ( ( i_len_return + i_len_match ) < i_len_res ) {
                memcpy( pc_res + i_len_return , \
                    pc_now + regmatch_t_res.rm_so , i_len_match ) ;
                i_len_return += i_len_match ;
                /* Jump to address after matched result */
                pc_now += regmatch_t_res.rm_so + i_len_match ;
            }
            else {
                c_buff_full = 1 ;
                memcpy( pc_res + i_len_return , \
                    pc_now + regmatch_t_res.rm_so, i_len_res - 1 - i_len_return);
                i_len_return = i_len_res - 1 ;
            }
        }

        if( c_buff_full != 1 ) {
            switch( i_split_option ) {
                case CONFIG_REGEX_SPLIT_TAIL :
                case CONFIG_REGEX_SPLIT_FULL :
                    if ( ( i_len_return + i_len_split ) < i_len_res ) {
                        memcpy( pc_res + i_len_return, pc_split, i_len_split);
                        i_len_return += i_len_split;
                    }
                    else {
                        c_buff_full = 1 ;
                    }
                    break ;
            }
        }

        pc_res[ i_len_return ] = 0x0 ;
        if ( ( i_exec_option == CONFIG_REGEX_EXEC_ONE ) || ( c_buff_full == 1 ) ) {
            break ;
        }
    }
    if( p_regex_t_now == &regex_t_pattern ) {
        regfree( &regex_t_pattern ) ;
    }
    return i_len_return ;
}/* end of config_regex_match */
/**
 * @brief Replace strings based on regular expression.
 * @param p_regex_t_in   Pre-compiled regex (can be NULL).
 * @param pc_pattern     Regex pattern string.
 * @param i_flags        Regex compilation flags.
 * @param pc_buff        Input buffer.
 * @param pc_res         Output buffer for replaced result.
 * @param i_len_res      Output buffer length.
 * @param pc_replace     Replacement string.
 * @param i_exec_option  Execution option (CONFIG_REGEX_EXEC_*).
 * @return Length of replaced string on success, 0 on failure.
 */
int config_regex_replace( regex_t *p_regex_t_in , char *pc_pattern , \
    int i_flags , char *pc_buff , char *pc_res , int i_len_res ,\
    char *pc_replace , int i_exec_option )
{
    int i_status , i_len_replace = 0 , i_len_match = 0 , i_len_now = 0 , \
        i_len_return = 0 , i_len_move = 0 , i_len_limit = 0 , i_len_cpy = 0 ;
    regex_t regex_t_pattern , *p_regex_t_now = NULL ;
    char ac_error[ CONFIG_REGEX_ERROR_MAX_LEN ] , *pc_now = pc_res , \
        ac_match_tmp[ CONFIG_REGEX_ERROR_MAX_LEN ] ;
    regmatch_t regmatch_t_res ;

    if ( p_regex_t_in != NULL ) {
        p_regex_t_now = p_regex_t_in ;
    }
    else if ( ( i_status = regcomp( &regex_t_pattern , \
        pc_pattern , i_flags ) ) == 0 ) {
        p_regex_t_now = &regex_t_pattern ;
    }
    else {
        regerror( i_status , &regex_t_pattern , ac_error , CONFIG_REGEX_ERROR_MAX_LEN ) ;
        printf( "i_status= %d pc_pattern= '%s' ac_error= '%s'\n" ,
                i_status , pc_pattern , ac_error );
        return 0 ;
    }
    if( pc_replace != NULL ) {
        /* Get replacement string length if provided */
        i_len_replace = strlen( pc_replace ) ;
    }

    /* Copy source buffer into result buffer first */
    strncpy( pc_res , pc_buff , i_len_res - 1 ) ;
    pc_res[ i_len_res - 1 ] = 0x0 ;
    /* pc_now points to the remaining string to search */
    i_len_now = strlen( pc_res ) ;

    /* Initial return length equals current string length */
    i_len_return = i_len_now ;

    while ( ( i_len_now > 0 ) && ( i_status = regexec( p_regex_t_now , \
        pc_now , 1 , &regmatch_t_res , 0 ) ) == 0 ) {
        if ( ( i_len_match = regmatch_t_res.rm_eo - \
            regmatch_t_res.rm_so ) <= 0 ) {
            /* Matched string length is 0 */
            break ;
        }

        memcpy( ac_match_tmp , pc_now + regmatch_t_res.rm_so , i_len_match ) ;
        ac_match_tmp[ i_len_match ] = 0 ;
        // Set return string length
        i_len_return = i_len_return - i_len_match + i_len_replace ;
        if( i_len_return < i_len_res ) {
            /* Current return length less than buffer length */
            memmove( pc_now + regmatch_t_res.rm_so + i_len_replace  , \
                pc_now + regmatch_t_res.rm_eo, i_len_now - regmatch_t_res.rm_eo);
            if ( i_len_replace != 0 ) {
                /* Has replacement string */
                memcpy( pc_now + regmatch_t_res.rm_so , \
                pc_replace , i_len_replace ) ;
            }
            /* Jump to address after replaced result */
            pc_now += regmatch_t_res.rm_so + i_len_replace ;
            /* Remaining unsearched length */
            i_len_now -= regmatch_t_res.rm_eo ;
        }
        else {
            /* Result buffer size exceeded, need partial move */
            i_len_move = i_len_now - regmatch_t_res.rm_eo - \
                ( i_len_return + 1 - i_len_res ) ;
            if ( i_len_move > 0 ) {
                /* Move tail characters */
                memmove( pc_now + regmatch_t_res.rm_so + i_len_replace  ,\
                    pc_now + regmatch_t_res.rm_eo , i_len_move ) ;
            }
            /* Remaining buffer length */
            i_len_limit = i_len_res - 1 - \
                ( pc_now + regmatch_t_res.rm_so - pc_res ) ;
            if( i_len_limit >= i_len_replace ) {
                /* Get copy length for replacement */
                i_len_cpy = i_len_replace ;
            }
            else {
                i_len_cpy = i_len_limit ;
            }
            /* Copy replacement string */
            memcpy( pc_now + regmatch_t_res.rm_so, pc_replace, i_len_cpy);
            /* Jump to address after replaced result */
            pc_now += regmatch_t_res.rm_so + i_len_cpy ;
            /* Remaining unsearched length */
            i_len_now = i_len_res - 1 - ( pc_now - pc_res ) ;
            i_len_return = i_len_res - 1 ;
            printf( "%s\n" , CONFIG_REGEX_LOG_BUFFER_FULL );
        }
        pc_res[ i_len_return ] = 0x0 ;
        if( i_exec_option == CONFIG_REGEX_EXEC_ONE ) {
            break ;
        }
    }

    if( p_regex_t_now == &regex_t_pattern ) {
        regfree( &regex_t_pattern ) ;
    }
    return i_len_return ;
}

/**
 * @brief Extract final string result by applying multiple regular expressions sequentially.
 * @details Each regex pattern is applied to the result from previous pattern,
 *          allowing complex multi-stage extraction.
 * @param pc_buff Input buffer to process.
 * @param pc_res_in Output buffer for final result.
 * @param i_len_res Length of result buffer.
 * @param i_regex_num Number of regex operations to apply.
 * @param ... Variable arguments: action1, pattern1/flags1, action2, pattern2/flags2, ...
 * @return Length of extracted result on success, 0 on failure.
 */
int config_regex_extract( char *pc_buff , char *pc_res_in , \
    int i_len_res , int i_regex_num , ... )
{
    va_list va_list_regex ;
    char *pc_pattern = NULL , *pc_split = NULL , *pc_replace = NULL , \
        *pc_res_tmp = NULL , *pc_source = NULL , *pc_target = NULL ;
    int i , i_len = 0 , i_action , i_regex_option , i_split_option ;
    regex_t *p_regex_t ;

    if ( i_len_res > 0 ) {
        pc_res_tmp = ( char * )calloc( 1 , i_len_res ) ;
    }
    else {
        return 0 ;
    }
    pc_res_in[ 0 ] = 0 ;
    va_start( va_list_regex, i_regex_num ) ;

    for( i = 0 ; i < i_regex_num ; i ++ ) {
        if ( ( pc_source == NULL ) || ( pc_target == NULL ) ) {
            pc_source = pc_buff ;
            pc_target = pc_res_in ;
        }
        else {
            if( pc_target == pc_res_in ) {
                pc_target = pc_res_tmp ;
                pc_source = pc_res_in ;
            }
            else {
                pc_target = pc_res_in ;
                pc_source = pc_res_tmp ;
            }
        }
        i_action = ( int )va_arg( va_list_regex , int ) ;
        switch( i_action ) {
            // Extract all matching strings
            case CONFIG_REGEX_ACTION_PATTERN_MATCH_ALL :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                pc_split = ( char * )va_arg( va_list_regex , char * ) ;
                i_split_option = ( int )va_arg( va_list_regex , int ) ;
                i_len = config_regex_match( NULL , pc_pattern , i_regex_option , \
                    pc_source , pc_target , i_len_res , pc_split , \
                    i_split_option , CONFIG_REGEX_EXEC_ALL ) ;
                break ;
            // Extract one string
            case CONFIG_REGEX_ACTION_PATTERN_MATCH_ONE :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                i_len = config_regex_match( NULL , pc_pattern , i_regex_option ,\
                    pc_source , pc_target , i_len_res , NULL , CONFIG_REGEX_SPLIT_NONE , \
                    CONFIG_REGEX_EXEC_ONE ) ;
                break ;
            /* Delete all matching strings */
            case CONFIG_REGEX_ACTION_PATTERN_DELETE_ALL :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                i_len = config_regex_replace( NULL , pc_pattern , i_regex_option , \
                    pc_source , pc_target , i_len_res , NULL , CONFIG_REGEX_EXEC_ALL ) ;
                break ;
            // Delete one string
            case CONFIG_REGEX_ACTION_PATTERN_DELETE_ONE :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                i_len = config_regex_replace( NULL , pc_pattern , i_regex_option , \
                    pc_source , pc_target , i_len_res , NULL , CONFIG_REGEX_EXEC_ONE ) ;
                break ;
            /* Replace all matching strings */
            case CONFIG_REGEX_ACTION_PATTERN_REPLACE_ALL :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                pc_replace = ( char * )va_arg( va_list_regex , char * ) ;
                i_len = config_regex_replace( NULL , pc_pattern , i_regex_option , \
                    pc_source , pc_target , i_len_res , pc_replace , CONFIG_REGEX_EXEC_ALL);
                break ;
            // Replace one string
            case CONFIG_REGEX_ACTION_PATTERN_REPLACE_ONE :
                pc_pattern = ( char * )va_arg( va_list_regex , char * ) ;
                i_regex_option = ( int )va_arg( va_list_regex , int ) ;
                pc_replace = ( char * )va_arg( va_list_regex , char * ) ;
                i_len = config_regex_replace( NULL , pc_pattern , i_regex_option , \
                    pc_source , pc_target , i_len_res , pc_replace , CONFIG_REGEX_EXEC_ONE);
                break ;
            // Extract all matching strings
            case CONFIG_REGEX_ACTION_COMPILED_MATCH_ALL :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                pc_split = ( char * )va_arg( va_list_regex , char * ) ;
                i_split_option = ( int )va_arg( va_list_regex , int ) ;
                i_len = config_regex_match( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , pc_split , i_split_option , CONFIG_REGEX_EXEC_ALL);
                break ;
            // Extract one string
            case CONFIG_REGEX_ACTION_COMPILED_MATCH_ONE :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                i_len = config_regex_match( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , NULL , CONFIG_REGEX_SPLIT_NONE , CONFIG_REGEX_EXEC_ONE ) ;
                break ;
            /* Delete all matching strings */
            case CONFIG_REGEX_ACTION_COMPILED_DELETE_ALL :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                i_len = config_regex_replace( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , NULL , CONFIG_REGEX_EXEC_ALL ) ;
                break ;
            // Delete one string
            case CONFIG_REGEX_ACTION_COMPILED_DELETE_ONE :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                i_len = config_regex_replace( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , NULL , CONFIG_REGEX_EXEC_ONE ) ;
                break ;
            /* Replace all matching strings */
            case CONFIG_REGEX_ACTION_COMPILED_REPLACE_ALL :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                pc_replace = ( char * )va_arg( va_list_regex , char * ) ;
                i_len = config_regex_replace( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , pc_replace , CONFIG_REGEX_EXEC_ALL) ;
                break ;
            // Replace one string
            case CONFIG_REGEX_ACTION_COMPILED_REPLACE_ONE :
                p_regex_t = ( regex_t * )va_arg( va_list_regex , regex_t * ) ;
                pc_replace = ( char * )va_arg( va_list_regex , char * ) ;
                i_len = config_regex_replace( p_regex_t , NULL , 0  , pc_source , \
                    pc_target , i_len_res , pc_replace , CONFIG_REGEX_EXEC_ONE ) ;
                break ;
            default :
                printf( "error\n" );
        }

        if ( i_len <= 0 ) {
            break ;
        }
    }
    va_end( va_list_regex ) ;
    if( pc_target != pc_res_in ) {
        memcpy( pc_res_in , pc_target , i_len_res ) ;
    }
    FREE_POINT( pc_res_tmp ) ;
    return i_len ;
}






