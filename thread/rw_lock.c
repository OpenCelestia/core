// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/thread.
 *
 * Read-write lock implementation for system/core.
 * Provides a simple reader-writer lock API built on pthread primitives.
 */

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#include "system_thread.h"
/* Error codes are defined in system_thread.h */
#include "log.h"

/* Log tag: read-write lock module */
#define LOG_TAG "THREAD_RWLOCK"

/* Read-write lock structure */
typedef struct {
    pthread_mutex_t mutex;          /**< Mutex protecting internal state */
    pthread_cond_t read_cond;       /**< Condition variable for waiting readers */
    pthread_cond_t write_cond;      /**< Condition variable for waiting writers */
    int readers;                    /**< Current number of active readers */
    int writers_waiting;            /**< Number of waiting writers */
    int writer_active;              /**< Whether there is an active writer (0/1) */
} thread_rw_lock_impl_t;

/**
 * @brief Initialize read-write lock.
 * @return Read-write lock handle on success, NULL on failure.
 */
rw_lock_t* rw_lock_create(void)
{
    thread_rw_lock_impl_t *lock = malloc(sizeof(thread_rw_lock_impl_t));
	if(lock == NULL)
	{
        log_error("Memory allocation failed in rw_lock_create: size=%zu, error_code=%d", 
                  sizeof(thread_rw_lock_impl_t), THREAD_ERROR_MEMORY);
		return NULL;
	}

    lock->readers = 0;
    lock->writers_waiting = 0;
    lock->writer_active = 0;
    
    if (pthread_mutex_init(&lock->mutex, NULL) != 0) {
        log_error("pthread_mutex_init failed in rw_lock_create, error_code=%d", 
                  THREAD_ERROR_MUTEX_INIT_FAILED);
        goto cleanup;
    }
    
    if (pthread_cond_init(&lock->read_cond, NULL) != 0) {
        pthread_mutex_destroy(&lock->mutex);
        log_error("pthread_cond_init failed in rw_lock_create (read_cond), error_code=%d", 
                  THREAD_ERROR_COND_INIT_FAILED);
        goto cleanup;
    }
    
    if (pthread_cond_init(&lock->write_cond, NULL) != 0) {
        pthread_mutex_destroy(&lock->mutex);
        pthread_cond_destroy(&lock->read_cond);
        log_error("pthread_cond_init failed in rw_lock_create (write_cond), error_code=%d", 
                  THREAD_ERROR_COND_INIT_FAILED);
        goto cleanup;
    }
    
    return (rw_lock_t*)lock;
	
cleanup:
    if (lock) {
        free(lock);
    }
    return NULL;
}

/**
 * @brief Destroy read-write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_destroy(rw_lock_t *lock) {
    if (!lock) return;

    thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;

    pthread_mutex_destroy(&lock_impl->mutex);
    pthread_cond_destroy(&lock_impl->read_cond);
    pthread_cond_destroy(&lock_impl->write_cond);
	free(lock);
}

/**
 * @brief Acquire read lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_read_lock(rw_lock_t *lock) {
    if (!lock) return;
	
    thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;
		
    pthread_mutex_lock(&lock_impl->mutex);
    
    // If there is an active writer or waiting writers, readers need to wait (writer priority)
    while (lock_impl->writer_active || lock_impl->writers_waiting > 0) {
        pthread_cond_wait(&lock_impl->read_cond, &lock_impl->mutex);
    }
    
    lock_impl->readers++;
    pthread_mutex_unlock(&lock_impl->mutex);
}

/**
 * @brief Try to acquire read lock.
 * @param lock Read-write lock handle.
 * @return 0 on success, non-zero on failure.
 */
int rw_lock_try_read_lock(rw_lock_t *lock) {
    if (!lock) return THREAD_ERROR_INVALID_PARAM;
    
	thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;

    pthread_mutex_lock(&lock_impl->mutex);
    int success = 0;
    
    if (!lock_impl->writer_active && lock_impl->writers_waiting == 0) {
        lock_impl->readers++;
        success = 0;
    } else {
        success = -1;
    }
    
    pthread_mutex_unlock(&lock_impl->mutex);
    return success;
}

