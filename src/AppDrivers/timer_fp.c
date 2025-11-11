/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   timer_fp.c
   Author       :   VINOD R. MISHRA
   Functions    :






    Version History:

    Revision    1.1 22/09/22    1:25p
    Basic code integration

 **************************************************************************************************************************************/
#include "common_utils.h"
#include "timer_fp.h"
#include "UserApp/app_process_fp.h"
#include "UserApp/input_keys_fp.h"
#include "Battery/battery_fp.h"
#include "Squib/squib_fp.h"

/*******************************************************************************************************************************/
/*  module constant macro definitions   */
#define SUPPLY_DISPLAYREFRESH_TIME      (5u)                // time = SUPPLY_DISPLAY_REFRESH * 200ms (timer ISR)
#define DISPLAY_TOGGLE_TIME             (2u)                // 400ms
#define TIME_BASE_100MS                 (10)                // 100ms time over 10ms timer base
#define TIME_BASE_200MS                 (2)
#define TIME_BASE_500MS                 (5)
#define TIME_BASE_1S                    (10)
#define TIME_BASE_10S                   (10 * TIME_BASE_1S)
#define TIME_BASE_1M                    (600)

/*******************************************************************************************************************************/
/*  module variable declarations   */

bool    gb_displayToggle = true;
bool    gb_startSecoundTick = FALSE;
bool    gb_startMinuteTick = FALSE;
bool    volatile    gb_DisplaySupply = true;
bool    volatile    gb_HealthLedToggle = TRUE;          // toggle healthy LED with 90% duty
bool    volatile    buzzerStatus = FALSE, liveBuzzerStatus = FALSE;

uint8_t volatile    gu8_countSecound = 0;
uint8_t volatile    gu8_minuteCounter = 0;
uint8_t volatile    gu8_resetSystem = 0;
uint8_t volatile    gu8_powerfailConfirmation = 0;
uint8_t volatile    gu8_powerOnConfirmation = 0;
uint32_t volatile   gu32_10msCounterTick = 0;



extern  bool    gb_fire;

/*******************************************************************************************************************************/
/*  module function definitions   */
void SysTick_Handler(void);
static  inline  void    Event_Update_On_Pins(bool b_togglePin);
void disableBuzzer();
void enableBuzeer();





