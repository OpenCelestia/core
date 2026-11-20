// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * Ring buffer implementation for system/core.
 * Provides thread-safe ring buffer for message queue operations.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "system_types.h"
#include "gthread.h"
#include "ring_buffer.h"
/* Error codes are defined in system_memory.h */
#include "system_time.h"
#include "log.h"

/* Log tag: ring buffer module */
#define LOG_TAG "MEMORY_RINGBUF"

/**
 * @brief Create ring buffer buffer structure.
 * @param buf Pointer to ring buffer buffer structure.
 * @return MEMORY_OK on success.
 */
int ring_buffer_buf_create(ring_buffer_buf_t *buf)
{
    buf->buf = NULL;
    buf->buf_len = 0;
    return MEMORY_OK;
}

/**
 * @brief Clear ring buffer buffer structure.
 * @param buf Pointer to ring buffer buffer structure.
 * @return MEMORY_OK on success.
 */
int ring_buffer_buf_clear(ring_buffer_buf_t *buf)
{
    if (buf->buf != NULL)
    {
        free(buf->buf);
        buf->buf = NULL;
    }
    buf->buf_len = 0;

    return MEMORY_OK;
}

/**
 * @brief Copy data into ring buffer buffer.
 * @param buf      Pointer to ring buffer buffer structure.
 * @param data     Source data pointer.
 * @param data_len Length of data in bytes.
 * @return MEMORY_OK on success, MEMORY_ERROR_INVALID_PARAM on invalid parameter,
 *         MEMORY_ERROR_MEMORY on memory allocation failure.
 */
int ring_buffer_buf_copy_in(ring_buffer_buf_t *buf, const char* data, int data_len)
{
    if (data == NULL || data_len <= 0)
    {
        return MEMORY_ERROR_INVALID_PARAM;
    }

    buf->buf = (char*)malloc(data_len);
    if (buf->buf == NULL)
    {
        log_error("Memory allocation failed in ring_buffer_buf_copy_in: size=%d, error_code=%d", 
                  data_len, MEMORY_ERROR_MEMORY);
        return MEMORY_ERROR_MEMORY;
    }

    buf->buf_len = data_len;
    memcpy(buf->buf, data, buf->buf_len);

    return MEMORY_OK;
}

/**
 * @brief Copy data out from ring buffer buffer.
 * @param buf      Pointer to ring buffer buffer structure.
 * @param data     Destination buffer pointer.
 * @param data_len Output pointer for copied data length.
 * @return MEMORY_OK on success, MEMORY_ERROR_INVALID_PARAM on invalid parameter.
 */
int ring_buffer_buf_copy_out(ring_buffer_buf_t *buf, char* data, int* data_len)
{
    if (data == NULL || data_len == NULL)
    {
        return MEMORY_ERROR_INVALID_PARAM;
    }

    if (buf->buf_len == 0)
    {
        *data_len = 0;
        return MEMORY_OK;
    }

    *data_len = buf->buf_len;
    memcpy(data, buf->buf, buf->buf_len);

    return MEMORY_OK;
}

/**
 * @brief Initialize ring buffer.
 * @param rb        Pointer to ring buffer structure.
 * @param buf_count Maximum number of messages in buffer.
 * @return MEMORY_OK on success.
 */
int ring_buffer_init(ring_buffer_t *rb, int buf_count)
{
    if (rb == NULL) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    memset(rb, 0, sizeof(ring_buffer_t));
    rb->max_count = (buf_count > 0) ? buf_count : RING_BUFFER_MSG_COUNT_DEFAULT;
    rb->head = -1;
    rb->tail = -1;
    rb->count = 0;
    g_mutex_init(&rb->mutex);
    rb->msgs = (ring_buffer_buf_t *)calloc((size_t)rb->max_count, sizeof(ring_buffer_buf_t));
    if (rb->msgs == NULL) {
        g_mutex_clear(&rb->mutex);
        return MEMORY_ERROR_MEMORY;
    }
    for (int i = 0; i < rb->max_count; ++i) {
        ring_buffer_buf_create(&rb->msgs[i]);
    }
    return MEMORY_OK;
}

/**
 * @brief Deinitialize ring buffer.
 * @param rb Pointer to ring buffer structure.
 * @return MEMORY_OK on success.
 */
int ring_buffer_deinit(ring_buffer_t *rb)
{
    if (rb == NULL) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    if (rb->msgs != NULL) {
        for (int i = 0; i < rb->max_count; ++i) {
            ring_buffer_buf_clear(&rb->msgs[i]);
        }
        free(rb->msgs);
        rb->msgs = NULL;
    }
    rb->head = -1;
    rb->tail = -1;
    rb->count = 0;
    rb->max_count = 0;
    g_mutex_clear(&rb->mutex);
    return MEMORY_OK;
}

