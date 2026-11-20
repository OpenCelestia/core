// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/utils.
 *
 * File utility interfaces for system/core.
 * Provides simple file read/write wrappers.
 */

#ifndef SYSTEM_CORE_SYSTEM_FILE_H
#define SYSTEM_CORE_SYSTEM_FILE_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Read data from file.
 * @param file_path File path to read from.
 * @param buffer Buffer to store read data.
 * @param buffer_len Buffer length.
 * @return Number of bytes read on success, negative value on failure.
 */
int system_file_read(const char *file_path, char *buffer, size_t buffer_len);

/**
 * @brief Write data to file.
 * @param file_path File path to write to.
 * @param data Data to write.
 * @param data_len Data length.
 * @return Number of bytes written on success, negative value on failure.
 */
int system_file_write(const char *file_path, const char* data, size_t data_len);

/**
 * @brief Read all data from file.
 * @param file_path File path to read from.
 * @param buffer Buffer to store read data.
 * @param max_len Maximum buffer length.
 * @return Number of bytes read on success, negative value on failure.
 */
int system_file_read_all(const char *file_path, char *buffer, size_t max_len);

/**
 * @brief Extract directory path from full file path.
 * @details Example: /ss/xxx/jjj/abc.mp4 -> /ss/xxx/jjj/
 * @param pInput Input full file path.
 * @param pOutput Output buffer to store directory path.
 * @param iOutLen Output buffer length.
 * @return 0 on success, negative value on failure.
 */
int system_get_file_path(char *pInput, char *pOutput, int iOutLen);

/**
 * @brief Extract file name from full file path.
 * @details Example: /ss/xxx/jjj/abc.mp4 -> abc.mp4
 * @param pInput Input full file path.
 * @param pOutput Output buffer to store file name.
 * @param iOutLen Output buffer length.
 * @return 0 on success, negative value on failure.
 */
int system_get_file_name(char *pInput, char *pOutput, int iOutLen);

/**
 * @brief Get file size in bytes.
 * @param pc_file File path.
 * @return File size in bytes on success, negative value on failure.
 */
int system_get_file_size(char *pc_file);







#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_FILE_H */

