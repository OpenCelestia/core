// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/geometry.
 *
 * Geometry utilities interfaces.
 * Provides helper functions for rectangle and geometry related calculations.
 */
#ifndef SYSTEM_CORE_GEOMETRY_H
#define SYSTEM_CORE_GEOMETRY_H

#include <stdint.h>
#include "system_pixel_format.h"  // For rect_t definition
#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Geometry Module Base Error Codes ========== */
#define GEOMETRY_OK                     SYSTEM_SUCCESS
#define GEOMETRY_ERROR_INVALID_PARAM    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_INVALID_PARAM)
#define GEOMETRY_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_OPERATION_FAILED)

typedef system_error_t geometry_error_t;

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/**
 * @brief UV rectangle structure.
 * @details Uses x, y, width, height to match system/core rect_t convention.
 */
typedef struct {
    double x;       // X coordinate (normalized 0.0-1.0)
    double y;       // Y coordinate (normalized 0.0-1.0)
    double width;   // Width (normalized 0.0-1.0)
    double height;  // Height (normalized 0.0-1.0)
} uv_rect_t;

/* ============================================================================
 * Function Declarations
 * ============================================================================ */

/**
 * @brief Calculate rectangle right boundary.
 * @param rect Pointer to rectangle.
 * @return Right boundary coordinate.
 */
int rect_right(const rect_t *rect);

/**
 * @brief Calculate rectangle bottom boundary.
 * @param rect Pointer to rectangle.
 * @return Bottom boundary coordinate.
 */
int rect_bottom(const rect_t *rect);

/**
 * @brief Calculate rectangle intersection.
 * @param src1 Source rectangle 1.
 * @param src2 Source rectangle 2.
 * @param dst Output rectangle for intersection result.
 * @return 1 if intersection exists, 0 if no intersection.
 */
int rect_intersection(const rect_t *src1, const rect_t *src2, rect_t *dst);

/**
 * @brief Convert integer coordinates to UV coordinates.
 * @param src Source rectangle.
 * @param max_width Maximum width.
 * @param max_height Maximum height.
 * @param dst Output UV rectangle.
 * @return GEOMETRY_OK on success, GEOMETRY_ERROR_INVALID_PARAM on invalid parameter.
 */
int rect_to_uv_rect(const rect_t *src, int max_width, int max_height, uv_rect_t *dst);

/**
 * @brief Convert percentage to real value.
 * @param min Minimum value.
 * @param middle Middle value.
 * @param max Maximum value.
 * @param percent Percentage (0-100).
 * @return Calculated real value.
 */
float percent_to_real_value(float min, float middle, float max, int percent);

/**
 * @brief Convert percentage to value from list.
 * @param percent Percentage (0-100).
 * @param value_list List of values.
 * @param value_count Number of values in list.
 * @return Corresponding value from list.
 */
double percent_to_value(int percent, const double *value_list, int value_count);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_GEOMETRY_H */

