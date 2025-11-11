/**********************************************************************************************************************************//**
 COPYRIGHT  ETIKALA RAJESH 2025

 PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
 TRADE SECRET RIGHTS, ARE RESERVED

 Project      :   Fire Protection Unit
 File         :   app_process_fp.c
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
#include "app_process_fp.h"
#include "AppDrivers/adc_fp.h"
#include "Sensor/sensor_fp.h"
#include "Battery/battery_fp.h"
#include "AppDrivers/timer_fp.h"
#include "Squib/squib_fp.h"
#include "input_keys_fp.h"

/*********************************************************************************************************************************
 *   module constant macro definitions
 *
 ***********************************************************************************************************************************/
//#define SENSOR_DEBOUNCE_TIME                    (5U)
#define SQB_ASSERT_TIME                         (5U)
#define HOOTER_SOLENIOD_OPERATE_TIME_SEC        (60u)                                // time till hooter will be on
#define REF_ADC_RANGE                           (4095u)
#define SQB_DETONATED_LIMIT                     ((2500u*REF_ADC_RANGE)/3300u)        // The maximum voltage drop across detonator before opening
#define VBAT_SQB_CLOSE_MAXLIMIT                 (1000u)
#define REF_MILIAMPERE                          (16500U)

/*********************************************************************************************************************************
 *   module function macro definitions
 *
 ***********************************************************************************************************************************/

/*********************************************************************************************************************************
 *   module enum data-type definitions
 *
 ***********************************************************************************************************************************/
typedef enum
{
    FIRE_SENSOR_WATCH = 0,
    FIRE_SENSOR_DEBOUNCE_ACTIVE,
    FIRE_SENSOR_SQB_ACTIVE,
    FIRE_SENSOR_SQB_WATCH,
    DETONATION_SUCCESS,
    DETONATION_FAILED,
    SQB_NOT_CLOSED,
    APP_IDEAL
} TE_APPLICATION_TASKS;

/*********************************************************************************************************************************
 *   module variable definitions
 *
 ***********************************************************************************************************************************/
bool mb_reset_state = true;
bool gb_fire = false;
bool gb_firesensor_activated = false;
bool gb_detonation_over = false;
bool gb_sqb_asserted = false;
bool gb_detinationActive = FALSE;

/*********************************************************************************************************************************
 *   module function definitions
 *
 ***********************************************************************************************************************************/
fsp_err_t Led_Test(void);
fsp_err_t Fire_Sensor_Activated(analog_value_t *pData);
static void deactivate_Output_Ports(void);
static void activate_Output_Ports(void);

/*********************************************************************************************************************************
 *   subroutines
 *
 ***********************************************************************************************************************************/

