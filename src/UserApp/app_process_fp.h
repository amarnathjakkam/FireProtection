/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   app_process_fp.h
   Author       :   VINOD R. MISHRA
   Functions    :   None






    Version History:

    Revision    1.1 22/09/22    1:25p
    Basic code integration

 **************************************************************************************************************************************/

#ifndef APP_PROCESS_FP_H_
#define APP_PROCESS_FP_H_

/*********************************************************************************************************************************
*   include files
*
***********************************************************************************************************************************/
#include "DisplayOled/oled_fp.h"
#include "AppDrivers/timer_fp.h"

/*********************************************************************************************************************************
*   Global constant macro definitions
*
***********************************************************************************************************************************/
#define BUF_SIZE    24
#define INITIAL_VALUE   '\0'

#define SENSOR_DEBOUNCE_TIME                    (5U)

/*********************************************************************************************************************************
*   Global function macro definitions
*
***********************************************************************************************************************************/


/*********************************************************************************************************************************
*   Global typedef definitions
*
***********************************************************************************************************************************/
typedef struct
{
    uint16_t    battery;
    uint16_t    squib;
    uint16_t    sensor_value;
    uint16_t    key_value;

}   analog_value_t;

extern  FontDef_t   Font_7x10;

/*********************************************************************************************************************************
*   Global variable definitions
*
***********************************************************************************************************************************/
extern  bool                gb_power_supply_ok, gb_sensor_ok, gb_sqb_ok;
extern  bool                gb_firesensor_activated, gb_sqb_asserted;
extern  bool                gb_detonation_over, gb_silence;
extern  bool                gb_detinationActive;
extern  bool    volatile    gb_HealthLedToggle;
extern  bool                gb_poweroff;
extern uint8_t mu8_PowerOnOffCounter;
extern  uint8_t oled_buffer[(OLED_WIDTH * OLED_HEIGHT)/8];
extern analog_value_t scanValues;

extern uint8_t    gb_BatteryReadinDisable;

/*********************************************************************************************************************************
*   Global function definitions
*
***********************************************************************************************************************************/
fsp_err_t   Process_In_Out_App(void);
fsp_err_t   Open_Display_Module(void);
fsp_err_t   Operate_Buzzer(uint8_t times);
void        Reset_Sensor_State(void);
void        APP_deactivate_Output_Ports_atReset(void);

void processReceivedPacket();
fsp_err_t    Test_Key_Operation(void);
fsp_err_t    Reset_Key_Operation(void);

#define DISABLE_BATTERY_STATUS      0x55U
uint8_t flash_write(uint8_t* g_src, uint16_t address, uint16_t num_bytes);
void flash_read(uint8_t* g_dest, uint16_t address, uint16_t num_bytes);
#endif /* APP_PROCESS_FP_H_ */


/*================================================End of File=================================================*/
