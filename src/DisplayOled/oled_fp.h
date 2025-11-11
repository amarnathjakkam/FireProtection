/*
 * oled_fp.h
 *
 *  Created on: 23 अग॰ 2022
 *      Author: ADMIN
 */

#ifndef DISPLAYOLED_OLED_FP_H_
#define DISPLAYOLED_OLED_FP_H_

#include "common_utils.h"
#include "fonts_fp.h"

#define OLED_WIDTH  132
#define OLED_HEIGHT 64



typedef enum
{
    COLOR_BLACK = 0,
    COLOR_WHITE
}   OLED_COLOR_t;


void    OLED_Initialize();
void    OLED_SetCurser(uint16_t x, uint16_t y);
void    OLED_DrawPixel(uint16_t x, uint16_t y, OLED_COLOR_t color);
char    OLED_Putc(char ch, FontDef_t* Font, OLED_COLOR_t color);
char    OLED_Puts(char* str, FontDef_t* Font, OLED_COLOR_t color);
void    OLED_UpdateScreen();


#endif /* DISPLAYOLED_OLED_FP_H_ */
