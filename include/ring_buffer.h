// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * Ring buffer module interfaces.
 * Provides thread-safe ring buffer for message passing.
 */

#ifndef SYSTEM_CORE_RING_BUFFER_H
#define SYSTEM_CORE_RING_BUFFER_H

#include "gthread.h"
#include "system_memory.h"  /* For MEMORY_OK and MEMORY_ERROR_* definitions */

#ifdef __cplusplus
extern "C" {
#endif

#define MSG_CNT_MAX  100

/**
 * @brief Ring buffer buffer structure.
 */
typedef struct
{
    char* buf;
    int   buf_len;
} ring_buffer_buf_t;

#define RING_BUFFER_MSG_COUNT_DEFAULT 32

/**
 * @brief Ring buffer structure.
 */
typedef struct
{
    ring_buffer_buf_t *msgs;
    int  head;
    int  tail;
    int  count;
    int  max_count;
    GMutex mutex;
} ring_buffer_t;

/**
 * @brief Create a ring buffer buffer.
 * @param buf Pointer to ring buffer buffer structure.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_buf_create(ring_buffer_buf_t *buf);

/**
 * @brief Clear a ring buffer buffer.
 * @param buf Pointer to ring buffer buffer structure.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_buf_clear(ring_buffer_buf_t *buf);

/**
 * @brief Copy data into ring buffer buffer.
 * @param buf Pointer to ring buffer buffer structure.
 * @param data Input data pointer.
 * @param data_len Data length.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_buf_copy_in(ring_buffer_buf_t *buf, const char* data, int data_len);

/**
 * @brief Copy data out of ring buffer buffer.
 * @param buf Pointer to ring buffer buffer structure.
 * @param data Output data buffer.
 * @param data_len Input/output pointer to data length.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_buf_copy_out(ring_buffer_buf_t *buf, char* data, int* data_len);

/**
 * @brief Initialize ring buffer.
 * @param rb Pointer to ring buffer structure.
 * @param buf_count Number of buffers to allocate.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_init(ring_buffer_t *rb, int buf_count);

/**
 * @brief Deinitialize ring buffer.
 * @param rb Pointer to ring buffer structure.
 * @return 0 on success, -1 on failure.
 */
int ring_buffer_deinit(ring_buffer_t *rb);

/**
 * @brief Push message to ring buffer with wait.
 * @param rb Pointer to ring buffer structure.
 * @param data Input data pointer.
 * @param data_len Data length.
 * @param timeout_ms Timeout in milliseconds (-1 for infinite wait).
 * @param wait_flag Optional wait control pointer (NULL means always retry until timeout).
 * @return MEMORY_OK on success, MEMORY_ERROR_* on failure/timeout.
 * @note This API does not enforce logging policy for retry failures.
 *       Callers decide whether/when to log backpressure conditions.
 */
int ring_buffer_msg_push_wait(ring_buffer_t *rb, const char* data, int data_len, int timeout_ms, int *wait_flag);

/**
 * @brief Push message to ring buffer (non-blocking).
 * @param rb Pointer to ring buffer structure.
 * @param data Input data pointer.
 * @param data_len Data length.
 * @return MEMORY_OK on success, MEMORY_ERROR_* on failure.
 */
int ring_buffer_msg_push(ring_buffer_t *rb, const char* data, int data_len);

/**
 * @brief Pop message from ring buffer.
 * @param rb Pointer to ring buffer structure.
 * @param data Output data buffer.
 * @param data_len Input/output pointer to data length.
 * @return MEMORY_OK on success, MEMORY_ERROR_* on failure.
 */
int ring_buffer_msg_pop(ring_buffer_t *rb, char* data, int* data_len);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_RING_BUFFER_H */