/************************************************************************************************************************************
 * @brief       This function will read application inputs.
 *
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/


analog_value_t scanValues =
{ 0U, 0U, 0U, 0U };
fsp_err_t Process_In_Out_App(void)
{
    fsp_err_t err = FSP_SUCCESS;
    //    analog_value_t  scanValues = {0U, 0U, 0U, 0U};

    // read application parameters
     err = adc_scan_start (&scanValues);

    if (gb_poweroff == false)
    {

        // Check if manual override is activated by user. This operation will not be performed during detonation.
        if (!gb_detinationActive && !gb_BtnManualOverride)
        {
            err = SQB_check_Manual_Override_atSqb (&scanValues);
        }

        // Battery voltage will be displayed only if detonation or manual override is not active, as
        // supply measurement circuit will not be active at these time
        if ((!gb_detinationActive) && (!gb_IsManualOverride))
        {
            err = BAT_MeasureBatteryEmf (&scanValues);
        }

        if (gb_power_supply_ok)
        {
            // perform sensor and SQUIB task when power supply is OK
            if (!gb_detinationActive && !gb_BtnManualOverride)
            {
                // check SQUIB circuit
                err = squib_task (&scanValues);

                // sensor task
                err = sensor_task (&scanValues);
            }

            // system status update
            if ((gb_sensor_ok) && (gb_sqb_ok) && (!gb_firesensor_activated) && (!gb_start_ManualOverride_Buzzer))
            {
                // indicate system healthy

                err = R_IOPORT_PinWrite (&g_ioport_ctrl, SYSTEM_OK_LED, (bsp_io_level_t) gb_HealthLedToggle);
#if(ENABLE_PWM_BUZZER == 0)
                (void) R_IOPORT_PinWrite (&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);    // turn OFF buzzer if already ON
#endif
                OLED_SetCurser (5, 5);
                OLED_Puts ((char*) "    SYSTEM OK       ", &Font_7x10, 1);
                gb_silence = FALSE;                                                         // reset silence flag if set
            }
            else
            {
                // indicate system fault
                err = R_IOPORT_PinWrite (&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
                OLED_SetCurser (5, 5);
                if (gb_silence)
                {
                    OLED_Puts ((char*) "     SILENCE        ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                    ", &Font_7x10, 1);
                }
            }

            // perform fire task if sensor activated and power supply is OK
            if (gb_BtnManualOverride || gb_firesensor_activated)
            {
                err = Fire_Sensor_Activated (&scanValues);
            }
        }else{

        }

        // Perform manual override operation is active
        if (gb_IsManualOverride)
        {
            err = SQB_act_Manual_Override_atSqb (&scanValues);
        }
    }
    // read application keys
    err = Keys_Task (&scanValues);

    //update display
    OLED_UpdateScreen ();

    return err;

}

/************************************************************************************************************************************
 * @brief       This function will be called when fire sensor is activated. The function will monitor activated sensor for
 *              predefined amount of time and than assert SQB signal for specified amount of time.
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t Fire_Sensor_Activated(analog_value_t *pData)
{
    fsp_err_t err = FSP_SUCCESS;

    char displayBuffer[BUF_SIZE] =
    { INITIAL_VALUE };
    static TE_APPLICATION_TASKS nextTask = FIRE_SENSOR_DEBOUNCE_ACTIVE;

    //* If state was terminated due to noise, reset its state again
    if (mb_reset_state)
    {
        nextTask = FIRE_SENSOR_DEBOUNCE_ACTIVE;
        mb_reset_state = false;
    }

    if(gb_firesensor_activated){
        gb_BtnManualOverride = FALSE;
        gb_start_ManualOverride_Buzzer = FALSE;
    }
    if(gb_BtnManualOverride == TRUE && nextTask < DETONATION_SUCCESS){
        nextTask = DETONATION_SUCCESS;
    }

    switch (nextTask)
    {
        case FIRE_SENSOR_DEBOUNCE_ACTIVE:
        {
            //* Start delay timer
            gu8_countSecound = SENSOR_DEBOUNCE_TIME;
            gb_startSecoundTick = true;
            gb_silence = FALSE;                                             // reset silence flag if already set
            nextTask = FIRE_SENSOR_WATCH;
            break;
        }
        case FIRE_SENSOR_WATCH:
        {
            if (RESET_VALUE != gu8_countSecound)
            {
                sprintf (displayBuffer, "  FIRE HAZARD %ds   ",
                         ((uint8_t) SENSOR_DEBOUNCE_TIME - gu8_countSecound + 1) & 0x0F);
                OLED_SetCurser (5, 20);
                OLED_Puts ((char*) displayBuffer, &Font_7x10, 1);

                nextTask = FIRE_SENSOR_WATCH;
            }
            else
            {
                nextTask = FIRE_SENSOR_SQB_ACTIVE;
            }
            break;
        }

        case FIRE_SENSOR_SQB_ACTIVE:
        {
            if (!gb_sqb_ok)
            {
                // if SQB sensor not OK
                gb_detinationActive = TRUE;
                nextTask = DETONATION_FAILED;

            }
            else
            {
                //* Indicate system status
                gb_fire = true;
                gb_detinationActive = TRUE;

                //* Start delay timer
                gu8_countSecound = SQB_ASSERT_TIME;
                gb_startSecoundTick = true;

                activate_Output_Ports ();

                nextTask = FIRE_SENSOR_SQB_WATCH;
            }
            break;
        }
        case FIRE_SENSOR_SQB_WATCH:
        {
            // check battery voltage if SQB is correctly closed
            if (VBAT_SQB_CLOSE_MAXLIMIT <= pData->battery)
            {
                nextTask = SQB_NOT_CLOSED;
            }

            // check if SQB is successfully detonated
            if (SQB_DETONATED_LIMIT <= pData->squib && (RESET_VALUE == gu8_countSecound))
            {
                // go to detonation success task
                nextTask = DETONATION_SUCCESS;

            }
            else
            {
                if (RESET_VALUE != gu8_countSecound)
                {
                    sprintf (displayBuffer, "  SQB enabled %ds   ",
                             ((uint8_t) SQB_ASSERT_TIME - gu8_countSecound + 1) & 0x0F);
                    OLED_SetCurser (5, 20);
                    OLED_Puts ((char*) displayBuffer, &Font_7x10, 1);
                    OLED_SetCurser (5, 50);
                    OLED_Puts ((char*) "  ENGINE SHUT-OFF   ", &Font_7x10, 1);

                    // SQB is activated, display current flowing in SQB
                    float sqbCurrent = (((float) pData->squib * REF_MILIAMPERE) / REF_ADC_RANGE) / 1000U;
                    sprintf (displayBuffer, "  SQB Current %3.1fA", sqbCurrent);
                    OLED_SetCurser (5, 35);
                    OLED_Puts ((char*) displayBuffer, &Font_7x10, 1);

                    nextTask = FIRE_SENSOR_SQB_WATCH;
                }
                else
                {
                    nextTask = DETONATION_FAILED;
                }
            }
            break;
        }
        case DETONATION_SUCCESS:
        {
            deactivate_Output_Ports ();
            // reset fire and sqb activation flags
//            gb_fire = FALSE;
//            gb_sqb_ok = FALSE;
            // display
            memset (oled_buffer, 0x00, sizeof(oled_buffer));
            OLED_SetCurser (5, 15);
            OLED_Puts ((char*) "DETONATION SUCCESS", &Font_7x10, 1);
            OLED_SetCurser (5, 30);
            OLED_Puts ((char*) "    SQB OPEN       ", &Font_7x10, 1);
            OLED_SetCurser (5, 45);
            OLED_Puts ((char*) "   PRESS RESET      ", &Font_7x10, 1);

            // turn on hooter for 30sec
            gb_startSecoundTick = TRUE;
            gu8_countSecound = HOOTER_SOLENIOD_OPERATE_TIME_SEC;

            // activate hooter
            (void) R_IOPORT_PinWrite (&g_ioport_ctrl, HOTER, BSP_IO_LEVEL_HIGH);

            // activate engine shut off solenoid
            (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SOLENOID, BSP_IO_LEVEL_HIGH);

            nextTask = APP_IDEAL;
            break;
        }

        case DETONATION_FAILED:
        {

            deactivate_Output_Ports ();
            // reset fire flags
//            gb_fire = FALSE;
//            gb_sqb_ok = TRUE;

            // display
            memset (oled_buffer, 0x00, sizeof(oled_buffer));
            OLED_SetCurser (5, 15);
            OLED_Puts ((char*) "DETONATION FAILED   ", &Font_7x10, 1);
            OLED_SetCurser (5, 30);
            OLED_Puts ((char*) "  SQB NOT OPEN      ", &Font_7x10, 1);
            OLED_SetCurser (5, 45);
            OLED_Puts ((char*) "   PRESS RESET      ", &Font_7x10, 1);

            nextTask = APP_IDEAL;
            break;
        }
        case SQB_NOT_CLOSED:
        {
            deactivate_Output_Ports ();
            // reset fire flags
            gb_fire = FALSE;

            // display
            memset (oled_buffer, 0x00, sizeof(oled_buffer));
            OLED_SetCurser (5, 20);
            OLED_Puts ((char*) "SQB NOT CLOSED", &Font_7x10, 1);
            OLED_SetCurser (5, 35);
            OLED_Puts ((char*) "PRESS RESET", &Font_7x10, 1);

            nextTask = APP_IDEAL;
            break;
        }
        case APP_IDEAL:
        {
            if (RESET_VALUE == gu8_countSecound)
            {
                // turn off hooter if active after 30sec
                (void) R_IOPORT_PinWrite (&g_ioport_ctrl, HOTER, BSP_IO_LEVEL_LOW);

                // activate engine shut off solenoid
                (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SOLENOID, BSP_IO_LEVEL_LOW);
            }
            //toggle if SQB open
            OLED_SetCurser (5, 30);
            if (!gb_sqb_ok)
            {
                //OLED_SetCurser(5, 30);
                if (gb_displayToggle)
                {
                    OLED_Puts ((char*) "    SQB OPEN       ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                   ", &Font_7x10, 1);
                }
            }
            else
            {
                if (gb_displayToggle)
                {
                    OLED_Puts ((char*) "  SQB NOT OPEN      ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                   ", &Font_7x10, 1);
                }

            }
            nextTask = APP_IDEAL;
            break;
        }
        default:
        break;
    }
    return err;
}

/************************************************************************************************************************************
 * @brief       This function will reset sensor state.
 *
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
void Reset_Sensor_State(void)
{
    //
    gu8_countSecound = RESET_VALUE;
    // reset event states
    gb_fire = false;
    mb_reset_state = true;
    gb_detinationActive = FALSE;
    gb_firesensor_activated = false;
    APP_deactivate_Output_Ports_atReset ();

}

/*******************************************************************************************************************
 Routine:            APP_Deactivate_Output_Ports
 Description:        This routine will deactivate all outputs.

 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: None
 ********************************************************************************************************************/
