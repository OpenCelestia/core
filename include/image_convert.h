// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/image_convert.
 *
 * Image format conversion and ROI utilities (YUV/RGB).
 */
#ifndef SYSTEM_CORE_IMAGE_CONVERT_H
#define SYSTEM_CORE_IMAGE_CONVERT_H

#include "system_error.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ============================================================================
 * Error Code Definitions
 * ============================================================================ */

/* ========== Image Convert Module Base Error Codes ========== */
#define IMAGE_CONVERT_OK                     SYSTEM_SUCCESS
#define IMAGE_CONVERT_ERROR_INVALID_PARAM    SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_INVALID_PARAM)
#define IMAGE_CONVERT_ERROR_OPERATION_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, ERROR_OPERATION_FAILED)
#define IMAGE_CONVERT_ERROR_YUV_CONVERT_FAILED SYSTEM_ERROR_CODE(SYSTEM_DOMAIN, SYSTEM_MODULE_UTILS, 0x001A)

typedef system_error_t image_convert_error_t;

/**
 * @brief Resize YUV420SP ROI region.
 */
int yuv420sp_roi_resize(unsigned char *yuv420sp_in, unsigned short width, unsigned short height,
                        unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_width, unsigned short roi_height,
                        unsigned short out_width, unsigned short out_height, unsigned char *yuv420sp_out);

/**
 * @brief Copy YUV420SP ROI region.
 */
int yuv420sp_roi_copy(unsigned char *yuv420sp_in, unsigned short width, unsigned short height,
                      unsigned short out_x, unsigned short out_y, unsigned short out_width, unsigned short out_height,
                      unsigned char *yuv420sp_out);

/**
 * @brief Resize YUV420SP ROI and convert to RGB line (version 1).
 */
int yuv420sp_roi_resize_rgbline_version1(unsigned char *yuv420sp, unsigned short ih, unsigned short iw,
                                        unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
                                        unsigned char *rgb_line, unsigned short oh, unsigned short ow);

/**
 * @brief Resize YUV420SP ROI and convert to RGB line (version 2, 4-byte write).
 */
int yuv420sp_roi_resize_rgbline_version2(unsigned char *yuv420sp, unsigned short ih, unsigned short iw,
                                        unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
                                        unsigned char *rgb_line, unsigned short oh, unsigned short ow);

/**
 * @brief Convert RGB line to YUV420SP.
 */
int rgbline_to_yuv_420sp(unsigned char *pin, int width, int height, unsigned char *pout);

/**
 * @brief Save RGB line and YUV data to file.
 */
void save_rgbline_and_yuv(void *rgb_data, const char *save_path, int rgbline_height, int rgbline_width, int count);

/**
 * @brief Resize RGB line ROI (version 1).
 */
int rgbline_roi_resize_version1(unsigned char *input, unsigned short ih, unsigned short iw,
                                unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
                                unsigned char *output, unsigned short oh, unsigned short ow);

/**
 * @brief Resize RGB line ROI (version 2, 4-byte write).
 */
int rgbline_roi_resize_version2(unsigned char *input, unsigned short ih, unsigned short iw,
                                unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
                                unsigned char *output, unsigned short oh, unsigned short ow);

/**
 * @brief Resize RGB line ROI (test version).
 */
int rgbline_roi_resize_version3(unsigned char *input, unsigned short ih, unsigned short iw,
                                unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
                                unsigned char *output, unsigned short oh, unsigned short ow);

#ifdef __cplusplus
}
#endif

#endif /* SYSTEM_CORE_IMAGE_CONVERT_H */


