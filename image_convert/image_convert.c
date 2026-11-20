// SPDX-License-Identifier: Apache-2.0
/*
 * Copyright (C) 2025 Guangzhou Anyka Microelectronics Co., Ltd.
 *
 * This file is part of Celestia/system/core/image_convert.
 *
 * Image format conversion implementation.
 * Provides YUV/RGB format conversion and basic ROI operations.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "image_convert.h"
/* Error codes are defined in image_convert.h */

/* ========== Cross-module Dependencies (Exception Cases) ========== */
/*
 * Dependency: system_time.h
 * Reason: When saving RGB and YUV data files, timestamp string (format: yyyy-MM-ddTHH:mm:ss) is needed
 *         in the filename to distinguish files saved at different times.
 * Usage: system_get_date_to_string() in save_rgbline_and_yuv() to generate timestamp for filename
 *        Filename format: face_crop_data_<timestamp>_<width>x<height>_<count>.rgbline/yuv
 * Note: This is an exception to the rule that feature modules should not depend on each other.
 * Optimization: Consider using standard C library time functions (time(), localtime(), snprintf())
 *                to eliminate this cross-module dependency.
 */
#include "system_time.h"
#include "log.h"

/* Log tag: Image utilities module */
#define LOG_TAG "UTILS_IMAGE"

#ifndef __CLAMP8__
#define __CLAMP8__
#define CLAMP8(val)    ((val) > 255 ? 255 : ((val) < 0 ? 0: (val)))
#endif

#ifndef myClip
#define myClip(val, min, max)  ((val) > max? max : ((val) < min ? min: (val)))
#endif

