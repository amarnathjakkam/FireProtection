/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   hal_entry.c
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
#include "UserApp/app_process_fp.h"
#include "AppDrivers/adc_fp.h"
#include "AppDrivers/timer_fp.h"
#include "AppDrivers/i2c_fp.h"
#include "Squib/squib_fp.h"
#include "Comm_Iot.h"

/*********************************************************************************************************************************
*   module constant macro definitions
*
***********************************************************************************************************************************/
#define    TIMER_BASE_10MS             (480000u)                             // System timer for 10ms periodic ticks
#define    IWDT_TIMEOUT_COUNTS          (2048U)
#define    IWDT_MAX_COUNTER             (IWDT_TIMEOUT_COUNTS - 1U)
#define    IWDT_START_WINDOW_75         ((IWDT_MAX_COUNTER * 3) / 4)

#define FLASH_DF_BLOCK_0                                (0x40100000U)
#define FLASH_LP_DATAFLASH_READ_BASE_ADDR               FLASH_DF_BLOCK_0
#define FLASH_LP_DATAFLASH_WRITE_BASE_ADDR              (0xFE000000U)
#define DATAFLASH_READ_WRITE_BLOCK                       0
#define NUMBER_OF_BLOCKS                                 4
#define FLASH_DATA_BLOCK_SIZE           1024


/*********************************************************************************************************************************
*   module function macro definitions   */
#define Disable_System_Interrupt()    (__disable_irq())            //set PERIMASK
#define Enable_System_Interrupt()     (__enable_irq())             //clear PERIMASK


/*********************************************************************************************************************************
*   module typedef definitions
*
***********************************************************************************************************************************/

/*********************************************************************************************************************************
*   module variable definitions
*
***********************************************************************************************************************************/
uint16_t    gu16_SensorResult = 0u;
uint16_t    gu16_SquibResult = 0u;
/***********************************************************************************************************************/
  /*    module function definitions */

static  void    Enable_Iwdt_Count_In_Debug_Mode(void);
static  fsp_err_t   Iwdt_Module_Initialize(void);
static  fsp_err_t   Iwdt_Refresh(void);
extern uint8_t secCounter;

FSP_CPP_HEADER
void R_BSP_WarmStart(bsp_warm_start_event_t event);
FSP_CPP_FOOTER


void flash_read(uint8_t* g_dest, uint16_t address, uint16_t num_bytes){
    uint32_t flash_address = FLASH_DF_BLOCK_0 + address;
    memcpy(g_dest, (uint8_t *) flash_address, num_bytes);
}
uint8_t flash_write(uint8_t* g_src, uint16_t address, uint16_t num_bytes){

        flash_result_t blank_check_result;
        uint32_t flash_address = FLASH_DF_BLOCK_0 + address;
    /* Open the flash lp instance. */
        fsp_err_t err = R_FLASH_LP_Open(&g_flash_ctrl, &g_flash_cfg);
        assert(FSP_SUCCESS == err);
        /* Erase 1 block of data flash starting at block 0. */
        err = R_FLASH_LP_Erase(&g_flash_ctrl, flash_address, 1);
        assert(FSP_SUCCESS == err);
        /* Check if block 0 is erased. */
        err = R_FLASH_LP_BlankCheck(&g_flash_ctrl, flash_address, FLASH_DATA_BLOCK_SIZE, &blank_check_result);
        assert(FSP_SUCCESS == err);
        /* Verify the previously erased area is blank */
        assert(FLASH_RESULT_BLANK == blank_check_result);
        /* Write 32 bytes to the first block of data flash. */
        err = R_FLASH_LP_Write(&g_flash_ctrl, (uint32_t) g_src, flash_address, num_bytes);
        err = R_FLASH_LP_Close(&g_flash_ctrl);
        assert(FSP_SUCCESS == err);
       volatile uint8_t result = (0 == memcmp(g_src, (uint8_t *) flash_address, num_bytes));
return result;
}

