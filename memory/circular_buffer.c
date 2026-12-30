// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/memory.
 *
 * Circular buffer implementation for system/core.
 * Provides thread-safe circular buffer with multiple reader support.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "gthread.h"
#include "log.h"
#include "system_time.h"

#include "circular_buffer.h"

/* Log tag: circular buffer implementation */
#define LOG_TAG "MEMORY_CIRBUF"

#define CIRCULAR_BUFFER_INDEX_MAX_LEN    (1000)          // Maximum number of data units managed
#define CIRCULAR_BUFFER_READERS_MAX      (16)            // Maximum number of readers
#define CIRCULAR_BUFFER_READER_NAME_MAX_LEN  (16)        // Reader name length

typedef struct
{
    char enabled;                                   // Whether unit data is valid
    unsigned int position;                          // Starting offset position of data unit, 0 is the start of circular buffer
    unsigned int data_len;                          // Data unit length
} circular_buffer_index_t;

typedef struct
{
    char name[CIRCULAR_BUFFER_READER_NAME_MAX_LEN]; // Reader name
    char enabled;                                    // Whether reader is active
    unsigned int frame_index;                        // Read position index
} circular_buffer_reader_t;

struct circular_buffer_handle_s
{
    GMutex mutex;                                                           // Management lock
    unsigned char *mem_start;                                              // Circular buffer start position
    unsigned int total_size;                                                // Total size of circular buffer
    unsigned int cur_pos;                                                   // Current writable position
    unsigned int head_index;                                                // Head of index
    int tail_index;                                                         // Tail of index
    circular_buffer_index_t frame_index[CIRCULAR_BUFFER_INDEX_MAX_LEN];    // Unit index
    circular_buffer_reader_t readers[CIRCULAR_BUFFER_READERS_MAX];          // Reader information
};

circular_buffer_handle_t circular_buffer_create(unsigned int mem_size)
{
    if(mem_size == 0)
    {
        log_error("invalid mem_size: %u", mem_size);
        return NULL;
    }

    void *buf_start = (void *)malloc(mem_size);
    if(buf_start == NULL)
    {
        log_error("Memory allocation failed in circular_buffer_create: mem_size=%u, error_code=MEMORY_ERROR_MEMORY", mem_size);
        return NULL;
    }

    struct circular_buffer_handle_s *handle = malloc(sizeof(struct circular_buffer_handle_s));
    if(handle == NULL)
    {
        if(buf_start != NULL)
        {
            free(buf_start);
            buf_start = NULL;
        }
        log_error("Memory allocation failed in circular_buffer_create (handle): size=%zu, error_code=MEMORY_ERROR_MEMORY", 
                  sizeof(struct circular_buffer_handle_s));
        return NULL;
    }
    memset(handle, 0, sizeof(struct circular_buffer_handle_s));
    handle->mem_start = (unsigned char *)buf_start;
    
    handle->cur_pos = 0;
    
    handle->head_index = 0;
    handle->tail_index = -1;
    handle->total_size = mem_size;

    g_mutex_init(&handle->mutex);

    return handle;
    
}


int circular_buffer_destroy(circular_buffer_handle_t handle)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	if(p_handle)
	{
		/* A reload race can leave a broadcast with a freed/garbage handle.
		 * g_mutex_clear() on that address is an alignment fault (seen as
		 * DFAR=0x00a5fefe on the nebula uplink thread). */
		if (((uintptr_t)p_handle & 3u) != 0 || (uintptr_t)p_handle < 0x1000u) {
			log_error("circular_buffer_destroy: invalid handle %p", p_handle);
			return -1;
		}
		g_mutex_clear(&p_handle->mutex);

		void *tmp = p_handle->mem_start;

		if(p_handle != NULL)
		{
			free(p_handle);
			p_handle = NULL;
		}
		
		if(tmp != NULL)
		{
			free(tmp);
			tmp = NULL;
		}
	}

	return 0;
}


