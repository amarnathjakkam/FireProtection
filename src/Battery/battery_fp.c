/**********************************************************************************************************************************//**
 COPYRIGHT  ETIKALA RAJESH 2025

 PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
 TRADE SECRET RIGHTS, ARE RESERVED

 Project      :   Fire Protection Unit
 File         :   battery.c
 Author       :   VINOD R. MISHRA
 Functions    :






 Version History:

 Revision    1.1 22/09/22    1:25p
 Basic code integration

 **************************************************************************************************************************************/

/*********************************************************************************************************************************
 *   include files
 *
 ***********************************************************************************************************************************/
#include "common_utils.h"
#include "battery_fp.h"
#include "UserApp/app_process_fp.h"
#include "DisplayOled/oled_fp.h"
#include "AppDrivers/i2c_fp.h"
#include "AppDrivers/timer_fp.h"
#include "UserApp/input_keys_fp.h"

/*********************************************************************************************************************************
 *   module constant macro definition***
 *
 ***********************************************************************************************************************************/
#define REF_ADC_RANGE                                   (4095u)                                                            // ADC full count corresponds to 3.3V REF
#define REF_SUPPLY_MILIVOLTS                            ((2600u*REF_ADC_RANGE)/3300u)                                       // This is equal to 3.13V
#define POWER_SUPPLY_LOWER_LIMIT                        ((2200u*REF_ADC_RANGE)/3300u)                                       // 85% of rated 24V is low limit of supply (20.4V divided down to 2.66V)

#define LOWER_SUPPLY_THRESHOLD                          ((250u*REF_ADC_RANGE)/3300u)
#define HIGHER_SUPPLY_THRESHOLD                         ((500u*REF_ADC_RANGE)/3300u)                                       // This is 260mV (+-2V divided down to 0.26V)
#define BATTERY_SYSTEM_TWELVE_VOLTES                    ((1200u*REF_ADC_RANGE)/3300u)                                      // This is 3.1V (24V divided down to 3.1V)
#define BATTERY_SYSTEM_TWENTYFOUR_VOLTES                ((2400u*REF_ADC_RANGE)/3300u)                                      // This is 1.5V (12V divided down to 1.5V)
#define BATTERY_SYSTEM_TWELVE_VOLTES_HIGH_LIMIT         (BATTERY_SYSTEM_TWELVE_VOLTES + HIGHER_SUPPLY_THRESHOLD)                  // This is 14V
#define BATTERY_SYSTEM_TWELVE_VOLTES_LOW_LIMIT          (BATTERY_SYSTEM_TWELVE_VOLTES - LOWER_SUPPLY_THRESHOLD)                  // This is 10V
#define BATTERY_SYSTEM_TWENTYFOUR_VOLTES_HIGH_LIMIT     (BATTERY_SYSTEM_TWENTYFOUR_VOLTES + LOWER_SUPPLY_THRESHOLD/2)              // This is 22V
#define BATTERY_SYSTEM_TWENTYFOUR_VOLTES_LOW_LIMIT      (BATTERY_SYSTEM_TWENTYFOUR_VOLTES - HIGHER_SUPPLY_THRESHOLD)               // This is 26V

#define POWER_DOWN_ONTIME                               ( 5u )                                                               // indicate power on for 10sec
#define POWER_DOWN_OFFTIME                              ( 30u )                                                               // indicate power down for 30sec
#define BACKUP_DISABLE_ON_TIME                          ( 5u )                                                                // indicate backup disable on for 5sec
#define BACKUP_DISABLE_OFF_TIME                         ( 180u )                                                              // indicate backup disable off for 3min

/*********************************************************************************************************************************
 *   module function macro definition***
 *
 ***********************************************************************************************************************************/

/*********************************************************************************************************************************
 *   module type def definition***
 *
 ***********************************************************************************************************************************/
typedef enum
{
    START_ON_POWERDOWN = 0,
    ON_POWERDOWN,
    START_OFF_POWERDOWN,
    OFF_POWERDOWN,
    eSTART_ON_BACKUP_DISABLE,
    eON_BACKUP_DISABLE,
    eSTART_OFF_BACKUP_DISABLE,
    eOFF_BACKUP_DISABLE
} TE_POWERDOWN_TASK;

typedef enum
{
    eTWELVEVOLTS_BATTERY = 0, eTWENTYFOURVOLTS_BATTERY, eLOW_BATTERY
} TE_SYSTEM_BATTERY_RATING;

/*********************************************************************************************************************************
 *   module variable definition***
 *
 ***********************************************************************************************************************************/
bool gb_power_supply_ok = TRUE;
bool gb_powerDownOff = false;