/*******************************************************************************************************************//**
 * main() is generated by the RA Configuration editor and is used to generate threads if an RTOS is used.  This function
 * is called by main() when no RTOS is used.
 **********************************************************************************************************************/
void hal_entry(void)
{
    /* TODO: add your own code here */
    fsp_err_t   err = FSP_SUCCESS;

    err = R_ICU_ExternalIrqOpen(&g_external_manual_ctrl, &g_external_manual_cfg);
    err = R_ICU_ExternalIrqEnable(&g_external_manual_ctrl);

    // Initialize the ADC module
    err = open_adc_module();

    // Initialize i2c module
    err = open_i2c_module();

    // Initialize display module
    err = Open_Display_Module();        // display banner on screen, check all LEDs

    // Initialize all outputs
    APP_deactivate_Output_Ports_atReset();

    // Initialize serial communication with 9600 baud
    err = COMM_Initialize_Iot_Uart();

    // Initialize SysTick time for 10ms ticks
    EVT_Systick_Initialize(TIMER_BASE_10MS);

    Enable_Iwdt_Count_In_Debug_Mode();

    err = Iwdt_Module_Initialize();

    err = R_GPT_Open(&g_timer_pwm_ctrl, &g_timer_pwm_cfg);
//    err = R_GPT_Start(&g_timer_pwm_ctrl);

//    Enable_System_Interrupt();

//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_HIGH);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_HIGH);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_HIGH);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_HIGH);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_HIGH);
//
//
//    R_BSP_SoftwareDelay(100U, BSP_DELAY_UNITS_MILLISECONDS);
//
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, FIRE_LED, BSP_IO_LEVEL_LOW);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SQB_NOK_LED, BSP_IO_LEVEL_LOW);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, POWER_FAIL_LED, BSP_IO_LEVEL_LOW);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SYSTEM_OK_LED, BSP_IO_LEVEL_LOW);
//    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
    if(FSP_SUCCESS != err)              // Handle the error
    {
        APP_ERR_TRAP(err);
    }

//    flash_read(&gb_BatteryReadinDisable, 0, sizeof(gb_BatteryReadinDisable));
    gb_BatteryReadinDisable = 0;
    // loop forever

    (void) R_IOPORT_PinWrite (&g_ioport_ctrl, HOTER, BSP_IO_LEVEL_LOW);
    while(TRUE)
    {
        err = Process_In_Out_App();
        R_BSP_SoftwareDelay(100U, BSP_DELAY_UNITS_MILLISECONDS);

        ++secCounter;
        if(secCounter >= 5){
            COMM_Send_Message(FALSE);
            secCounter = 0;
        }else{
            processReceivedPacket();
        }

        err = Iwdt_Refresh();
    }


#if BSP_TZ_SECURE_BUILD
    /* Enter non-secure code */
    R_BSP_NonSecureEnter();
#endif
}


/*******************************************************************************************************************
    Routine:            Enable_Iwdt_Count_In_Debug_Mode
    Description:        This routine will enable iwdt counting when debugger is connected.

    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
static  void    Enable_Iwdt_Count_In_Debug_Mode(void)
{
    // Enable IWDT to count and generate NMI or reset when debugger is connected
    R_DEBUG ->DBGSTOPCR_b.DBGSTOP_IWDT = 0;
}

/*******************************************************************************************************************
    Routine:            Initialize_Iwdt_Module
    Description:        This routine initialize independent Watchdog timer module.

    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
static  fsp_err_t   Iwdt_Module_Initialize(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    // Open IWDT module
    err = R_IWDT_Open(&g_wdt0_ctrl, &g_wdt0_cfg);

    return err;
}


/*******************************************************************************************************************
    Routine:            Iwdt_Refresh
    Description:        This routine will refresh watchdog timer.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
static  fsp_err_t   Iwdt_Refresh(void)
{
    fsp_err_t   err = FSP_SUCCESS;
    uint32_t    iwdtCounter = 0u;

    // Read current IWDT counter value
    err = R_IWDT_CounterGet(&g_wdt0_ctrl, &iwdtCounter);

    // Refresh IWDT if count is below window start
    if(IWDT_START_WINDOW_75 >= iwdtCounter)
    {
        err = R_IWDT_Refresh(&g_wdt0_ctrl);
    }
    return  err;
}




/*******************************************************************************************************************
    Routine:            Iwdt_Callback
    Description:        This is callback function to handle iwdt underflow. This will issue a software reset to CPU
                        when interrupt occurs.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
void Iwdt_Callback(wdt_callback_args_t *p_args)
{
    FSP_PARAMETER_NOT_USED(p_args);

    // issue a software reset to MCU
    __NVIC_SystemReset();

}
/* Callback function */
void gpt_pwm_callback(timer_callback_args_t *p_args)
{
    /* TODO: add your own code here */
}