/*******************************************************************************************************************
    Routine:            EVT_Systick_Initialize
    Description:        This routine will initialize system time to give ticks in every 10ms.

    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
void    EVT_Systick_Initialize(uint32_t u32_ticks)
{
    SysTick -> CTRL = 0u;
    SysTick -> LOAD = u32_ticks - 1;
    NVIC_SetPriority(SysTick_IRQn, (1 << __NVIC_PRIO_BITS) - 1);
    SysTick -> VAL = 0u;
    SysTick -> CTRL |= SysTick_CTRL_CLKSOURCE_Msk;
    SysTick -> CTRL |= SysTick_CTRL_TICKINT_Msk;
    SysTick -> CTRL |= SysTick_CTRL_ENABLE_Msk;
}

/*******************************************************************************************************************
    Routine:            SysTick_Handler
    Description:        This routine implements time base for various events. All increments are based on 100ms
                        increments.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/

static  bool    b_togglePin = false;
void SysTick_Handler(void)
{
//    static  bool    b_togglePin = false;
    static  uint8_t u8_timerBase10ms = 0u;
    static  uint8_t u8_timerBase200ms = 0u;
    static  uint8_t u8_timerBase500ms = 0u;
    static  uint8_t u8_timerBase1s = 0u;
    static  uint8_t u8_timerBase10s = 0u;
    static  uint16_t u16_timeBase1Min = 0u;

    u8_timerBase10ms++;

    if(gb_startSecoundTick)
    {
        gb_startSecoundTick = false;
        u8_timerBase1s = 0u;
    }

    if(gb_startMinuteTick)
    {
        gb_startMinuteTick = FALSE;
        u16_timeBase1Min = 0u;
    }

    //  Reset time base for 10s
    if(gb_Start_ManualOverride_Tick)
    {
        gb_Start_ManualOverride_Tick = FALSE;
        u8_timerBase10s = 0u;
    }

    if(u8_timerBase10ms >= TIME_BASE_100MS)
    {
        // all time increment will be based on 100ms increment
        u8_timerBase10ms = 0u;
        u8_timerBase200ms++;
        u8_timerBase500ms++;
        u8_timerBase1s++;
        u8_timerBase10s++;
        u16_timeBase1Min++;
        ++gu32_10msCounterTick;
    }

    if(u8_timerBase200ms >= TIME_BASE_200MS)
    {
        u8_timerBase200ms = 0u;
        b_togglePin ^= (bool)1;
        Event_Update_On_Pins(b_togglePin);
    }

    if(u8_timerBase500ms >= TIME_BASE_500MS)
    {
        u8_timerBase500ms = 0u;
        gb_displayToggle ^= (bool)1;               // toggle display

    }

    if(u8_timerBase1s >= TIME_BASE_1S)
    {
        if(gu8_powerfailConfirmation > 0){
            --gu8_powerfailConfirmation;
        }

        if(gu8_powerOnConfirmation > 0){
            --gu8_powerOnConfirmation;
        }

        u8_timerBase1s = 0u;
        gu8_countSecound--;
        gb_DisplaySupply = true;
        gb_HealthLedToggle = TRUE;
        ++mu8_PowerOnOffCounter;
    }

    if(u8_timerBase10s >= TIME_BASE_10S)
    {
        u8_timerBase10s = 0u;
        gb_HealthLedToggle = FALSE;
        gb_IsManualOverride = FALSE;
    }

    if(TIME_BASE_1M <= u16_timeBase1Min)
    {
        u16_timeBase1Min = 0u;
        gu8_minuteCounter--;
    }
}

void enableBuzeer(){
    if(buzzerStatus == FALSE){
        buzzerStatus = !buzzerStatus;
#if(ENABLE_PWM_BUZZER == 1)
        R_GPT_Start(&g_timer_pwm_ctrl);
#endif
    }
}

void disableBuzzer(){

    if(buzzerStatus == TRUE){
        buzzerStatus = !buzzerStatus;
        R_GPT_Stop(&g_timer_pwm_ctrl);
    }
}

/*******************************************************************************************************************
    Routine:            Event_Update_On_Pins
    Description:        This routine will be invoked in every 200ms and update the system IO pins and LEDs.

    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
static  inline  void    Event_Update_On_Pins(bool b_togglePin)
{
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
#if(ENABLE_PWM_BUZZER == 0)
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, BUZZER, BSP_IO_LEVEL_LOW);
#endif

//    gb_fire = true;
    if(gb_fire || gb_start_ManualOverride_Buzzer)
    {
        (void)R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, (bsp_io_level_t)b_togglePin);                       // toggle fire LED
    }

    if(!gb_sqb_ok)
    {
        (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, (bsp_io_level_t)(b_togglePin & gb_power_supply_ok));                     // ON SQB not OK LED
    }

    if(!gb_sensor_ok)
    {
        (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, (bsp_io_level_t)(b_togglePin & gb_power_supply_ok));                  // turn on sensor not OK LED
    }

    if((!gb_power_supply_ok) && (!gb_powerDownOff))
    {
        (void)R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, (bsp_io_level_t)(b_togglePin & (!gb_isBackupDisable)));                                           // toggle power fail LED
    }

    if(gb_firesensor_activated || (!gb_sqb_ok) || (!gb_sensor_ok) || (gb_start_ManualOverride_Buzzer) \
       || ((!gb_power_supply_ok) && (!gb_powerDownOff)))
    {
        liveBuzzerStatus = (b_togglePin & (!gb_silence) & (!gb_isBackupDisable));
#if(ENABLE_PWM_BUZZER == 0)
        (void)R_IOPORT_PinWrite(&g_ioport_ctrl, BUZZER, (bsp_io_level_t)(b_togglePin & (!gb_silence) & (!gb_isBackupDisable)));
#endif
    }else{
        liveBuzzerStatus = FALSE;
    }
//    liveBuzzerStatus = TRUE;

    if(liveBuzzerStatus || (gb_test_Buzzer && b_togglePin)){
        enableBuzeer();
    }else{
        disableBuzzer();
    }
}








/*========================================================== End of File ===========================================================*/


