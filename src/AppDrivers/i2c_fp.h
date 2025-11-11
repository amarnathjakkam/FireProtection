/*
 * i2c_fp.h
 *
 *  Created on: 23 अग॰ 2022
 *      Author: ADMIN
 */

#ifndef APPDRIVERS_I2C_FP_H_
#define APPDRIVERS_I2C_FP_H_


//#define ENABLE_OLED_DISPLAY


#define I2C_TRANSACTION_BUSY_DELAY  10

fsp_err_t   open_i2c_module(void);
void    OLED_Write_Command(uint8_t reg, uint8_t data);
void    OLED_WriteMulti(uint8_t reg, uint8_t* data, uint8_t count);

#endif /* APPDRIVERS_I2C_FP_H_ */
