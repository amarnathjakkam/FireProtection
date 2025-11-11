/*  श्री राजाराम जी
 **************************************************************************************************************************************
                                        COPYRIGHTS(C)   VINOD R. MISHRA     2022
                        PUBLISHED IN ONLY A LIMITED, COPYRIGHTS SENSE AND ALL RIGHTS RESERVED,
                                    INCLUDING TRADE SECRETE RIGHTS, ARE RESERVED

    Project:    FireProtection
    File:       Comm_Iot.c          2 नव॰ 2022          9:06:42 अपराह्न
    Path:       /FireProtection/src/Comm_Iot.c
    Author:

    Functions:  This file implements event queue functionality to put the event and get the event from the ISR as well as from the
                background. To avoid reentrancy issue seperate functions are provided for background and foreground event logging.




    Revision 1.1    2 नव॰ 2022      9:06:42 अपराह्न
                Build 0 Check in
 ****************************************************************************************************************************************/

/***************************************************************************************************************************************
 *  Include Files   */
#include "common_utils.h"
#include "Comm_Iot.h"
#include "UserApp/app_process_fp.h"
#include "Squib/squib_fp.h"

/***************************************************************************************************************************************
 *  Module Constant Macro Definitions   */
#define CARRIAGE_ASCII      (13u)                       // Carriage return
#define LINE_FEED_ASCII     (10u)                       // Line Feed
#define DATA_LENGTH         (5u)                        // Expected input data length
#define STATUS_FRAME        (0xDE)                      // Indicate start of a reception or transmission
#define START_FRAME         (0xA1)                      // Indicate start of a reception or transmission
//#define FRAME_TYPE          (0x0A)                      // Type of Frame
//#define FRAME_NUMBER_ONE    (0x01)                      // Frame number


#define COMMAND_TYPE_INDEX      0
#define SUB_COMMAND_TYPE_INDEX  1
#define COMMAND_BYTE_INDEX      2
#define POWER_OFF_COMMAND       00
#define POWER_ON_COMMAND        01
#define BOARD_RESET_COMMAND     02
#define BOARD_TEST_COMMAND      03
#define MANUAL_SQB_COMMAND      04
#define BATTERY_ENABLE_COMMAND  05
#define BATTERY_DISABLE_COMMAND 06
#define GET_STATUS_COMMAND      0xe7
extern uint8_t secCounter = 0;
/***************************************************************************************************************************************
 *  Module Function Macro Definitions   */
#define UART_ERROR_EVENTS   (UART_EVENT_BREAK_DETECT | UART_EVENT_ERR_OVERFLOW | UART_EVENT_ERR_FRAMING | \
        UART_EVENT_ERR_PARITY)             // Uart error bit mapped

/***************************************************************************************************************************************
 *  Module Enumerated Data Types Definitions    */

/***************************************************************************************************************************************
 *  Module Data Types Definitions   */

/***************************************************************************************************************************************
 *  Module Data Decelerations   */
static  volatile    bool    mb_dataReceived = FALSE;
static  volatile    uint8_t mu8_uartEvent = RESET_VALUE;
static  volatile    uint8_t mu8_receiveDataCounter = RESET_VALUE;
static  volatile    uint8_t mau8_receiverBuffer[DATA_LENGTH];

static uint8_t au8_last_TxMessageBuffer[] = {STATUS_FRAME, 0xE7, 0x01,
                                     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                     0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                     LINE_FEED_ASCII};

/***************************************************************************************************************************************
 *  Module Function Definitions     */
void Comm_User_Uart_Callback(uart_callback_args_t *p_args);
fsp_err_t   Print_User_Message_Terminal(uint8_t* p_msg, uint8_t u8_messageLength);

/***************************************************************************************************************************************
 *  Module Function Decelerations   */

/***************************************************************************************************************************************
    Routine:            COMM_Initialize_Iot_Uart
    Description:        This routine initialize the SCI channel 9 with 9600 baud, start bit, 8 data bit, no parity and 1 stop bit to
                        transmit and receive data over serial link.
    Inputs:             None
    Outputs:            None
    Return:             FSP_SUCCESS         Upon successful open; Any Other Error code apart from FSP_SUCCESS  Unsuccessful open
    Globals Modified:   None
    Globals Referenced: None
 ****************************************************************************************************************************************/
fsp_err_t   COMM_Initialize_Iot_Uart(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    // Initialize uart with 9600 baud
    err = R_SCI_UART_Open(&Iot_Uart_ctrl, &Iot_Uart_cfg);

    return  err;
}

/***************************************************************************************************************************************
    Routine:            Comm_User_Uart_Callback
    Description:        This routine implements the call back function for uart interrupt.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
 ****************************************************************************************************************************************/