/**
 * @brief Release read lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_read_unlock(rw_lock_t *lock) {
    if (!lock) return;

	thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;
    
    pthread_mutex_lock(&lock_impl->mutex);
    lock_impl->readers--;
    
    // If no readers left, wake up waiting writers
    if (lock_impl->readers == 0) {
        pthread_cond_signal(&lock_impl->write_cond);
    }
    
    pthread_mutex_unlock(&lock_impl->mutex);
}

/**
 * @brief Acquire write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_write_lock(rw_lock_t *lock) {
    if (!lock) return;

 	thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;   

    pthread_mutex_lock(&lock_impl->mutex);
    lock_impl->writers_waiting++;
    
    // If there are active readers or writers, writer needs to wait
    while (lock_impl->readers > 0 || lock_impl->writer_active) {
        pthread_cond_wait(&lock_impl->write_cond, &lock_impl->mutex);
    }
    
    lock_impl->writers_waiting--;
    lock_impl->writer_active = 1;
    pthread_mutex_unlock(&lock_impl->mutex);
}

/**
 * @brief Try to acquire write lock.
 * @param lock Read-write lock handle.
 * @return 0 on success, non-zero on failure.
 */
int rw_lock_try_write_lock(rw_lock_t *lock) {
    if (!lock) return THREAD_ERROR_INVALID_PARAM;

 	thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock; 
    
    pthread_mutex_lock(&lock_impl->mutex);
    int success = 0;
    
    if (lock_impl->readers == 0 && !lock_impl->writer_active) {
        lock_impl->writer_active = 1;
        success = 0;
    } else {
        success = -1;
    }
    
    pthread_mutex_unlock(&lock_impl->mutex);
    return success;
}

/**
 * @brief Release write lock.
 * @param lock Read-write lock handle.
 */
void rw_lock_write_unlock(rw_lock_t *lock) {
    if (!lock) return;

 	thread_rw_lock_impl_t *lock_impl = (thread_rw_lock_impl_t*)lock;

    pthread_mutex_lock(&lock_impl->mutex);
    lock_impl->writer_active = 0;
    
    // Prioritize waking up waiting writers (writer priority strategy)
    if (lock_impl->writers_waiting > 0) {
        pthread_cond_signal(&lock_impl->write_cond);
    } 
    // If no writers waiting, wake up all readers
    else {
        pthread_cond_broadcast(&lock_impl->read_cond);
    }
    
    pthread_mutex_unlock(&lock_impl->mutex);
}

/* ================== Test Code ================== */
#ifdef THREAD_RW_LOCK_TEST

#define NUM_READERS 5
#define NUM_WRITERS 3
#define NUM_ITERATIONS 3

static rw_lock_t *test_lock = NULL;
static int shared_data = 0;

static void *reader_thread(void *arg) {
    int id = *(int *)arg;
    
    for (int i = 0; i < NUM_ITERATIONS; i++) {
        // Acquire read lock
        rw_lock_read_lock(test_lock);
        
        // Read shared data
        printf("Reader %d: read data = %d\n", id, shared_data);
        
        // Simulate read time consumption
        usleep(100000); // 100ms
        
        // Release read lock
        rw_lock_read_unlock(test_lock);
        
        // Wait for a while
        usleep(50000); // 50ms
    }
    
    printf("Reader %d exits\n", id);
    return NULL;
}

static void *writer_thread(void *arg) {
    int id = *(int *)arg;
    
    for (int i = 0; i < NUM_ITERATIONS; i++) {
        // Acquire write lock
        rw_lock_write_lock(test_lock);
        
        // Modify shared data
        int new_value = shared_data + 1;
        printf("Writer %d: update data %d -> %d\n", id, shared_data, new_value);
        shared_data = new_value;
        
        // Simulate write time consumption
        usleep(200000); // 200ms
        
        // Release write lock
        rw_lock_write_unlock(test_lock);
        
        // Wait for a while
        usleep(100000); // 100ms
    }
    
    printf("Writer %d exits\n", id);
    return NULL;
}