TE_SYSTEM_BATTERY_RATING me_SystemBattery = eTWELVEVOLTS_BATTERY;
TE_POWERDOWN_TASK me_BatteryPowerDownSequence = START_ON_POWERDOWN;
TE_POWERDOWN_TASK me_disableBackupSequence = eSTART_ON_BACKUP_DISABLE;

/*********************************************************************************************************************************
 *   module function declaration  */
fsp_err_t PowerDownLoop(void);
static fsp_err_t disable_Backup_Battery_inLoop(void);

/*********************************************************************************************************************************
 *   module function definition  */

/***************************************************************************************************************************************
 Routine:            BAT_MeasureBatteryEmf
 Description:        This routine will measure battery voltage.
 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: None
 ****************************************************************************************************************************************/
fsp_err_t BAT_MeasureBatteryEmf(analog_value_t *p_BatteryEmf)
{
    fsp_err_t err = FSP_SUCCESS;

    // Check system battery voltage
    if ((BATTERY_SYSTEM_TWELVE_VOLTES_HIGH_LIMIT >= p_BatteryEmf->battery)
            && (BATTERY_SYSTEM_TWELVE_VOLTES_LOW_LIMIT <= p_BatteryEmf->battery))
    {
        if (gu8_powerfailConfirmation == RESET_VALUE)
        {
            if (!gb_power_supply_ok)
            {
                gb_power_supply_ok = TRUE;
                memset (oled_buffer, 0x00, sizeof(oled_buffer));
            }
            me_SystemBattery = eTWELVEVOLTS_BATTERY;
        }
    }
    else if ((BATTERY_SYSTEM_TWENTYFOUR_VOLTES_LOW_LIMIT <= p_BatteryEmf->battery))
    {
        if (gu8_powerfailConfirmation == RESET_VALUE)
        {
            if (!gb_power_supply_ok)
            {
                gb_power_supply_ok = TRUE;
                memset (oled_buffer, 0x00, sizeof(oled_buffer));
            }
            me_SystemBattery = eTWENTYFOURVOLTS_BATTERY;
        }
    }
    else
    {
        if (gb_BatteryReadinDisable == DISABLE_BATTERY_STATUS)
        {
            gb_power_supply_ok = TRUE;
        }
        else
        {
            gu8_powerfailConfirmation = POWERFAIL_RESTORE_CONFIRMATION;
            gb_power_supply_ok = FALSE;
        }
        me_SystemBattery = eLOW_BATTERY;
    }
    return BAT_ShowBatteryEmf(p_BatteryEmf);
}

fsp_err_t BAT_ShowBatteryEmf(analog_value_t *p_BatteryEmf)
{
    fsp_err_t err = FSP_SUCCESS;
    if (gb_power_supply_ok)
    {
        // indicate power healthy
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);           // turn off power fail LED
        err = reset_Power_Down_backup_Loop ();

        // display supply voltage in every 1sec and SQB and detonation not in progress
        if (gb_DisplaySupply && (!gb_detonation_over))
        {
            gb_DisplaySupply = FALSE;                                 // reset refresh counter
            char displayBuffer[BUF_SIZE] =
            { INITIAL_VALUE };
            float supplyVoltage = (((float) p_BatteryEmf->battery * REF_SUPPLY_MILIVOLTS) / REF_ADC_RANGE) / 1000U;
            sprintf (displayBuffer, "  BATTERY %3.1fV    ", supplyVoltage);
            OLED_SetCurser (5, 50);
            OLED_Puts ((char*) displayBuffer, &Font_7x10, 1);
        }
    }
    else
    {
        // power fail detected turn off all LEDs
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
        err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);           // turn off power fail LED

        if (gb_isBackupDisable)
        {
            err = disable_Backup_Battery_inLoop ();
        }
        else
        {
            err = PowerDownLoop ();
        }
    }

    return err;
}

/***************************************************************************************************************************************
 Routine:            PowerDownLoop
 Description:        This routine will be called when power down condition is detected.
 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: me_BatteryPowerDownSequence
 ****************************************************************************************************************************************/