void external_interrupt_callback(external_irq_callback_args_t *p_args){
    (void)*p_args;
//    volatile bsp_io_level_t pin_level = BSP_IO_LEVEL_LOW;
//    static volatile uint32_t lastPressTime = 0;

//    (void)R_IOPORT_PinRead(&g_ioport_ctrl, MANUAL_OVERRIDE_IP, &pin_level);
//    if(lastPressTime != gu32_10msCounterTick){
//        if(gb_power_supply_ok && (pin_level == BSP_IO_LEVEL_LOW)){
//            gb_BtnManualOverride = TRUE;
//            gb_start_ManualOverride_Buzzer = TRUE;
//        }
//    }
//
//    lastPressTime = gu32_10msCounterTick;

}


void enter_sleep_mode()
{
    fsp_err_t err = R_LPM_Open(&g_lpm_ctrl, &g_lpm_cfg);
//    R_BSP_SLEEP();
}

void enter_software_standby()
{
    // Set wakeup source (RTC, IRQ, etc.) in FSP configuration
//
//    R_LPM_Open(&g_lpm_ctrl, &g_lpm_cfg);
//    R_LPM_ModeSet(&g_lpm_ctrl, LPM_MODE_SOFTWARE_STANDBY);
//    R_LPM_Enable(&g_lpm_ctrl);
//
//    // Enter standby
//    R_BSP_SoftwareDelay(100, BSP_DELAY_UNITS_MILLISECONDS);
//    R_BSP_SoftwareStandby();
}
/*******************************************************************************************************************//**
 * This function is called at various points during the startup process.  This implementation uses the event that is
 * called right before main() to set up the pins.
 *
 * @param[in]  event    Where at in the start up process the code is currently at
 **********************************************************************************************************************/
void R_BSP_WarmStart(bsp_warm_start_event_t event)
{
    if (BSP_WARM_START_RESET == event)
    {
#if BSP_FEATURE_FLASH_LP_VERSION != 0

        /* Enable reading from data flash. */
        R_FACI_LP->DFLCTL = 1U;

        /* Would normally have to wait tDSTOP(6us) for data flash recovery. Placing the enable here, before clock and
         * C runtime initialization, should negate the need for a delay since the initialization will typically take more than 6us. */
#endif
    }

    if (BSP_WARM_START_POST_C == event)
    {
        /* C runtime environment and system clocks are setup. */

        /* Configure pins. */
//        R_IOPORT_Open (&IOPORT_CFG_CTRL, &IOPORT_CFG_NAME);
        /* Configure pins. */
        R_IOPORT_Open (&g_ioport_ctrl, g_ioport.p_cfg);

#if BSP_CFG_SDRAM_ENABLED

        /* Setup SDRAM and initialize it. Must configure pins first. */
        R_BSP_SdramInit(true);
#endif
    }
}

#if BSP_TZ_SECURE_BUILD

FSP_CPP_HEADER
BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable ();

/* Trustzone Secure Projects require at least one nonsecure callable function in order to build (Remove this if it is not required to build). */
BSP_CMSE_NONSECURE_ENTRY void template_nonsecure_callable ()
{

}
FSP_CPP_FOOTER

#endif
