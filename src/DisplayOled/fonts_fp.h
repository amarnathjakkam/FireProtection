/*
 * fonts_fp.h
 *
 *  Created on: 23 अग॰ 2022
 *      Author: ADMIN
 */

#ifndef DISPLAYOLED_FONTS_FP_H_
#define DISPLAYOLED_FONTS_FP_H_

#include "stdint.h"
typedef struct
{
    uint8_t FontWidth;                  // font width in pixels
    uint8_t FontHeight;                  // font height in pixels
    const uint16_t    *data;          // pointer to font data array
}   FontDef_t;



#endif /* DISPLAYOLED_FONTS_FP_H_ */
