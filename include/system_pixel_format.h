/*
 * system/core/include/system_pixel_format.h
 * System pixel format definitions (renamed from graphics-base.h)
 * Common graphics base types (system_rect/rect_t, transform, pixel_format) shared across layers.
 * Note: tag is `system_rect`, not `rect`, to avoid clashing with AnyCloud `ak_venc.h`'s `struct rect`.
 */
#ifndef SYSTEM_CORE_SYSTEM_PIXEL_FORMAT_H
#define SYSTEM_CORE_SYSTEM_PIXEL_FORMAT_H

#include <stdint.h>

struct system_rect {
    int32_t x;
    int32_t y;
    uint32_t width;
    uint32_t height;
};

typedef struct system_rect rect_t;

typedef enum {
    TRANSFORM_NONE          = 0,
    TRANSFORM_FLIP_HOR      = 1,    // (1 << 0)
    TRANSFORM_FLIP_VER      = 2,    // (1 << 1)
    TRANSFORM_ROTATE_180    = 3,    // (FLIP_H | FLIP_V)
    TRANSFORM_ROTATE_90     = 4,    // (1 << 2)
    TRANSFORM_ROTATE_270    = 7,    // ((FLIP_H | FLIP_V) | ROT_90)
} transform_t;


typedef enum system_pixel_format {

    /* RGB32/24/16 */
    SYSTEM_PIXEL_FORMAT_RGBA_8888              = 0x1,
    SYSTEM_PIXEL_FORMAT_RGBX_8888              = 0x2,
    SYSTEM_PIXEL_FORMAT_BGRA_8888              = 0x3,
    SYSTEM_PIXEL_FORMAT_RGBA_1010102           = 0x4,

    SYSTEM_PIXEL_FORMAT_ARGB_8888              = 0x5,
    SYSTEM_PIXEL_FORMAT_ABGR_8888              = 0x6,

    SYSTEM_PIXEL_FORMAT_RGB_888                = 0x7,
    SYSTEM_PIXEL_FORMAT_BGR_888                = 0x8,

    SYSTEM_PIXEL_FORMAT_RGB_565                = 0x9,
    SYSTEM_PIXEL_FORMAT_BGR_565                = 0xA,

    SYSTEM_PIXEL_FORMAT_RGB_LINEINTL           = 0x10,
    SYSTEM_PIXEL_FORMAT_RGB_HWC                = 0x11,
    SYSTEM_PIXEL_FORMAT_RGB_CHW                = 0x12,

    /* YUV */
    SYSTEM_PIXEL_FORMAT_YCBCR_420_SP           = 0x20, //-> NV12
    SYSTEM_PIXEL_FORMAT_YCRCB_420_SP           = 0x21, //-> NV21

    SYSTEM_PIXEL_FORMAT_NV12                   = SYSTEM_PIXEL_FORMAT_YCBCR_420_SP, /* YUV420P */
    SYSTEM_PIXEL_FORMAT_NV21                   = SYSTEM_PIXEL_FORMAT_YCRCB_420_SP, /* YUV420P */

    SYSTEM_PIXEL_FORMAT_YCBCR_420_P            = 0x22, //->YV12,I420
    SYSTEM_PIXEL_FORMAT_YV12                   = SYSTEM_PIXEL_FORMAT_YCBCR_420_P, /* YUV420P */

    SYSTEM_PIXEL_FORMAT_YCBCR_422_I            = 0x23,
    SYSTEM_PIXEL_FORMAT_YUYV                   = SYSTEM_PIXEL_FORMAT_YCBCR_422_I, /* YUV422I */

    SYSTEM_PIXEL_FORMAT_YCBCR_422_SP           = 0x24,

    /* RAW formats */
    SYSTEM_PIXEL_FORMAT_RAW8                   = 0x30,
    SYSTEM_PIXEL_FORMAT_RAW10                  = 0x31,
    SYSTEM_PIXEL_FORMAT_RAW12                  = 0x32,
    SYSTEM_PIXEL_FORMAT_RAW16                  = 0x33,

    /* compressed formats */
    SYSTEM_PIXEL_FORMAT_BLOB                   = 0x40,

    /* legacy / extended formats */
    SYSTEM_PIXEL_FORMAT_FULLPLANE_YV12         = 0x05, /* YUV420P */
    SYSTEM_PIXEL_FORMAT_SEMIPLANE_NV12         = 0x14,
    SYSTEM_PIXEL_FORMAT_SEMIPLANE_NV21         = 0x15, /* YUV420SP */
    SYSTEM_PIXEL_FORMAT_ARGB32                 = 0x20,
    SYSTEM_PIXEL_FORMAT_ABGR32                 = 0x21,
    SYSTEM_PIXEL_FORMAT_BGRA32                 = 0x22,
    SYSTEM_PIXEL_FORMAT_RGBA32                 = 0x23,
    SYSTEM_PIXEL_FORMAT_RGB24                  = 0x24,
    SYSTEM_PIXEL_FORMAT_BGR24                  = 0x25,
    SYSTEM_PIXEL_FORMAT_RGB565                 = 0x26,
    SYSTEM_PIXEL_FORMAT_BGR565                 = 0x27,

} system_pixel_format_t;

/* Backward compatibility: provide type alias */
typedef system_pixel_format_t pixel_format_t;


#endif  /* SYSTEM_CORE_SYSTEM_PIXEL_FORMAT_H */

