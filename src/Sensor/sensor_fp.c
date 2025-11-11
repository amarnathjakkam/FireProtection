/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   sensor_fp.c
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
#include "sensor_fp.h"
#include "AppDrivers/adc_fp.h"
#include "AppDrivers/timer_fp.h"
#include "UserApp/app_process_fp.h"
#include "DisplayOled/oled_fp.h"
#include "Squib/squib_fp.h"

/*********************************************************************************************************************************
*   module constant macro definitions
*
***********************************************************************************************************************************/
#define REF_ADC_RANGE                           (4095u)
#define SENSOR_THRESHOLD                        ((400u*REF_ADC_RANGE)/3300u)                                       // This is ~400mV
#define SENSOR_OK_LIMIT                         ((1650u*REF_ADC_RANGE)/3300u)                       // This is approximately 1.65V
#define SENSOR_OK_LOWER_LIMIT                   (SENSOR_OK_LIMIT - SENSOR_THRESHOLD)
#define SENSOR_OK_UPPER_LIMIT                   (SENSOR_OK_LIMIT + SENSOR_THRESHOLD)
#define SENSOR_ASSERT_LIMIT                     ((100u*REF_ADC_RANGE)/3300u)                         // This is approximately ~100mV
#define SENSOR_NOT_CONNECTED_LIMIT              (REF_ADC_RANGE)                                    // This is not used



/*********************************************************************************************************************************
*   module function macro definitions
*
***********************************************************************************************************************************/

/*********************************************************************************************************************************
*   module typedef definitions
*
***********************************************************************************************************************************/
typedef enum
{
    FIRE_SENSOR_OK = 0,
    FIRE_SENSOR_NOT_CONNECTED,
    FIRE_SENSOR_ASSERTED
}   sensor_task_t;

/*********************************************************************************************************************************
*   module variable definitions
*
***********************************************************************************************************************************/
bool    gb_sensor_ok = true;


/*********************************************************************************************************************************
*   module function definitions
*
***********************************************************************************************************************************/


/************************************************************************************************************************************
 * @brief       This function will perform sensor task
 *
 * @param[IN]   None
 * @retval      FSP_SUCCESS
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t    sensor_task(analog_value_t *pData)
{
    fsp_err_t   err = FSP_SUCCESS;
    sensor_task_t  currentTask;
    uint16_t    readInput;

    readInput = pData->sensor_value;

    /* Allocate task based on sensor inputs */
    currentTask = FIRE_SENSOR_NOT_CONNECTED;

    /* Check if fire sensor is correctly connected in the system */
    if((SENSOR_OK_UPPER_LIMIT >= readInput) && (SENSOR_OK_LOWER_LIMIT <= readInput))
    {
        currentTask = FIRE_SENSOR_OK;
    }

    /* Check if fire sensor is activated or SQB asserted */
    if(SENSOR_ASSERT_LIMIT >= readInput)
    {
        currentTask = FIRE_SENSOR_ASSERTED;
    }

    /* Branch to selected fire sensor task */
    switch(currentTask)
    {
        case FIRE_SENSOR_OK:
        {

            // Indicate sensor status
            gb_sensor_ok = true;
            //gb_silence = FALSE;
            err = R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);

            // display on screen
            OLED_SetCurser(5, 20);
            OLED_Puts((char *)"    SENSOR OK       ", &Font_7x10, 1);

            // reset sensor state if activated due to noise
            Reset_Sensor_State();

            break;
        }

        case FIRE_SENSOR_NOT_CONNECTED:
        {

            /* Indicate sensor status */
            gb_sensor_ok = false;

            //display on screen
            OLED_SetCurser(5, 20);
            if(gb_displayToggle)
            {
                OLED_Puts((char *)"    SENSOR OPEN     ", &Font_7x10, 1);
            }
            else
            {
                OLED_Puts((char *)"                    ", &Font_7x10, 1);
            }

            // reset sensor state if activated due to noise
            Reset_Sensor_State();
            break;
        }

        case FIRE_SENSOR_ASSERTED:
        {

            //* Indicate sensor OK
            gb_sensor_ok = true;
            err = R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);

            // indicate fire sensor active
            gb_firesensor_activated = TRUE;
            gb_IsManualOverride = FALSE;            // Deactivate if manual override function is currently active
            break;
        }
        default:    break;
    }

    return err;
}






/*=============================================== End of File ======================================================*/