void Comm_User_Uart_Callback(uart_callback_args_t *p_args)
{
    // Log the event
    mu8_uartEvent = (uint8_t)(p_args -> event);
    if(UART_EVENT_RX_CHAR == p_args -> event)
    {
        if(mb_dataReceived){
            (void)p_args ->data;
        }else{

            // Check if receive buffer index exceed the maximum buffer size
            if(mu8_receiveDataCounter >= DATA_LENGTH )
            {
                mu8_receiveDataCounter = RESET_VALUE;
                memset(mau8_receiverBuffer, 0, sizeof(mau8_receiverBuffer));
            }

            switch(p_args ->data)
            {
                // Check if enter key is pressed by the user
                case LINE_FEED_ASCII:
                {
                    if(mu8_receiveDataCounter > RESET_VALUE){
                        mb_dataReceived = TRUE;
                        mu8_receiveDataCounter = RESET_VALUE;
                    }
                    break;
                }
                default:
                {
                    if(mu8_receiveDataCounter == 0
                            || (p_args ->data == START_FRAME)
                            || (p_args ->data == STATUS_FRAME)){
                        mu8_receiveDataCounter = 0;
                        memset(mau8_receiverBuffer, 0, sizeof(mau8_receiverBuffer));

                            mau8_receiverBuffer[mu8_receiveDataCounter++] = (uint8_t)p_args ->data;

                    }else if(mu8_receiveDataCounter > 0)
                    {
                    // Read all data entered by the user
                        mau8_receiverBuffer[mu8_receiveDataCounter++] = (uint8_t)p_args ->data;
                        if(mu8_receiveDataCounter == 3 || p_args->data == GET_STATUS_COMMAND){
                                mb_dataReceived = TRUE;
                                mu8_receiveDataCounter = RESET_VALUE;
                          }
                    }
                    break;
                }
            }
        }
    }
}

/***************************************************************************************************************************************
    Routine:            Print_User_Message_Terminal
    Description:        This routine implements the call back function for uart interrupt.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
 ****************************************************************************************************************************************/
fsp_err_t   Print_User_Message_Terminal(uint8_t* pu8_msg, uint8_t u8_messageLength)
{
    fsp_err_t   err = FSP_SUCCESS;
//    volatile uint8_t u8_messageLength = RESET_VALUE;
    volatile uint32_t    u32_localTimeout = ((uint32_t)u8_messageLength * UINT16_MAX);

//    char* pc_tempPtr = (char*)pu8_msg;
//    // Calculate the length of the message
//    u8_messageLength = ((uint8_t)(strlen(pc_tempPtr)));

    // Reset callback capture variable
    mu8_uartEvent = RESET_VALUE;

    // Write to terminal
    err = R_SCI_UART_Write(&Iot_Uart_ctrl, pu8_msg, u8_messageLength);

    // Check for transfer to complete
    while((UART_EVENT_TX_COMPLETE != mu8_uartEvent) && (--u32_localTimeout))
    {
        // Check if any error event occurred
        if(UART_ERROR_EVENTS == mu8_uartEvent)
        {
            return  FSP_ERR_TRANSFER_ABORTED;
        }

        if(RESET_VALUE == u32_localTimeout)
        {
            err = FSP_ERR_TIMEOUT;
        }
    }
    return  err;
}


uint8_t u8_comNoOfAttempts = 0;
uint8_t au8_TxMessageBuffer[] = {STATUS_FRAME, 0xE7, 0x01,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                 LINE_FEED_ASCII};
/***************************************************************************************************************************************
    Routine:            COMM_Send_Message
    Description:        This routine implements the call back function for uart interrupt.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
 ****************************************************************************************************************************************/
