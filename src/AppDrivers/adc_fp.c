/**********************************************************************************************************************************//**
 * File Name:   adc_fp.c
 *
 * Created on:  14 अग॰ 2022
 * Author:      VINOD R. MISHRA
 * Description: This file contains ADC functions
 **************************************************************************************************************************************/

/*********************************************************************************************************************************
*   module include files
*
***********************************************************************************************************************************/
#include "adc_fp.h"
#include "common_utils.h"
#include "UserApp/app_process_fp.h"


/*********************************************************************************************************************************
*   module constant macro definitions
*
***********************************************************************************************************************************/
#define ADCER_REGISTER  (*(volatile uint16_t*) 0x4005C00E)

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

/*********************************************************************************************************************************
*   module function definitions
*
***********************************************************************************************************************************/



/************************************************************************************************************************************
 * @brief       This function start scanning the ADC module
 * @param[IN]   None
 * @retval      FSP_SUCCESS;    Upon successful put conversion result in g_sensor_data and keyData
 * @return      Any Other Error code apart from FSP_SUCCES  Unsuccessful open or configure
 ***********************************************************************************************************************************/
fsp_err_t   adc_scan_start(analog_value_t *inputPara)
{
    fsp_err_t   err = FSP_SUCCESS;
    adc_status_t    status;
    uint8_t averageCount = 0;
    memset(inputPara, 0, sizeof(analog_value_t));


    do{
        // start ADC scan
        err = R_ADC_ScanStart(&g_adc0_ctrl);
        if(FSP_SUCCESS != err)
        {
            // report scan failure message
            return  err;
        }

        // wait for conversion to complete
        status.state = ADC_STATE_SCAN_IN_PROGRESS;
        while(ADC_STATE_SCAN_IN_PROGRESS == status.state)   (void)R_ADC_StatusGet(&g_adc0_ctrl, &status);

        uint16_t    adcResult = 0U;

        // read result from sensor 1
        err = R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_10, &adcResult);
        if(33000u < adcResult)
        {
            adcResult = 0u;                                             // To suppress negative bounce in the input signal
        }
        inputPara->sensor_value += adcResult;

        // read ADC results from keys
        adcResult = 0U;
        err = R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_5, &adcResult);
        if(33000u < adcResult)
        {
            adcResult = 0u;                                             // To suppress negative bounce in the input signal
        }
        inputPara->key_value += adcResult;

        // read SQUIB value
        adcResult = 0U;
        err = R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_7, &adcResult);
        if(33000u < adcResult)
        {
            adcResult = 0u;                                             // To suppress negative bounce in the input signal
        }
        inputPara ->squib += adcResult;

        // read VBAT value
        adcResult = 0U;
        err = R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_6, &adcResult);
        if(33000u < adcResult)
        {
            adcResult = 0u;                                             // To suppress negative bounce in the input signal
        }
        inputPara ->battery += adcResult;
        ++averageCount;
    }while(averageCount < 10);


    inputPara->sensor_value = inputPara->sensor_value/10;
    inputPara->key_value = inputPara->key_value/10;
    inputPara->battery = inputPara->battery/10;
    inputPara->squib = inputPara->squib/10;
//    inputPara ->squib = 200;
//    inputPara ->battery = 3300;
//    inputPara ->sensor_value = 0; //2000 -kay
    if(FSP_SUCCESS != err)
    {
       // report read failure message
       return  err;
    }

    return err;
}




/************************************************************************************************************************************
 * @brief       This function open the ADC and configures the channels
 * @param[IN]   None
 * @retval      FSP_SUCCESS                  Upon successful open,configure adc, on success or calibrate
 * @return      Any Other Error code apart from FSP_SUCCES  Unsuccessful open or configure
 ***********************************************************************************************************************************/
fsp_err_t   open_adc_module(void)
{
    fsp_err_t   err = FSP_SUCCESS;
    adc_status_t    status;

    // Initialize ADC module
    err = R_ADC_Open(&g_adc0_ctrl, &g_adc0_cfg);
    if(FSP_SUCCESS != err)
    {
        // report failure message
        return  err;
    }

    /* Configure ADC scan parameters */
    err = R_ADC_ScanCfg(&g_adc0_ctrl, &g_adc0_channel_cfg);
    if(FSP_SUCCESS != err)
    {
        // ADC failure message
        return  err;
    }

    // Enable data inversion of odd numbered channels
    //ADCER_REGISTER |= (1 << 14);


    err = R_ADC_Calibrate(&g_adc0_ctrl, NULL);
    status.state = ADC_STATE_SCAN_IN_PROGRESS;
    while(ADC_STATE_SCAN_IN_PROGRESS == status.state)   (void)R_ADC_StatusGet(&g_adc0_ctrl, &status);

    return  err;
}



/************************************************************************************************************************************
 * @brief       This function close the adc driver and Handle the return closing API error, to the Application.
 * @param[IN]   None
 * @retval      None
 * @return      None
 ***********************************************************************************************************************************/
void    close_adc_module(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    /* Close ADC driver */
    err = R_ADC_Close(&g_adc0_ctrl);
    if(FSP_SUCCESS != err)                  // Handle the error
    {
        // ADC failure message
    }

}



/*********************************************End of File******************************************************************/
