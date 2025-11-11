
/************************************************************************************************************************
 * File Name: oled.c
 *
 *  Created on: 07/08/22
 *  Author: Rani Deimaphi Wanswett
 ************************************************************************************************************************/

#include "common_utils.h"
#include "oled_fp.h"
#include "fonts_fp.h"
#include "AppDrivers/i2c_fp.h"


uint8_t oled_buffer[(OLED_WIDTH * OLED_HEIGHT)/8];

//extern  FontDef_t   Font_7x10;

typedef struct
{
    uint16_t    CurrentX;
    uint16_t    CurrentY;
    uint8_t     Inverted;
    uint8_t     Initialized;
}   oled_t;
static  oled_t  OLED;




/*************************************************************************************************************************
 * File Name:   OLED_Initialize
 * Description: This function will initialize OLED display
 *
 *************************************************************************************************************************/
void    OLED_Initialize()
{
#ifdef ENABLE_OLED_DISPLAY
    R_BSP_SoftwareDelay(200U, BSP_DELAY_UNITS_MILLISECONDS);

    OLED_Write_Command(0x00, 0xAE);
    OLED_Write_Command(0x00, 0x20);             //---Set memory addressing mode
    OLED_Write_Command(0x00, 0x10);             //---00:Horizontal addressing mode; 01:Vertical addressing mode; 10:Page addressing mode (RESET); 11:NA
    OLED_Write_Command(0x00, 0xB0);             //---Set page start address for page addressing mode 0-7
    OLED_Write_Command(0x00, 0xC8);             //---Set COM output scan direction
    OLED_Write_Command(0x00, 0x00);             // ---Set low column address
    OLED_Write_Command(0x00, 0x10);             // ---Set high column address
    OLED_Write_Command(0x00, 0x40);             //--- Set start line address
    OLED_Write_Command(0x00, 0x81);             // ---Set contrast control register
    OLED_Write_Command(0x00, 0xFF);
    OLED_Write_Command(0x00, 0xA1);             //--- Set segment re-map 0 to 127
    OLED_Write_Command(0x00, 0xA6);             //--- set normal display
    OLED_Write_Command(0x00, 0xA8);             //--- Set multiplex ratio (1 to 64)
    OLED_Write_Command(0x00, 0x3F);
    OLED_Write_Command(0x00, 0xA4);             //---0xA4: Output follow RAM content; 0xA5: Output ignore RAM content
    OLED_Write_Command(0x00, 0xD3);             //--- Set display offset
    OLED_Write_Command(0x00, 0x00);             //--- Not offset
    OLED_Write_Command(0x00, 0xD5);             //--- set display clock divide ratio/oscillator frequency
    OLED_Write_Command(0x00, 0xF0);             //--- set divide ratio
    OLED_Write_Command(0x00, 0xD9);             //---set pre-charge period
    OLED_Write_Command(0x00, 0x22);             //
    OLED_Write_Command(0x00, 0xDA);             //--- set COM pins hardware configuration
    OLED_Write_Command(0x00, 0x12);
    OLED_Write_Command(0x00, 0xDB);             //---set VCOMH
    OLED_Write_Command(0x00, 0x20);             //---0x20:0.77xVcc
    OLED_Write_Command(0x00, 0x8D);             //---set DC-DC enable
    OLED_Write_Command(0x00, 0x14);
    OLED_Write_Command(0x00, 0xAF);             //---turn ON SDD1306 panel
    OLED_Write_Command(0x00, 0x2E);
    memset(oled_buffer, 0x00, sizeof(oled_buffer));
    OLED.CurrentX = 0;
    OLED.CurrentY = 0;
    OLED.Initialized = 1;
#endif
}


/*************************************************************************************************************************
 * File Name:   OLED_SetCurser
 * Description: This function will set curser on OLED display
 *
 *************************************************************************************************************************/
void    OLED_SetCurser(uint16_t x, uint16_t y)
{
#ifdef ENABLE_OLED_DISPLAY
    OLED.CurrentX = x;
    OLED.CurrentY = y;
#endif
}



/*************************************************************************************************************************
 * File Name:   OLED_UpdateScreen
 * Description: This function will update OLED screen
 *
 *************************************************************************************************************************/

void    OLED_UpdateScreen()
{
#ifdef ENABLE_OLED_DISPLAY
    for(uint8_t m = 0; m < 8; m++)
    {
        OLED_Write_Command(0x00, (uint8_t)(0xB0 + m));
        OLED_Write_Command(0x00, 0x00);
        OLED_Write_Command(0x00, 0x10);
        OLED_WriteMulti(0x40, &oled_buffer[OLED_WIDTH * m], OLED_WIDTH);
    }
#endif
}





/*************************************************************************************************************************
 * File Name:   OLED_Puts
 * Description: This function will display a string
 *
 *************************************************************************************************************************/

char    OLED_Puts(char* str, FontDef_t* Font, OLED_COLOR_t color)
{
#ifdef ENABLE_OLED_DISPLAY
    while(*str)
    {
        if(OLED_Putc(*str, Font, color) != *str)    return  *str;
        str++;
    }
#endif
    return *str;
}



/*************************************************************************************************************************
 * File Name:   OLED_Putc
 * Description: This function will display a character
 *
 *************************************************************************************************************************/

char    OLED_Putc(char ch, FontDef_t* Font, OLED_COLOR_t color)
{
#ifdef ENABLE_OLED_DISPLAY
    uint32_t    b, i, j;

    if(OLED_WIDTH <= (OLED.CurrentX + Font->FontWidth) || OLED_HEIGHT <= (OLED.CurrentY + Font->FontHeight))    return 0;

    for(i = 0; i < Font->FontHeight; i++)
    {
        b = (uint32_t)(Font->data[(ch - 32) * Font->FontHeight + (uint8_t)i]);
        for(j = 0; j < Font->FontWidth; j++)
            if((b << j) & 0x8000)   OLED_DrawPixel((uint16_t)(OLED.CurrentX + j), (uint16_t)(OLED.CurrentY + i), color);
            else                    OLED_DrawPixel((uint16_t)(OLED.CurrentX + j), (uint16_t)(OLED.CurrentY + i), !color);
    }
    OLED.CurrentX = (uint16_t)(OLED.CurrentX + (uint8_t)Font->FontWidth);
#endif
    return ch;
}


/*************************************************************************************************************************
 * File Name:   OLED_DrawPixel
 * Description: This function will define pixel in buffer
 *
 *************************************************************************************************************************/
void    OLED_DrawPixel(uint16_t x, uint16_t y, OLED_COLOR_t color)
{
#ifdef ENABLE_OLED_DISPLAY
    if(x >= OLED_WIDTH || y >= OLED_HEIGHT) return;

    if(OLED.Inverted)   color = (OLED_COLOR_t)!color;

    if(color == 1)  oled_buffer[x + (y / 8) * OLED_WIDTH] |= (uint8_t)(1 << (y % 8));
    else            oled_buffer[x + (y / 8) * OLED_WIDTH] &= (uint8_t)(~(1 << (y % 8)));
#endif
}


