/* Test read-write lock functionality */
static void test_rw_lock(void) {
    pthread_t readers[NUM_READERS];
    pthread_t writers[NUM_WRITERS];
    int reader_ids[NUM_READERS];
    int writer_ids[NUM_WRITERS];
    
    // Initialize read-write lock
    test_lock = rw_lock_create();
    if (test_lock == NULL) {
        fprintf(stderr, "Read-write lock initialization failed\n");
        return;
    }
    
    printf("===== Read-Write Lock Test =====\n");
    printf("Start %d readers and %d writers, each performs %d operations\n", 
           NUM_READERS, NUM_WRITERS, NUM_ITERATIONS);
    
    // Create reader threads
    for (int i = 0; i < NUM_READERS; i++) {
        reader_ids[i] = i + 1;
        if (pthread_create(&readers[i], NULL, reader_thread, &reader_ids[i]) != 0) {
            perror("Failed to create reader thread");
            return;
        }
    }
    
    // Create writer threads
    for (int i = 0; i < NUM_WRITERS; i++) {
        writer_ids[i] = i + 1;
        if (pthread_create(&writers[i], NULL, writer_thread, &writer_ids[i]) != 0) {
            perror("Failed to create writer thread");
            return;
        }
    }
    
    // Wait for all threads to complete
    for (int i = 0; i < NUM_READERS; i++) {
        pthread_join(readers[i], NULL);
    }
    for (int i = 0; i < NUM_WRITERS; i++) {
        pthread_join(writers[i], NULL);
    }
    
    printf("Final shared data value: %d\n", shared_data);
    printf("Expected value: %d\n", NUM_WRITERS * NUM_ITERATIONS);
    
    // Destroy read-write lock
    rw_lock_destroy(test_lock);
    test_lock = NULL;
}

/* Test read-write lock performance */
static void test_rw_lock_performance(void) {
    const int NUM_OPERATIONS = 1000000;
    rw_lock_t *lock = rw_lock_create();
    
    if (lock == NULL) {
        fprintf(stderr, "Read-write lock initialization failed\n");
        return;
    }
    
    printf("\n===== Read-Write Lock Performance Test =====\n");
    
    // Test read lock performance
    clock_t start = clock();
    for (int i = 0; i < NUM_OPERATIONS; i++) {
        rw_lock_read_lock(lock);
        rw_lock_read_unlock(lock);
    }
    clock_t end = clock();
    double time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    double ops_per_sec = NUM_OPERATIONS / time_used;
    printf("Read lock operations: %.2f ops/sec (%.2f ns/op)\n", 
           ops_per_sec, 1e9 * time_used / NUM_OPERATIONS);
    
    // Test write lock performance
    start = clock();
    for (int i = 0; i < NUM_OPERATIONS; i++) {
        rw_lock_write_lock(lock);
        rw_lock_write_unlock(lock);
    }
    end = clock();
    time_used = ((double)(end - start)) / CLOCKS_PER_SEC;
    ops_per_sec = NUM_OPERATIONS / time_used;
    printf("Write lock operations: %.2f ops/sec (%.2f ns/op)\n", 
           ops_per_sec, 1e9 * time_used / NUM_OPERATIONS);
    
    rw_lock_destroy(lock);
}

/* Test writer priority strategy of read-write lock */
static void test_writer_priority(void) {
    rw_lock_t *lock = rw_lock_create();
    if (lock == NULL) {
        fprintf(stderr, "Read-write lock initialization failed\n");
        return;
    }
    
    printf("\n===== Writer Priority Strategy Test =====\n");
    
    // Acquire read lock
    rw_lock_read_lock(lock);
    printf("Reader 1 acquires read lock\n");
    
    // Create waiting writer thread
    pthread_t writer;
    int writer_id = 1;
    pthread_create(&writer, NULL, writer_thread, &writer_id);
    
    // Give writer time to start and wait
    usleep(100000);
    
    // Try to create new reader
    pthread_t reader;
    int reader_id = 2;
    if (pthread_create(&reader, NULL, reader_thread, &reader_id) != 0) {
        perror("Failed to create reader thread");
        return;
    }
    
    // Give new reader time to try acquiring lock
    usleep(100000);
    
    // Release read lock
    printf("Reader 1 releases read lock\n");
    rw_lock_read_unlock(lock);
    
    // Wait for all threads to complete
    pthread_join(writer, NULL);
    pthread_join(reader, NULL);
    
    rw_lock_destroy(lock);
}

/* Test main function - only used for unit testing */
#ifdef RWLOCK_UNIT_TEST
int main() {
    test_rw_lock();
    test_rw_lock_performance();
    test_writer_priority();
    return 0;
}
#endif /* RWLOCK_UNIT_TEST */

#endif /* THREAD_RW_LOCK_TEST */
