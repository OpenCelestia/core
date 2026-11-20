// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/geometry.
 *
 * Geometry utilities implementation.
 * Provides helper functions for rectangle and geometry related calculations.
 */

#include <stdio.h>
#include "geometry.h"
/* Error codes are defined in geometry.h */
#include "log.h"

/* Log tag: geometry utilities module */
#define LOG_TAG "GEOMETRY"

/**
 * @brief Calculate rectangle right boundary.
 * @param rect Rectangle pointer.
 * @return Right boundary value, 0 if rect is NULL.
 */
int rect_right(const rect_t *rect)
{
	if (rect == NULL) {
		return 0;
	}
	return rect->x + rect->width;
}

/**
 * @brief Calculate rectangle bottom boundary.
 * @param rect Rectangle pointer.
 * @return Bottom boundary value, 0 if rect is NULL.
 */
int rect_bottom(const rect_t *rect)
{
	if (rect == NULL) {
		return 0;
	}
	return rect->y + rect->height;
}

/**
 * @brief Calculate rectangle intersection.
 * @param src1 First source rectangle.
 * @param src2 Second source rectangle.
 * @param dst  Output rectangle for intersection result (can be NULL).
 * @return 1 if intersection exists, 0 otherwise.
 */
int rect_intersection(const rect_t *src1, const rect_t *src2, rect_t *dst)
{
	if (src1 == NULL || src2 == NULL) {
		return 0;
	}
	
	int left = src1->x > src2->x ? src1->x : src2->x;
	int top = src1->y > src2->y ? src1->y : src2->y;
	int right = rect_right(src1) < rect_right(src2) ? rect_right(src1) : rect_right(src2);
	int bottom = rect_bottom(src1) < rect_bottom(src2) ? rect_bottom(src1) : rect_bottom(src2);
	int width = right - left;
	int height = bottom - top;

	if (width < 1 || height < 1) {
		return 0;
	}

	if (dst != NULL) {
		dst->x = left;
		dst->y = top;
		dst->width = width;
		dst->height = height;
	}

	return 1;
}

/**
 * @brief Convert integer coordinates to UV coordinates.
 * @param src        Source rectangle with integer coordinates.
 * @param max_width  Maximum width for normalization.
 * @param max_height Maximum height for normalization.
 * @param dst        Output rectangle with UV coordinates.
 * @return GEOMETRY_OK on success, GEOMETRY_ERROR_INVALID_PARAM on parameter error.
 */
int rect_to_uv_rect(const rect_t *src, int max_width, int max_height, uv_rect_t *dst)
{
	if (src == NULL || dst == NULL || max_width < 1 || max_height < 1) {
		return GEOMETRY_ERROR_INVALID_PARAM;
	}

	dst->x = (double)src->x / (double)max_width;
	dst->y = (double)src->y / (double)max_height;
	dst->width = (double)src->width / (double)max_width;
	dst->height = (double)src->height / (double)max_height;

	return GEOMETRY_OK;
}

/**
 * @brief Convert percentage to real value.
 * @param min     Minimum value.
 * @param middle  Middle value.
 * @param max     Maximum value.
 * @param percent Percentage value (0-100).
 * @return Calculated real value.
 */
float percent_to_real_value(float min, float middle, float max, int percent)
{
	float real_value = middle;
	if (percent <= 50) {
		real_value = min + (middle - min) * percent / 50.0f;
	} else {
		real_value = middle + (max - middle) * (percent - 50) / 50.0f;
	}

	return real_value;
}

/**
 * @brief Convert percentage to value from list.
 * @param percent     Percentage value (0-100).
 * @param value_list  Array of values.
 * @param value_count Number of values in array.
 * @return Value from list corresponding to percentage, 0.0 on parameter error.
 */
double percent_to_value(int percent, const double *value_list, int value_count)
{
    if (value_list == NULL || value_count <= 0) {
        return 0.0;
    }
    
    int level = percent / (100 / value_count) - 1;
    
    if (level < 0) {
        level = 0;
    } else if (level >= value_count) {
        level = value_count - 1;
    }

    return value_list[level];
}