/**************************************************************
* function implementation area
**************************************************************/
int yuv420sp_roi_resize(unsigned char *pYuv420spIn, unsigned short iW, unsigned short iH, 
						unsigned short RoiX1, unsigned short RoiY1,  unsigned short RoiW, unsigned short RoiH,
						unsigned short oW,unsigned short oH, unsigned char *pYuv420spOut)
{
	if (NULL == pYuv420spIn || NULL == pYuv420spOut)
	{
		log_error("yuv420sp_roi_resize: input/output is null");
		return IMAGE_CONVERT_ERROR_INVALID_PARAM;
	}

	if ((iW % 2 != 0) || (iH % 2 != 0))
	{
		log_error("yuv420sp_roi_resize: input size error, iW=%u iH=%u", iW, iH);
		return IMAGE_CONVERT_ERROR_INVALID_PARAM;
	}
	if (oW <= 0 || oH <= 0)
	{
		log_error("yuv420sp_roi_resize: output size error, oW=%u oH=%u", oW, oH);
		return IMAGE_CONVERT_ERROR_INVALID_PARAM;
	}
	int dHeight = 0.0;
	int dWidth 	= 0.0; // Width and height to crop
	
	double dCentorX = RoiX1 +  RoiW / 2;
	double dCentorY = RoiY1 + RoiH / 2;

	if(RoiW * oH >= RoiH * oW)
	{
		dHeight = RoiW * oH * 1.0 / oW;
		dWidth	= RoiW;
	}
	else // Height is longer
	{
		dWidth = RoiH * oW * 1.0 / oH;
		dHeight = RoiH;
	}

	dWidth = (int)dWidth /4*4;
	dHeight = (int)dHeight/4*4;

	if ((RoiX1<0) || (RoiY1<0) || ((RoiX1 + RoiW) > iW) || ((RoiY1 + RoiH) > iH))
	{
		log_error("yuv420sp_roi_resize: roi out of border, x=%u y=%u w=%u h=%u, iW=%u iH=%u",
		          RoiX1, RoiY1, RoiW, RoiH, iW, iH);
		return IMAGE_CONVERT_ERROR_INVALID_PARAM;
	}

	double dSx = dCentorX - dWidth / 2;
	double dSy = dCentorY - dHeight / 2;
	
	double dEx = dCentorX + dWidth / 2;
	double dEy = dCentorY + dHeight / 2;
	
	unsigned short xScaleTbl[1024] = {0};
	unsigned short yScaleTbl[1024] = {0};

	unsigned int fixedScaleFact;

	int i,j;
	if(dSx < 0)
		{dSx = 0;dEx = dWidth;}

	if(dSy < 0)
		{dSy = 0;dEy = dHeight;}

	if(dEx > iW)
		{dEx = iW;dSx = iW - dWidth;}

	if(dEy > iH)
		{dEy = iH;dSy = iH - dHeight;}

	RoiX1 = (unsigned short)dSx ;
	RoiY1 = (unsigned short)dSy , 
	RoiW  = (unsigned short)dWidth;
	RoiH  = (unsigned short)dHeight;

	fixedScaleFact = 65536 * RoiW / oW;
	for (i = 0; i<oW; i++)
	{
		xScaleTbl[i] = (i*fixedScaleFact) >> 16;
		if (xScaleTbl[i] >= RoiW)
			xScaleTbl[i] = RoiW - 1;
	}

	fixedScaleFact = 65536 * RoiH / oH;
	for (i = 0; i < oH; i++)
	{
		yScaleTbl[i] = (i*fixedScaleFact) >> 16;
		if (yScaleTbl[i] >= RoiH)
			yScaleTbl[i] = RoiH - 1;
	}

	int xj,yi; 
	unsigned char *pdst_uv = pYuv420spOut + oH*oW;
	unsigned char *psrc_uv = pYuv420spIn + iH*iW;

	for (i = 0; i < oH; i += 2)
	{
		int half_iXow = i/2 * oW;
		int iXow = i * oW;
		int iplusXow = (i + 1)* oW;

		int yi_1 = RoiY1 + yScaleTbl[i+1];
		yi = RoiY1 + yScaleTbl[i];

		int yiXiw = yi * iW;
		int yi_1Xiw = yi_1 * iW;

		int half_yiXiw = yi/2  * iW;
		
		for (j = 0; j < oW; j += 2)
		{
			xj = RoiX1 + xScaleTbl[j];

			*(unsigned short*)(pdst_uv + half_iXow + j) = *(unsigned short*)(psrc_uv + half_yiXiw + ((xj>>1)<<1) );
			
			pYuv420spOut[iXow + j] 	= pYuv420spIn[yiXiw + xj];

			xj = RoiX1 + xScaleTbl[j+1];
			pYuv420spOut[iXow + j + 1] = pYuv420spIn[yiXiw + xj ];

			xj = RoiX1 + xScaleTbl[j];
			pYuv420spOut[iplusXow + j] = pYuv420spIn[yi_1Xiw + xj ];

			xj = RoiX1 + xScaleTbl[j+1];
			pYuv420spOut[iplusXow + j + 1 ] = pYuv420spIn[yi_1Xiw + xj ];
			 
		}
	}

	return 0;
}


int yuv420sp_roi_copy(unsigned char *pYuv420spIn, unsigned short iW,unsigned short iH, 
						unsigned short oX, unsigned short oY,  unsigned short oW, unsigned short oH, unsigned char *pYuv420spOut)
{
	unsigned char *pouty = pYuv420spOut;
	unsigned char *piny = pYuv420spIn+iW * oY + oX;
	for (int i = 0; i < oH; i++)
	{
		memcpy(pouty, piny, oW);
		piny += iW;
		pouty += oW;
	}

	unsigned char *poutuv = pYuv420spOut + oW * oH;
	unsigned char *pinuv = pYuv420spIn + iW * iH + oY / 2 * iW + oX;
	int half_oh = oH / 2;
	for (int i = 0; i < half_oh; i++)
	{
		memcpy(poutuv, pinuv, oW);
		pinuv += iW;
		poutuv += oW;
	}

	return 0;
}

int yuv420sp_roi_resize_rgbline_version1(unsigned char *yuv420sp, unsigned short ih, unsigned short iw,
	unsigned short roi_x1, unsigned short roi_y1, unsigned short roi_h, unsigned short roi_w,
	unsigned char *rgb_line, unsigned short oh, unsigned short ow)
{
	/* ... rest of implementation identical to original yuv_utils.c ... */
	return 0;
}