static void deactivate_Output_Ports(void)
{

    // turn off SQB signal
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SQB1_EN, BSP_IO_LEVEL_LOW);

    // turn off engine shut off Solenoid
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SOLENOID, BSP_IO_LEVEL_LOW);

    // turn off fire led
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
}

/*******************************************************************************************************************
 Routine:            APP_deactivate_Output_Ports_atReset
 Description:        This routine will deactivate all outputs.

 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: None
 ********************************************************************************************************************/
void APP_deactivate_Output_Ports_atReset(void)
{

    // turn off SQB signal
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SQB1_EN, BSP_IO_LEVEL_LOW);

    // turn off hooter if active after 30sec
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, HOTER, BSP_IO_LEVEL_LOW);

    // turn off engine shut off Solenoid
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SOLENOID, BSP_IO_LEVEL_LOW);

    // turn off fire led
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
}

/*******************************************************************************************************************
 Routine:            activate_Output_Ports
 Description:        This routine will activate all outputs.

 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: None
 ********************************************************************************************************************/
static void activate_Output_Ports(void)
{
    //* Activate SQB signal
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SQB1_EN, BSP_IO_LEVEL_HIGH);

    // activate hooter
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, HOTER, BSP_IO_LEVEL_HIGH);

    // activate engine shut off solenoid
    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, SOLENOID, BSP_IO_LEVEL_HIGH);

}