static int ring_buffer_msg_push_internal(ring_buffer_t *rb, const char* data, int data_len, int log_overflow)
{
    if (rb == NULL || rb->msgs == NULL || rb->max_count <= 0) {
        return MEMORY_ERROR_INVALID_PARAM;
    }

    g_mutex_lock(&rb->mutex);
    if (rb->count == rb->max_count)
    {
        int count = rb->count;
        int max_count = rb->max_count;
        g_mutex_unlock(&rb->mutex);
        if (log_overflow) {
            log_error("Ring buffer overflow in ring_buffer_msg_push: count=%d, max=%d, error_code=%d",
                      count, max_count, MEMORY_ERROR_BUFFER_OVERFLOW);
        }
        return MEMORY_ERROR_BUFFER_OVERFLOW;
    }

    if (rb->head == -1)
    {
        rb->head = 0;
        rb->tail = 0;
    }
    else
    {
        rb->tail = (++rb->tail) % rb->max_count;
    }

    ring_buffer_buf_clear(&rb->msgs[rb->tail]);
    int ret = ring_buffer_buf_copy_in(&rb->msgs[rb->tail], data, data_len);
    if (ret != MEMORY_OK) {
        g_mutex_unlock(&rb->mutex);
        return ret;
    }

    rb->count++;
    g_mutex_unlock(&rb->mutex);

    return MEMORY_OK;
}

/**
 * @brief Push message to ring buffer with wait-retry semantics.
 * @param rb         Pointer to ring buffer structure.
 * @param data       Message data pointer.
 * @param data_len   Message data length in bytes.
 * @param timeout_ms Timeout in milliseconds (-1 for infinite wait).
 * @param wait_flag  Optional pointer controlling retry loop (NULL means always wait).
 * @return MEMORY_OK on success, otherwise MEMORY_ERROR_* from push path or timeout.
 */
int ring_buffer_msg_push_wait(ring_buffer_t *rb, const char* data, int data_len, int timeout_ms, int *wait_flag)
{
    long long start_time = system_get_sys_run_time64();
    int ret = MEMORY_ERROR_OPERATION_FAILED;
    int keep_waiting = 1;

    do
    {
        /* In wait mode, keep retrying without forcing per-attempt overflow logs. */
        ret = ring_buffer_msg_push_internal(rb, data, data_len, 0);
        if (ret == MEMORY_OK) {
            break;
        }

        if (timeout_ms != -1 && (system_get_sys_run_time64() - start_time) > timeout_ms) {
            break;
        }

        system_sleep_ms(10);
        keep_waiting = (wait_flag == NULL) ? 1 : (*wait_flag != 0);
    } while (keep_waiting);

    return ret;
}

/**
 * @brief Push message to ring buffer.
 * @param rb       Pointer to ring buffer structure.
 * @param data     Message data pointer.
 * @param data_len Message data length in bytes.
 * @return MEMORY_OK on success, MEMORY_ERROR_BUFFER_OVERFLOW on buffer full.
 */
int ring_buffer_msg_push(ring_buffer_t *rb, const char* data, int data_len)
{
    return ring_buffer_msg_push_internal(rb, data, data_len, 1);
}

/**
 * @brief Pop message from ring buffer.
 * @param rb       Pointer to ring buffer structure.
 * @param data     Destination buffer pointer.
 * @param data_len Output pointer for message data length.
 * @return MEMORY_OK on success, MEMORY_ERROR_BUFFER_UNDERFLOW on buffer empty.
 */
int ring_buffer_msg_pop(ring_buffer_t *rb, char* data, int* data_len)
{
    if (rb == NULL || rb->msgs == NULL || rb->max_count <= 0) {
        return MEMORY_ERROR_INVALID_PARAM;
    }
    g_mutex_lock(&rb->mutex);
    if (rb->count < 1)
    {
        g_mutex_unlock(&rb->mutex);
        return MEMORY_ERROR_BUFFER_UNDERFLOW;
    }

    int ret = ring_buffer_buf_copy_out(&rb->msgs[rb->head], data, data_len);
    if (ret != MEMORY_OK) {
        g_mutex_unlock(&rb->mutex);
        return ret;
    }
    ring_buffer_buf_clear(&rb->msgs[rb->head]);
    rb->count--;
    if (rb->count == 0)
    {
        rb->head = -1;
        rb->tail = -1;
    }
    else
    {
        rb->head = (++rb->head) % rb->max_count;
    }
    g_mutex_unlock(&rb->mutex);
    return MEMORY_OK;
}


