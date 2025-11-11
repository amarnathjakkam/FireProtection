/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   squib_fp.c
   Author       :   VINOD R. MISHRA
   Functions    :






    Version History:

    Revision    1.1 22/09/22    1:25p
    Basic code integration

 **************************************************************************************************************************************/
/*********************************************************************************************************************************
*   module include files
*
***********************************************************************************************************************************/
#include "common_utils.h"
#include "squib_fp.h"
#include "DisplayOled/oled_fp.h"
#include "AppDrivers/timer_fp.h"
/*********************************************************************************************************************************
*   module constant macro definitions
*
***********************************************************************************************************************************/
#define REF_ADC_RANGE               (4095u)                              // Full scale ADC count
#define REF_MILIAMPERE              (16500u)
#define SQB_OK_LIMIT                ((200u*REF_ADC_RANGE)/3300u)                               // This is approximately ~200mV
#define SQB_CURRENT_HIGH_LIMIT      ((2000u*REF_ADC_RANGE)/3300u)         // The maximum voltage drop across detonator when current flowing appx. 2.0V
#define SQB_CURRENT_LOW_LIMIT       ((500u*REF_ADC_RANGE)/3300u)          // The minimum voltage drop across detonator when current flowing appx. 500mV


/*********************************************************************************************************************************
*   module function macro definitions
*
***********************************************************************************************************************************/

/*********************************************************************************************************************************
*   module typedef definitions
*
***********************************************************************************************************************************/

/*********************************************************************************************************************************
*   module variable definitions
*
***********************************************************************************************************************************/
uint8_t    gb_BatteryReadinDisable = FALSE;
bool    gb_sqb_ok = TRUE;
bool    gb_test_Buzzer = FALSE;
bool    gb_IsManualOverride = FALSE;
bool    gb_BtnManualOverride = FALSE;
bool    gb_Start_ManualOverride_Tick = FALSE;           // Used to reset 10s time-base
bool    gb_start_ManualOverride_Buzzer = FALSE;         // Used to indicate buzzer when manual override
/*********************************************************************************************************************************
*   module function definitions
*
***********************************************************************************************************************************/






/************************************************************************************************************************************
 * @brief       This function will check and display inputs.
 *
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t   squib_task(analog_value_t* pPara)
{
    fsp_err_t   err = FSP_SUCCESS;

    // check if SQB circuit is OK under normal condition
    if(SQB_OK_LIMIT >= pPara -> squib)
    {
        // indicate SQB OK
        gb_sqb_ok = TRUE;
        err = R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);                   // turn OFF SQB NOK LED
        OLED_SetCurser(5, 35);
        OLED_Puts((char *)"    SQB OK          ", &Font_7x10, 1);
    }
    else
    {
        // indicate SQB not OK
        gb_sqb_ok = FALSE;
        OLED_SetCurser(5, 35);
        if(gb_displayToggle)
        {
            OLED_Puts((char *)"    SQB OPEN        ", &Font_7x10, 1);
        }
        else
        {
            OLED_Puts((char *)"                    ", &Font_7x10, 1);
        }
    }
    return  err;
}

/***************************************************************************************************************************************
    Routine:            SQB_check_Manual_Override_atSqb
    Description:        This routine check if any manual override on Sqb.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
****************************************************************************************************************************************/
fsp_err_t   SQB_check_Manual_Override_atSqb(analog_value_t* pu16_Adc_Parameter)
{
    fsp_err_t    err = FSP_SUCCESS;

//    if((SQB_CURRENT_HIGH_LIMIT >= pu16_Adc_Parameter ->squib) && (SQB_CURRENT_LOW_LIMIT <= pu16_Adc_Parameter ->squib))

    static uint8_t numberOfAttempts = 0;
    volatile bsp_io_level_t pin_level = BSP_IO_LEVEL_LOW;

    (void)R_IOPORT_PinRead(&g_ioport_ctrl, MANUAL_OVERRIDE_IP, &pin_level);
    if(gb_power_supply_ok && (pin_level == BSP_IO_LEVEL_LOW))
    {
        if(numberOfAttempts >= 2){
            gb_BtnManualOverride = TRUE;
            gb_start_ManualOverride_Buzzer = TRUE;
            // Indicate manual override
            gb_IsManualOverride = TRUE;
            gb_Start_ManualOverride_Tick = TRUE;                // Start tick for 10Ssec time
            gb_start_ManualOverride_Buzzer = TRUE;
        }else{
            ++numberOfAttempts;
        }
    }
    else
    {
        numberOfAttempts = 0;
        gb_start_ManualOverride_Buzzer = FALSE;
    }

    return   err;
}

/***************************************************************************************************************************************
    Routine:            SQB_act_Manual_Override_atSqb
    Description:        This routine will display override action and current on display if any manual override on Sqb.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
****************************************************************************************************************************************/
fsp_err_t   SQB_act_Manual_Override_atSqb(analog_value_t* pu16_Adc_Parameter)
{
    fsp_err_t    err = FSP_SUCCESS;
    char    au8_Display_Buffer[BUF_SIZE] = { INITIAL_VALUE };

    gb_sqb_ok = TRUE;                                              // Set SQB ok flag if reset due to sensing in squb task loop
    OLED_SetCurser(5, 35);
    if(gb_displayToggle)
    {
        OLED_Puts((char *)" MANUAL OVERRIDE    ", &Font_7x10, 1);
    }
    else
    {
        OLED_Puts((char *)"                    ", &Font_7x10, 1);
    }

    float fl_Sqb_Current = (((float)pu16_Adc_Parameter -> squib * REF_MILIAMPERE)/REF_ADC_RANGE)/1000U;
    sprintf(au8_Display_Buffer, " SQB Current %3.1fA ", fl_Sqb_Current);
    OLED_SetCurser(5, 50);
    OLED_Puts((char *)au8_Display_Buffer, &Font_7x10, 1);

    return   err;
}



/*========================================================== End of File ==============================================================*/