/************************************************************************************************************************************
 * @brief       This function will open OLED display module
 *
 * @param[IN]   None
 * @retval      FSP_SUCCESS
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t Open_Display_Module(void)
{
    fsp_err_t err = FSP_SUCCESS;

    OLED_Initialize ();
    memset (oled_buffer, 0x00, sizeof(oled_buffer));
    OLED_SetCurser (35, 20);
    OLED_Puts ((char*) "TRIPOWER", &Font_7x10, 1);
    OLED_SetCurser (10, 40);
    OLED_Puts ((char*) "FIRE PROTECTION", &Font_7x10, 1);
    OLED_UpdateScreen ();

    // test all LEDs
    err = Led_Test ();

    // reset display
    memset (oled_buffer, 0x00, sizeof(oled_buffer));
    OLED_UpdateScreen ();

    return err;
}

/************************************************************************************************************************************
 * @brief       This function will ON/OFF all LEDs multiple times.
 *
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t Led_Test(void)
{
    fsp_err_t err = FSP_SUCCESS;

    for (uint8_t test = 0; test <= 2; test++)
    {
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_HIGH);                  // system OK LED
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_HIGH);                // sensor not OK led
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_HIGH);                     // SQB not OK LED
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_HIGH);                       // fire LED
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_HIGH);                 // power fail LED
#if(ENABLE_PWM_BUZZER == 0)
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_HIGH);
#endif

        R_BSP_SoftwareDelay (500U, BSP_DELAY_UNITS_MILLISECONDS);

        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);
#if(ENABLE_PWM_BUZZER == 0)
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);
#endif

        R_BSP_SoftwareDelay (200U, BSP_DELAY_UNITS_MILLISECONDS);
    }

    return err;
}

/************************************************************************************************************************************
 * @brief       This function will operate buzzer multiple times.
 *
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
fsp_err_t Operate_Buzzer(uint8_t buzTimes)
{
    fsp_err_t err = FSP_SUCCESS;

    for (int i = 0; i < buzTimes; i++)
    {
#if(ENABLE_PWM_BUZZER == 0)
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_HIGH);
#endif
        enableBuzeer();
        gb_test_Buzzer = TRUE;
        R_BSP_SoftwareDelay (200U, BSP_DELAY_UNITS_MILLISECONDS);
#if(ENABLE_PWM_BUZZER == 0)
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);
#endif
        disableBuzzer();
        gb_test_Buzzer = FALSE;
        R_BSP_SoftwareDelay (200U, BSP_DELAY_UNITS_MILLISECONDS);
    }
    return err;
}

/*=================================================== End of File ===========================================================*/
