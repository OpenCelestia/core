// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * Circular buffer module interfaces.
 * Provides thread-safe circular buffer with multiple reader support.
 */

#ifndef SYSTEM_CORE_CIRCULAR_BUFFER_H
#define SYSTEM_CORE_CIRCULAR_BUFFER_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct circular_buffer_handle_s* circular_buffer_handle_t;

/**
 * @brief Usage flow consists of two parts:
 *        1) Put data into circular buffer: circular_buffer_create() -> circular_buffer_get_write_buffer() -> circular_buffer_put_write_buffer()
 *        2) Register a reader and read data: circular_buffer_reader_create() -> circular_buffer_get_data()
 * @details Notes:
 *          - circular_buffer_reader_create() returns reader_id, which must be passed to circular_buffer_get_data()
 *          - After circular_buffer_reader_create(), call circular_buffer_reader_destroy() when done reading
 *          - circular_buffer_create() and circular_buffer_destroy() are paired
 */

/**
 * @brief Create a new circular buffer.
 * @param mem_size Memory size in bytes for the circular buffer.
 * @return Handle to circular buffer on success, NULL on failure.
 */
circular_buffer_handle_t circular_buffer_create(unsigned int mem_size);

/**
 * @brief Destroy a circular buffer.
 * @param handle Circular buffer handle.
 * @return 0 on success, -1 on failure.
 */
int circular_buffer_destroy(circular_buffer_handle_t handle);

/**
 * @brief Get write buffer address from circular buffer.
 * @param handle Circular buffer handle.
 * @param write_len Length of data to write.
 * @return Pointer to write buffer on success, NULL on failure.
 */
unsigned char* circular_buffer_get_write_buffer(circular_buffer_handle_t handle, unsigned int write_len);

/**
 * @brief Commit written data and update circular buffer.
 * @param handle Circular buffer handle.
 * @param write_len Length of data written.
 * @return 0 on success, -1 on failure.
 */
int circular_buffer_put_write_buffer(circular_buffer_handle_t handle, unsigned int write_len);

/**
 * @brief Register a reader for the circular buffer.
 * @param handle Circular buffer handle.
 * @param name Reader name (can be NULL).
 * @return Reader ID on success, -1 on failure.
 */
int circular_buffer_reader_create(circular_buffer_handle_t handle, const char* name);

/**
 * @brief Unregister a reader from the circular buffer.
 * @param handle Circular buffer handle.
 * @param reader_id Reader ID returned by circular_buffer_reader_create().
 * @return 0 on success, -1 on failure.
 */
int circular_buffer_reader_destroy(circular_buffer_handle_t handle, unsigned int reader_id);

/**
 * @brief Skip all unread frames for a reader; next read waits for newly written data.
 * @param handle Circular buffer handle.
 * @param reader_id Reader ID.
 * @return 0 on success, -1 on failure.
 */
int circular_buffer_reader_discard_pending(circular_buffer_handle_t handle, unsigned int reader_id);

/**
 * @brief Move reader to the newest committed frame (or head if buffer empty).
 * @param handle Circular buffer handle.
 * @param reader_id Reader ID.
 * @return 0 on success, -1 on failure.
 */
int circular_buffer_reader_seek_newest(circular_buffer_handle_t handle, unsigned int reader_id);

/**
 * @brief Get data from circular buffer for a specific reader.
 * @param handle Circular buffer handle.
 * @param reader_id Reader ID returned by circular_buffer_reader_create().
 * @param data_buf Output pointer to data buffer.
 * @param data_size Output pointer to data size.
 * @param timeout_ms Timeout in milliseconds (0 for non-blocking).
 * @return 0 on success, -1 on failure or timeout.
 */
int circular_buffer_get_data(circular_buffer_handle_t handle, unsigned int reader_id, unsigned char **data_buf, unsigned int *data_size, unsigned int timeout_ms);

/**
 * @brief Get and copy one frame from circular buffer (copy done under lock to avoid producer race).
 * @param handle       Circular buffer handle.
 * @param reader_id    Reader ID.
 * @param out_buf      Buffer to copy frame into (header + payload).
 * @param out_buf_size Size of out_buf (must be >= frame size in ring).
 * @param out_data_len Output: bytes copied.
 * @param timeout_ms   Timeout in ms (0 = non-blocking).
 * @return 0 on success, -1 on failure or timeout.
 */
#define CIRCULAR_BUFFER_HAS_GET_DATA_COPY 1
int circular_buffer_get_data_copy(circular_buffer_handle_t handle, unsigned int reader_id,
                                  unsigned char *out_buf, unsigned int out_buf_size,
                                  unsigned int *out_data_len, unsigned int timeout_ms);

/* Note: legacy CIRBUF_HANDLE/cirbuf_* macros have been removed.
 * Please use circular_buffer_* APIs and circular_buffer_handle_t directly.
 */

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_CIRCULAR_BUFFER_H */