fsp_err_t   COMM_Send_Message(uint8_t isForce)
{
    fsp_err_t   err = FSP_SUCCESS;

    static  uint8_t u8_PreviousSystemStatus = 0u;

    // Pack System status in a byte
    volatile uint8_t u8_CurrentSystemStatus = 0;
    if(gb_BtnManualOverride == TRUE){
        u8_CurrentSystemStatus |= 0x40;
    }
    if(gb_BatteryReadinDisable == DISABLE_BATTERY_STATUS){
        u8_CurrentSystemStatus |= 0x20;
    }
    if(gb_poweroff == FALSE){
        u8_CurrentSystemStatus |= 0x10;
    }
    if(gb_power_supply_ok){
        u8_CurrentSystemStatus |= 0x08;
    }
    if(gb_detinationActive)
    {
        u8_CurrentSystemStatus |= 0x04;
    }
    if(gb_sensor_ok)
    {
        u8_CurrentSystemStatus |= 0x02;
    }
    if(gb_sqb_ok)
    {
        u8_CurrentSystemStatus |= 0x01;
    }

    uint8_t ix = 0;
    au8_TxMessageBuffer[ix++] = STATUS_FRAME;  //sqib
    au8_TxMessageBuffer[ix++] = 0xE7;  //sqib
    au8_TxMessageBuffer[ix++] = 0x01;  //sqib

    au8_TxMessageBuffer[ix++] = (gb_sqb_ok);  //sqib
    au8_TxMessageBuffer[ix++] = (gb_sensor_ok); //sensor
    au8_TxMessageBuffer[ix++] = (gb_detinationActive); //fire hazzard
    au8_TxMessageBuffer[ix++] = (gb_power_supply_ok); // Power Okay/fail
    au8_TxMessageBuffer[ix++] = (gb_poweroff == FALSE);
    au8_TxMessageBuffer[ix++] = (gb_BatteryReadinDisable == DISABLE_BATTERY_STATUS);

    volatile uint16_t batteryVoltage = scanValues.battery;
    batteryVoltage = ((batteryVoltage * 3300)/4096) * 10 * 1.045f;
    au8_TxMessageBuffer[ix++] = (uint8_t)(batteryVoltage >> 8); //battery voltage
    au8_TxMessageBuffer[ix++] = (uint8_t)batteryVoltage;

    au8_TxMessageBuffer[ix++] = (uint8_t)(scanValues.sensor_value >> 8);
    au8_TxMessageBuffer[ix++] = (uint8_t)scanValues.sensor_value;

    au8_TxMessageBuffer[ix++] = (uint8_t)(scanValues.squib >> 8);
    au8_TxMessageBuffer[ix++] = (uint8_t)scanValues.squib;

    au8_TxMessageBuffer[ix++] = (gb_BtnManualOverride); //manually detinated

    if(u8_CurrentSystemStatus != u8_PreviousSystemStatus){
        u8_comNoOfAttempts = 0;
    }
   if(isForce || u8_comNoOfAttempts < 3)
    {
        u8_PreviousSystemStatus = u8_CurrentSystemStatus;
        err = Print_User_Message_Terminal(au8_TxMessageBuffer, sizeof(au8_TxMessageBuffer));
        //err = Print_User_Message_Terminal((uint8_t*)"\r\nRiya Priya\r\n");
        ++u8_comNoOfAttempts;
    }
   secCounter = 0;
    return  err;
}

void processReceivedPacket(){
    if(mb_dataReceived){

        if( (mau8_receiverBuffer[COMMAND_TYPE_INDEX] == START_FRAME || mau8_receiverBuffer[COMMAND_TYPE_INDEX] == STATUS_FRAME)
                && mau8_receiverBuffer[SUB_COMMAND_TYPE_INDEX] == GET_STATUS_COMMAND){
            COMM_Send_Message(TRUE);
        }else if(mau8_receiverBuffer[COMMAND_TYPE_INDEX] == START_FRAME){
            uint8_t au8_TxMessageBuffer[] =
            {
             mau8_receiverBuffer[COMMAND_TYPE_INDEX] ,
             mau8_receiverBuffer[SUB_COMMAND_TYPE_INDEX] ,
             mau8_receiverBuffer[COMMAND_BYTE_INDEX],
             LINE_FEED_ASCII
            };
            switch(mau8_receiverBuffer[COMMAND_BYTE_INDEX]){
//                case POWER_OFF_COMMAND:
//                    gb_poweroff = TRUE;          //toggle silence flag
//                    mu8_PowerOnOffCounter = 0;
//                    Test_Key_Operation();
//                    break;
//                case POWER_ON_COMMAND:
//                    gb_poweroff = FALSE;          //toggle silence flag
//                    mu8_PowerOnOffCounter = 0;
//                    Test_Key_Operation();
//                    break;
                case BOARD_RESET_COMMAND:
                    Reset_Key_Operation();
                    break;
                case BOARD_TEST_COMMAND:
                    Test_Key_Operation();
                    break;
                case MANUAL_SQB_COMMAND:
                    gb_BtnManualOverride = TRUE;
                    gb_start_ManualOverride_Buzzer = TRUE;
                    break;
                case BATTERY_ENABLE_COMMAND:
                    if(gb_BatteryReadinDisable == DISABLE_BATTERY_STATUS){
                        gb_BatteryReadinDisable = 0;
//                        flash_write(&gb_BatteryReadinDisable, 0, sizeof(gb_BatteryReadinDisable));
                    }
                    break;
                case BATTERY_DISABLE_COMMAND:
                    if(gb_BatteryReadinDisable != DISABLE_BATTERY_STATUS){
                        gb_BatteryReadinDisable = DISABLE_BATTERY_STATUS;
//                        flash_write(&gb_BatteryReadinDisable, 0, sizeof(gb_BatteryReadinDisable));

                    }
                    break;
            }
            Print_User_Message_Terminal(au8_TxMessageBuffer, sizeof(au8_TxMessageBuffer));
        }
        memset(mau8_receiverBuffer, 0, sizeof(mau8_receiverBuffer));

        mb_dataReceived = FALSE;
        secCounter = 0;
    }
}

/*========================================================= End of File ===============================================================*/