fsp_err_t PowerDownLoop(void)
{
    fsp_err_t err = FSP_SUCCESS;

    switch (me_BatteryPowerDownSequence)
    {
        case START_ON_POWERDOWN:
        {
            gu8_countSecound = POWER_DOWN_ONTIME;
            gb_powerDownOff = false;
            err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_HIGH);       // turn on power fail LED
            gb_startSecoundTick = true;
            me_BatteryPowerDownSequence = ON_POWERDOWN;
            break;
        }
        case ON_POWERDOWN:
        {
            if (RESET_VALUE != gu8_countSecound)
            {
                // turn on OLED display if off due to power fail
                OLED_Write_Command (0x00, 0xAF);
                memset (oled_buffer, 0x00, sizeof(oled_buffer));
                OLED_SetCurser (5, 5);
                if (gb_silence)
                {
                    OLED_Puts ((char*) "     SILENCE        ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                    ", &Font_7x10, 1);
                }
                OLED_SetCurser (20, 30);
                if (gb_displayToggle)
                {
                    OLED_Puts ((char*) "POWER FAILED       ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                 ", &Font_7x10, 1);
                }
                me_BatteryPowerDownSequence = ON_POWERDOWN;
            }
            else
            {
                me_BatteryPowerDownSequence = START_OFF_POWERDOWN;
            }
            break;
        }
        case START_OFF_POWERDOWN:
        {
            gu8_countSecound = POWER_DOWN_OFFTIME;          // off time delay
            gb_powerDownOff = true;
            err = R_IOPORT_PinWrite (&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);       // turn off power fail LED
            gb_startSecoundTick = true;
            gb_silence = FALSE;
            me_BatteryPowerDownSequence = OFF_POWERDOWN;
            break;
        }
        case OFF_POWERDOWN:
        {
            if (RESET_VALUE != gu8_countSecound)
            {
                // turn off OLED display
                gb_silence = FALSE;
                OLED_Write_Command (0x00, 0xAE);
                me_BatteryPowerDownSequence = OFF_POWERDOWN;
            }
            else
            {
                me_BatteryPowerDownSequence = START_ON_POWERDOWN;
            }
            break;
        }
        default:
        break;
    }

    return err;
}

/***************************************************************************************************************************************
 Routine:            disable_Backup_Battery_inLoop
 Description:        This routine will loop in 5sec/4min duty indicating user about backup battery.
 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: me_disableBackupSequence
 ****************************************************************************************************************************************/
static fsp_err_t disable_Backup_Battery_inLoop(void)
{
    fsp_err_t err = FSP_SUCCESS;

    switch (me_disableBackupSequence)
    {
        case eSTART_ON_BACKUP_DISABLE:
        {
            gu8_countSecound = BACKUP_DISABLE_ON_TIME;
            gb_startSecoundTick = TRUE;
            me_disableBackupSequence = eON_BACKUP_DISABLE;
            break;
        }
        case eON_BACKUP_DISABLE:
        {
            if (RESET_VALUE != gu8_countSecound)
            {
                // turn on OLED display if off due to power fail
                OLED_Write_Command (0x00, 0xAF);
                memset (oled_buffer, 0x00, sizeof(oled_buffer));

                OLED_SetCurser (15, 30);
                if (gb_displayToggle)
                {
                    OLED_Puts ((char*) "BACKUP DISABLED       ", &Font_7x10, 1);
                }
                else
                {
                    OLED_Puts ((char*) "                      ", &Font_7x10, 1);
                }
                me_disableBackupSequence = eON_BACKUP_DISABLE;
            }
            else
            {
                me_disableBackupSequence = eSTART_OFF_BACKUP_DISABLE;
            }
            break;
        }
        case eSTART_OFF_BACKUP_DISABLE:
        {
            gu8_countSecound = BACKUP_DISABLE_OFF_TIME;          // off time delay
            gb_startSecoundTick = TRUE;
            me_disableBackupSequence = eOFF_BACKUP_DISABLE;
            break;
        }
        case eOFF_BACKUP_DISABLE:
        {
            if (RESET_VALUE != gu8_countSecound)
            {
                // turn off OLED display
                OLED_Write_Command (0x00, 0xAE);
                me_disableBackupSequence = eOFF_BACKUP_DISABLE;
            }
            else
            {
                me_disableBackupSequence = eSTART_ON_BACKUP_DISABLE;
            }
            break;
        }
        default:
        break;
    }

    return err;
}

/***************************************************************************************************************************************
 Routine:            reset_Backup_Power_Down_Loop
 Description:        This routine will loop in 5sec/4min duty indicating user about backup battery.
 Inputs:             None
 Outputs:            None
 Return:             None
 Globals Modified:   None
 Globals Referenced: me_disableBackupSequence
 ****************************************************************************************************************************************/
fsp_err_t reset_Power_Down_backup_Loop(void)
{
    fsp_err_t err = FSP_SUCCESS;

    gb_powerDownOff = FALSE;
    gb_isBackupDisable = FALSE;
    me_BatteryPowerDownSequence = START_ON_POWERDOWN;                                // ensure power down sequence reset
    me_disableBackupSequence = eSTART_ON_BACKUP_DISABLE;                         // ensure backup disable sequence reset

    // turn on OLED display if off due to power fail
    OLED_Write_Command (0x00, 0xAF);
    return err;
}

/*====================================================== End of File ===========================================================*/
