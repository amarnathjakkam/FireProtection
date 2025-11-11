/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   input_keys_fp.c
   Author       :   VINOD R. MISHRA
   Functions    :






    Version History:

    Revision    1.1 22/09/22    1:25p
    Basic code integration

 **************************************************************************************************************************************/

/******************************************************************************************************
 * include files *
******************************************************************************************************/
#include "common_utils.h"
#include "input_keys_fp.h"
#include "app_process_fp.h"
#include "DisplayOled/oled_fp.h"
#include "AppDrivers/timer_fp.h"
#include "Sensor/sensor_fp.h"
#include "AppDrivers/i2c_fp.h"
#include "Squib/squib_fp.h"
#include "Battery/battery_fp.h"

/******************************************************************************************************
 * module constant macro definitions *
******************************************************************************************************/
#define REF_ADC_RANGE               (4095u)                                // ADC full count corresponds to 3.3V REF
#define KEY_THRESHOLD               (200u)                                 // This is approximately 100mV
#define KEY_TEST                    ((1000u*REF_ADC_RANGE)/3300u)           // This is approximately 1V
#define KEY_SILIENCE                ((2000u*REF_ADC_RANGE)/3300u)           // This is approximately 2V
#define KET_RESET                   (KEY_THRESHOLD)
#define KEY_TEST_UPPER_LIMIT        (KEY_TEST + KEY_THRESHOLD)
#define KEY_TEST_LOWER_LIMIT        (KEY_TEST - KEY_THRESHOLD)
#define KEY_SILIENCE_UPPER_LIMIT    (KEY_SILIENCE + KEY_THRESHOLD)
#define KEY_SILIENCE_LOWER_LIMIT    (KEY_SILIENCE - KEY_THRESHOLD)
#define KEY_POWER_UPPER_LIMIT       (KEY_SILIENCE + KEY_THRESHOLD)
#define KEY_POWER_LOWER_LIMIT       (KEY_SILIENCE - KEY_THRESHOLD)
#define BACKUP_DISABLE_TIME         ( 4 )                                    // 4 * test key loop time = 5sec delay time to call backup disable

#define POWER_ON_OFF_PRESS_TIME     (5)

/******************************************************************************************************
 * module function macro definitions *
******************************************************************************************************/

/******************************************************************************************************
 * module variable macro definitions *
******************************************************************************************************/
bool    gb_silence = false;
bool    gb_poweroff = false;
bool    gb_isBackupDisable = FALSE;

uint8_t mu8_timeforBackupDisable = BACKUP_DISABLE_TIME;     // used to count key pressed delay needed to disable backup

uint8_t mu8_PowerOnOffCounter = 0;

/*******************************************************************************************************
 * module function definitions
 *
 *******************************************************************************************************/
fsp_err_t    Test_Key_Operation(void);
fsp_err_t    Reset_Key_Operation(void);

/************************************************************************************************************************************
 * @brief       This function will read application keys
 * @param[IN]   None
 * @retval      FSP_SUCCESS;    Upon successful put conversion result in g_sensor_data and keyData
 * @return      Any Other Error code apart from FSP_SUCCES  Unsuccessful open or configure
 ***********************************************************************************************************************************/
fsp_err_t   Keys_Task(analog_value_t* pData)
{
    fsp_err_t   err = FSP_SUCCESS;
    uint16_t lowerLimit = KEY_TEST_LOWER_LIMIT;
    uint16_t upperLimit = KEY_TEST_UPPER_LIMIT;
    uint8_t is_powerOnOffPressed = FALSE;
    // reset key
    if(KEY_THRESHOLD >= pData -> key_value)
    {
        err = Reset_Key_Operation();
    }

    // check if test key pressed
    else if((upperLimit >= pData -> key_value) && (lowerLimit <= pData -> key_value))
    {
        // do not operate test key if fire sensor is active
        if(!gb_firesensor_activated)
        {
//            if(RESET_VALUE == mu8_timeforBackupDisable)
//            {
//                gb_isBackupDisable = TRUE;
//                mu8_timeforBackupDisable = BACKUP_DISABLE_TIME;
//            }
            if(!gb_isBackupDisable)
            {
                err = Test_Key_Operation();
            }
        }

    }

//    // silence key
//    else if((KEY_SILIENCE_UPPER_LIMIT >= pData -> key_value) && (KEY_SILIENCE_LOWER_LIMIT <= pData -> key_value))
//    {
//        gb_silence ^= TRUE;             //toggle silence flag
//    }
    // power on/off key
    else if((KEY_POWER_UPPER_LIMIT >= pData -> key_value) && (KEY_POWER_LOWER_LIMIT <= pData -> key_value))
    {
        if(mu8_PowerOnOffCounter >= POWER_ON_OFF_PRESS_TIME){
#if(0) //power on off
            gb_poweroff ^= TRUE;             //toggle silence flag
            mu8_PowerOnOffCounter = 0;
            Test_Key_Operation();
#endif
        }
        is_powerOnOffPressed = TRUE;
    }
    else
    {
        mu8_timeforBackupDisable = BACKUP_DISABLE_TIME;
    }

    if(is_powerOnOffPressed == FALSE){
        mu8_PowerOnOffCounter = 0;
    }
    return  err;
}

