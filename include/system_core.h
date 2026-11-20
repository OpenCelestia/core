// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core.
 *
 * Unified system-level public header.
 * Aggregates all external interfaces of system/core modules.
 */

#ifndef SYSTEM_CORE_SYSTEM_CORE_H
#define SYSTEM_CORE_SYSTEM_CORE_H

#ifdef __cplusplus
extern "C" {
#endif

/* ========== Basic Dependencies: Always Included by Default ========== */
#include "system_types.h"
#include "system_error.h"
#include "system_version.h"
#include "gthread.h"

/*
 * Configurable module inclusion strategy.
 * Usage:
 *   #define SYSTEM_CORE_IMPORT_ALL 0               // Disable default full inclusion
 *   #define SYSTEM_CORE_IMPORT_CONFIG 1            // Enable individual modules as needed
 *   #include "system_core.h"
 */
#ifndef SYSTEM_CORE_IMPORT_ALL
#define SYSTEM_CORE_IMPORT_ALL 1
#endif

#ifndef SYSTEM_CORE_IMPORT_CONFIG
#define SYSTEM_CORE_IMPORT_CONFIG SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_LOG
#define SYSTEM_CORE_IMPORT_LOG SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_THREAD
#define SYSTEM_CORE_IMPORT_THREAD SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_TIME
#define SYSTEM_CORE_IMPORT_TIME SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_TIMER
#define SYSTEM_CORE_IMPORT_TIMER SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_UTILS
#define SYSTEM_CORE_IMPORT_UTILS SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_IMAGE_CONVERT
#define SYSTEM_CORE_IMPORT_IMAGE_CONVERT SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_BASE64
#define SYSTEM_CORE_IMPORT_BASE64 SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_CRC32
#define SYSTEM_CORE_IMPORT_CRC32 SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_MD5
#define SYSTEM_CORE_IMPORT_MD5 SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_CIRCULAR_BUFFER
#define SYSTEM_CORE_IMPORT_CIRCULAR_BUFFER SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_MEMORY
#define SYSTEM_CORE_IMPORT_MEMORY SYSTEM_CORE_IMPORT_ALL
#endif
#ifndef SYSTEM_CORE_IMPORT_WATCHDOG
#define SYSTEM_CORE_IMPORT_WATCHDOG SYSTEM_CORE_IMPORT_ALL
#endif

#ifndef MAX
#define MAX(x,y) ((x) >= (y) ? (x) : (y))
#endif
#ifndef MIN
#define MIN(x,y) ((x) <= (y) ? (x) : (y))
#endif
#ifndef PARAM_IN_RANGE
#define PARAM_IN_RANGE(_val, _min, _max) MIN(MAX((_min), (_val)), (_max))
#endif

/* ========== Configuration Management Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_CONFIG
#include "system_config.h"
#endif

/* ========== Log Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_LOG
#include "log.h"
#endif

/* ========== Thread Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_THREAD
#include "system_thread.h"
#endif

/* ========== Time/Timer Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_TIME
#include "system_time.h"
#endif
#if SYSTEM_CORE_IMPORT_TIMER
#include "timer.h"
#endif

/* ========== Utilities Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_UTILS
#include "string_utils.h"
#include "geometry.h"
#endif
#if SYSTEM_CORE_IMPORT_IMAGE_CONVERT
#include "image_convert.h"
#endif

/* ========== Crypto Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_BASE64
#include "base64.h"
#endif
#if SYSTEM_CORE_IMPORT_CRC32
#include "crc32.h"
#endif
#if SYSTEM_CORE_IMPORT_MD5
#include "md5.h"
#endif

/* ========== Memory Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_CIRCULAR_BUFFER
#include "circular_buffer.h"
#endif

/* ========== Memory Management Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_MEMORY
#include "system_memory.h"
#endif

/* ========== Watchdog Module (Optional) ========== */
#if SYSTEM_CORE_IMPORT_WATCHDOG
#include "watchdog.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_SYSTEM_CORE_H */