unsigned char* circular_buffer_get_write_buffer(circular_buffer_handle_t handle, unsigned int write_len)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;
	
	if(p_handle == NULL || write_len == 0)
	{
		log_error("invalid arguments: handle=%p, write_len=%u", p_handle, write_len);
		return NULL;
	}
	if(write_len > p_handle->total_size)
	{
		log_error("write_len(%u) > total_size(%u)", write_len, p_handle->total_size);
		return NULL;
	}
	
	if(p_handle->cur_pos + write_len > p_handle->total_size)
	{
		return p_handle->mem_start;
	}
	
	return p_handle->mem_start + p_handle->cur_pos;
}



int circular_buffer_put_write_buffer(circular_buffer_handle_t handle, unsigned int write_len)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;
	if(p_handle == NULL || write_len == 0)
	{
		log_error("invalid arguments: handle=%p, write_len=%u", p_handle, write_len);
		return -1;
	}
	if(write_len > p_handle->total_size)
	{
		log_error("write_len=%u > total_size=%u", write_len, p_handle->total_size);
		return -1;
	}

	g_mutex_lock(& p_handle->mutex);
	if (p_handle->head_index >= CIRCULAR_BUFFER_INDEX_MAX_LEN ||
	    (p_handle->tail_index >= 0 && (unsigned int)p_handle->tail_index >= CIRCULAR_BUFFER_INDEX_MAX_LEN)) {
		log_error("circular_buffer_put_write_buffer: invalid index head=%u tail=%d", p_handle->head_index, p_handle->tail_index);
		g_mutex_unlock(& p_handle->mutex);
		return -1;
	}
	if(p_handle->tail_index == -1)
	{
		p_handle->frame_index[p_handle->head_index].enabled   = 1;
		p_handle->frame_index[p_handle->head_index].position  = p_handle->cur_pos;
		p_handle->frame_index[p_handle->head_index].data_len  = write_len;
		p_handle->cur_pos += write_len;
		p_handle->head_index = 1;
		p_handle->tail_index = 0;
		g_mutex_unlock(& p_handle->mutex);
		return 0;
	}
	
	int i = 0;
	// Data wraparound
	if(p_handle->cur_pos + write_len > p_handle->total_size)
	{
		// Clear tail buffer info and check if any reader is at tail, move to latest position if so
		do
		{
			if(p_handle->cur_pos <= p_handle->frame_index[p_handle->tail_index].position &&
			   p_handle->frame_index[p_handle->tail_index].position < p_handle->total_size)
			{
				memset(&p_handle->frame_index[p_handle->tail_index],0,sizeof(circular_buffer_index_t));
				for(i = 0; i < CIRCULAR_BUFFER_READERS_MAX; i++)
				{
					if(p_handle->readers[i].enabled == 1 &&
					   p_handle->readers[i].frame_index == p_handle->tail_index)
					{
					
						p_handle->readers[i].frame_index = p_handle->head_index;
						// Don't log YUV and PCM
						if(strcmp(p_handle->readers[i].name,"YUVBroadcast") != 0 &&
						   strcmp(p_handle->readers[i].name,"PCMBroadcast") != 0)
						{
							log_debug("overwrite: reader=%s write_len=%u cur_pos=%u reader_index=%d frame_index=%u",
							         p_handle->readers[i].name, write_len, p_handle->cur_pos, i, p_handle->readers[i].frame_index);
						}
					}
				}
				p_handle->tail_index = (p_handle->tail_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
				if(p_handle->tail_index == p_handle->head_index)
				{
					break;
				}
				continue;
			}
			break;

		}while(1);

	}
	
	if(p_handle->total_size - p_handle->cur_pos < write_len )
	{
		p_handle->cur_pos = 0;
	}
	// Write from start or continue writing if space available
	do
	{
		if(p_handle->frame_index[p_handle->tail_index].position >= p_handle->cur_pos && 
		   p_handle->frame_index[p_handle->tail_index].position < p_handle->cur_pos + write_len)
		{
			memset(&p_handle->frame_index[p_handle->tail_index],0,sizeof(circular_buffer_index_t));
			for(i = 0; i < CIRCULAR_BUFFER_READERS_MAX; i++)
			{
				if(p_handle->readers[i].enabled == 1 &&
				   p_handle->readers[i].frame_index == p_handle->tail_index)
				{
					p_handle->readers[i].frame_index = p_handle->head_index;
					  
					// Don't log YUV and PCM
					if(strcmp(p_handle->readers[i].name,"YUVBroadcast") != 0 &&
					   strcmp(p_handle->readers[i].name,"PCMBroadcast") != 0)
					{
					log_debug("overwrite: reader=%s write_len=%u cur_pos=%u reader_index=%d frame_index=%u",
					         p_handle->readers[i].name, write_len, p_handle->cur_pos, i, p_handle->readers[i].frame_index);
					}
				}
			}
			p_handle->tail_index = (p_handle->tail_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
			
			if(p_handle->tail_index == p_handle->head_index)
			{
				break;
			}
			continue;
		}
		break;		
			
	}while(1);

	p_handle->frame_index[p_handle->head_index].enabled  = 1;
	p_handle->frame_index[p_handle->head_index].position = p_handle->cur_pos;
	p_handle->frame_index[p_handle->head_index].data_len = write_len;
	p_handle->head_index = (p_handle->head_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
	p_handle->cur_pos += write_len;

	if(p_handle->head_index == p_handle->tail_index)
	{
		/* Slot we just wrote (before tail advance) is (head_index - 1 + N) % N */
		unsigned int last_written = (p_handle->head_index + CIRCULAR_BUFFER_INDEX_MAX_LEN - 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
		memset(&p_handle->frame_index[p_handle->tail_index],0,sizeof(circular_buffer_index_t));
		for(i = 0; i < CIRCULAR_BUFFER_READERS_MAX; i++)
		{
			if(p_handle->readers[i].enabled == 1 &&
			   p_handle->readers[i].frame_index == (unsigned int)p_handle->tail_index)
			{
				p_handle->readers[i].frame_index = last_written;
			}
		}
		p_handle->tail_index = (p_handle->tail_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
	}

	g_mutex_unlock(& p_handle->mutex);
	return 0;
}



int circular_buffer_reader_create(circular_buffer_handle_t handle, const char* name)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	int reader_id = -1;
	int i = 0;
	
	if(p_handle == NULL)
	{
		log_error("circular_buffer_reader_create: handle is NULL");
		return reader_id;
	}
	
	g_mutex_lock(& p_handle->mutex);
	
	for(i = 0; i < CIRCULAR_BUFFER_READERS_MAX; i++)
	{
		if(p_handle->readers[i].enabled == 0)
		{
			reader_id = i;
			break;
		}
	}
	
	if(reader_id < 0)
	{
		log_error("circular_buffer_reader_create: clients are full, max=%d", CIRCULAR_BUFFER_READERS_MAX);
		g_mutex_unlock(& p_handle->mutex);
		return reader_id;
	}
	p_handle->readers[reader_id].enabled = 1;
	/* New reader starts from oldest unread frame (tail) if any; else from head so it will see the next written frame. */
	p_handle->readers[reader_id].frame_index = (p_handle->tail_index >= 0)
		? (unsigned int)p_handle->tail_index
		: p_handle->head_index;
	
	if (NULL != name)
    {
        strncpy(p_handle->readers[reader_id].name, name, CIRCULAR_BUFFER_READER_NAME_MAX_LEN - 1);
    }
	else
	{
		strncpy(p_handle->readers[reader_id].name, "NoName", CIRCULAR_BUFFER_READER_NAME_MAX_LEN - 1);
	}
	/* Always null-terminate so strcmp() in put_write_buffer never reads past the array */
	p_handle->readers[reader_id].name[CIRCULAR_BUFFER_READER_NAME_MAX_LEN - 1] = '\0';

	g_mutex_unlock(& p_handle->mutex);

	log_debug("New Reader[%d]: %s head=%u tail=%d frame_index=%u", reader_id, name ? name : "NoName",
	          p_handle->head_index, p_handle->tail_index, p_handle->readers[reader_id].frame_index);
	return reader_id;
}


int circular_buffer_reader_destroy(circular_buffer_handle_t handle, unsigned int reader_id)
{

	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	int ret = -1;
	if(p_handle == NULL || reader_id < 0 || reader_id >= CIRCULAR_BUFFER_READERS_MAX)
	{
		log_error("circular_buffer_reader_destroy: invalid reader_id=%d", reader_id);
		return ret;
	}

	g_mutex_lock(& p_handle->mutex);

	p_handle->readers[reader_id].enabled = 0;
	p_handle->readers[reader_id].frame_index = 0;
	
    log_debug("delete Reader[%d] %s", reader_id, p_handle->readers[reader_id].name);
    memset(&p_handle->readers[reader_id], 0, sizeof(p_handle->readers[reader_id]));

	g_mutex_unlock(& p_handle->mutex);
	ret = 0;
	
	return ret;
}

int circular_buffer_reader_discard_pending(circular_buffer_handle_t handle, unsigned int reader_id)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	if (p_handle == NULL || reader_id >= CIRCULAR_BUFFER_READERS_MAX) {
		return -1;
	}

	g_mutex_lock(&p_handle->mutex);
	if (p_handle->readers[reader_id].enabled == 0) {
		g_mutex_unlock(&p_handle->mutex);
		return -1;
	}
	p_handle->readers[reader_id].frame_index = p_handle->head_index;
	g_mutex_unlock(&p_handle->mutex);
	return 0;
}

int circular_buffer_reader_seek_newest(circular_buffer_handle_t handle, unsigned int reader_id)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	if (p_handle == NULL || reader_id >= CIRCULAR_BUFFER_READERS_MAX) {
		return -1;
	}

	g_mutex_lock(&p_handle->mutex);
	if (p_handle->readers[reader_id].enabled == 0) {
		g_mutex_unlock(&p_handle->mutex);
		return -1;
	}
	if (p_handle->tail_index < 0) {
		/* Empty buffer: wait at head for the next write. */
		p_handle->readers[reader_id].frame_index = p_handle->head_index;
	} else {
		/* Newest committed slot is the one before head. */
		p_handle->readers[reader_id].frame_index =
		    (p_handle->head_index + CIRCULAR_BUFFER_INDEX_MAX_LEN - 1) %
		    CIRCULAR_BUFFER_INDEX_MAX_LEN;
	}
	g_mutex_unlock(&p_handle->mutex);
	return 0;
}



int circular_buffer_get_data(circular_buffer_handle_t handle, unsigned int reader_id, unsigned char **data_buf, unsigned int *data_size, unsigned int timeout_ms)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;

	unsigned int elapsed_time_ms = 0;
	int ret = -1;
	if(p_handle == NULL || data_buf == NULL || data_size == NULL)
	{
		log_error("circular_buffer_get_data: invalid arguments handle=%p data_buf=%p data_size=%p",
		          p_handle, data_buf, data_size);
		return ret;
	}
	if (reader_id >= CIRCULAR_BUFFER_READERS_MAX)
	{
		log_error("circular_buffer_get_data: reader_id=%u out of range (max=%d)", reader_id, CIRCULAR_BUFFER_READERS_MAX);
		return ret;
	}

	while(1)
	{
		int buf_index;

		g_mutex_lock(& p_handle->mutex);

		if (p_handle->readers[reader_id].enabled == 0) {
			g_mutex_unlock(&p_handle->mutex);
			return ret;
		}

		/* Always re-read: overwrite may relocate this reader while we wait. */
		buf_index = (int)p_handle->readers[reader_id].frame_index;
		if (buf_index < 0 || buf_index >= CIRCULAR_BUFFER_INDEX_MAX_LEN) {
			log_error("circular_buffer_get_data: buf_index=%d out of range (reader_id=%u)", buf_index, reader_id);
			g_mutex_unlock(&p_handle->mutex);
			return ret;
		}

		if(p_handle->frame_index[buf_index].enabled == 1)
		{
			unsigned int position = p_handle->frame_index[buf_index].position;
			unsigned int data_len = p_handle->frame_index[buf_index].data_len;
			/* Avoid returning pointer past buffer end (could cause segfault in caller) */
			if (position >= p_handle->total_size || data_len > p_handle->total_size ||
			    position + data_len > p_handle->total_size) {
				log_error("circular_buffer_get_data: invalid position=%u data_len=%u total_size=%u",
				          position, data_len, p_handle->total_size);
				g_mutex_unlock(&p_handle->mutex);
				return -1;
			}
			*data_buf = p_handle->mem_start + position;
			*data_size = data_len;
			buf_index = (buf_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
			p_handle->readers[reader_id].frame_index = buf_index;
			g_mutex_unlock(& p_handle->mutex);
			return 0;
		}

		g_mutex_unlock(& p_handle->mutex);
		if(timeout_ms > 0)
		{
			if(timeout_ms <= elapsed_time_ms)
			{
				log_debug("circular_buffer_get_data: no data (timeout) reader_id=%u", reader_id);
				return ret;
			}
			system_sleep_ms(5);
			elapsed_time_ms += 5;
		}
		else
		{
			return ret;
		}
	}
}


int circular_buffer_get_data_copy(circular_buffer_handle_t handle, unsigned int reader_id,
                                  unsigned char *out_buf, unsigned int out_buf_size,
                                  unsigned int *out_data_len, unsigned int timeout_ms)
{
	struct circular_buffer_handle_s *p_handle = (struct circular_buffer_handle_s *)handle;
	unsigned int elapsed_time_ms = 0;
	int ret = -1;

	if (p_handle == NULL || out_buf == NULL || out_data_len == NULL) {
		log_error("circular_buffer_get_data_copy: invalid arguments");
		return ret;
	}
	if (out_buf_size == 0) {
		log_error("circular_buffer_get_data_copy: out_buf_size=0");
		return ret;
	}
	if (reader_id >= CIRCULAR_BUFFER_READERS_MAX) {
		log_error("circular_buffer_get_data_copy: reader_id=%u out of range", reader_id);
		return ret;
	}

	while (1) {
		int buf_index;

		g_mutex_lock(&p_handle->mutex);

		if (p_handle->readers[reader_id].enabled == 0) {
			g_mutex_unlock(&p_handle->mutex);
			return ret;
		}

		buf_index = (int)p_handle->readers[reader_id].frame_index;
		if (buf_index < 0 || buf_index >= CIRCULAR_BUFFER_INDEX_MAX_LEN) {
			log_error("circular_buffer_get_data_copy: buf_index=%d out of range", buf_index);
			g_mutex_unlock(&p_handle->mutex);
			return ret;
		}

		if (p_handle->frame_index[buf_index].enabled == 1) {
			unsigned int position = p_handle->frame_index[buf_index].position;
			unsigned int data_len = p_handle->frame_index[buf_index].data_len;
			if (data_len == 0) {
				g_mutex_unlock(&p_handle->mutex);
				return -1;
			}
			if (position >= p_handle->total_size || data_len > p_handle->total_size ||
			    position + data_len > p_handle->total_size) {
				log_error("circular_buffer_get_data_copy: invalid position=%u data_len=%u total=%u", position, data_len, p_handle->total_size);
				g_mutex_unlock(&p_handle->mutex);
				return -1;
			}
			if (data_len > out_buf_size) {
				log_error("circular_buffer_get_data_copy: data_len %u > out_buf_size %u", data_len, out_buf_size);
				g_mutex_unlock(&p_handle->mutex);
				return -1;
			}
			if (p_handle->mem_start == NULL) {
				g_mutex_unlock(&p_handle->mutex);
				return -1;
			}
			memcpy(out_buf, p_handle->mem_start + position, data_len);
			*out_data_len = data_len;
			buf_index = (buf_index + 1) % CIRCULAR_BUFFER_INDEX_MAX_LEN;
			p_handle->readers[reader_id].frame_index = (unsigned int)buf_index;
			g_mutex_unlock(&p_handle->mutex);
			return 0;
		}

		if (timeout_ms == 0) {
			g_mutex_unlock(&p_handle->mutex);
			return ret;
		}
		g_mutex_unlock(&p_handle->mutex);
		if (timeout_ms <= elapsed_time_ms)
			return ret;
		system_sleep_ms(5);
		elapsed_time_ms += 5;
	}
}