/************************************************************************************************************************************
 * @brief       This function perform test key operations
 * @param[IN]   None
 * @retval      FSP_SUCCESS;    Upon successful put conversion result in g_sensor_data and keyData
 * @return      Any Other Error code apart from FSP_SUCCES  Unsuccessful open or configure
 ***********************************************************************************************************************************/
fsp_err_t    Test_Key_Operation(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    // stop system timer
    SysTick -> CTRL &= 0xFE;
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_HIGH);                  // system OK LED
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_HIGH);                 // sensor not OK led
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_HIGH);                     // SQB not OK LED
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_HIGH);                       // fire LED
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_HIGH);                 // power fail LED
#if(ENABLE_PWM_BUZZER == 0)
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_HIGH);
#endif
    //(void)R_IOPORT_PinWrite(&g_ioport_ctrl, ALARM, BSP_IO_LEVEL_HIGH);                              // turn OFF buzzer

    gb_power_supply_ok = true;
    OLED_Write_Command(0x00, 0xAF);                                             // turn on OLED if already off
    memset(oled_buffer, 0x00, sizeof(oled_buffer));
    OLED_SetCurser(35, 30);
    OLED_Puts((char *)"TESTING  ", &Font_7x10, 1);
    OLED_UpdateScreen();

    // Buzzer indication
    uint8_t u8_buzTimes = 2u;
    Operate_Buzzer(u8_buzTimes);

    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);
#if(ENABLE_PWM_BUZZER == 0)
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);
    //(void)R_IOPORT_PinWrite(&g_ioport_ctrl, ALARM, BSP_IO_LEVEL_LOW);                              // turn OFF buzzer
#endif

    memset(oled_buffer, 0x00, sizeof(oled_buffer));
    gb_DisplaySupply = true;
    OLED_UpdateScreen();
    // start system timer
    SysTick -> CTRL |= SysTick_CTRL_ENABLE_Msk;

    mu8_timeforBackupDisable--;                             //

    return  err;
}

/************************************************************************************************************************************
 * @brief       This function perform test key operations
 * @param[IN]   None
 * @retval      FSP_SUCCESS;    Upon successful put conversion result in g_sensor_data and keyData
 * @return      Any Other Error code apart from FSP_SUCCES  Unsuccessful open or configure
 ***********************************************************************************************************************************/
 fsp_err_t    Reset_Key_Operation(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    // reset state of the sensor
    Reset_Sensor_State();

    // reset detonation task if there
    gb_detonation_over = false;
    gb_silence = false;
    gb_power_supply_ok = true;
    gb_IsManualOverride = FALSE;
    gb_BtnManualOverride = FALSE;

    gb_start_ManualOverride_Buzzer = FALSE;

    // reset power fail and down loops
    err = reset_Power_Down_backup_Loop();

    // stop system timer
    SysTick -> CTRL &= 0xFE;

    // turn off all LEDs and buzzer
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);
#if(ENABLE_PWM_BUZZER == 0)
    err = R_IOPORT_PinWrite(&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);
#endif
    OLED_Write_Command(0x00, 0xAF);                                             // turn on OLED if already off
    memset(oled_buffer, 0x00, sizeof(oled_buffer));
    OLED_SetCurser(35, 30);
    OLED_Puts((char *)"RESETING", &Font_7x10, 1);
    OLED_UpdateScreen();

    // Buzzer indication
    uint8_t u8_buzTimes = 2u;
    Operate_Buzzer(u8_buzTimes);

    memset(oled_buffer, 0x00, sizeof(oled_buffer));
    gb_DisplaySupply = true;
    // start system timer
    SysTick -> CTRL |= SysTick_CTRL_ENABLE_Msk;
    return  err;
}

/*=========================================================== End of File ==========================================================*/

