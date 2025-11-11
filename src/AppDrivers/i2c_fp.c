/**********************************************************************************************************************************//**
 * File Name:   i2cr_fp.c
 *
 * Created on:  23 अग॰ 2022
 * Author:      VINOD R. MISHRA
 * Description: This file contains i2c functions
 **************************************************************************************************************************************/
#include "common_utils.h"
#include "i2c_fp.h"

#define IIC_MASTER_PRV_SCL_SDA_NOT_DRIVEN           (0x1FU)
#define IIC_MASTER_ICCR1_ICE_BIT_MASK               (0x80)
#define IIC_MASTER_ICCR1_IICRST_BIT_MASK            (0x40)


static  volatile    i2c_master_event_t  g_i2c_callback_event;


static  void    Recover_I2c_Lock(void);



/*****************************************************************************************************************
 * @brief       Initialize i2c module in fast mode.
 * @param[in]   None     i2c instance control structure
 * @param[in]   None     i2c instance Configuration structure
 * @param[in]   None
 * @retval      FSP_SUCCESS     Upon successful open of timer.
 * @retval      Any Other Error code apart from FSP_SUCCES on Unsuccessful open .
 ****************************************************************************************************************/

fsp_err_t   open_i2c_module(void)
{
    fsp_err_t   err = FSP_SUCCESS;

    // Open I2C module
    err = R_IIC_MASTER_Open(&g_i2c_master0_ctrl, &g_i2c_master0_cfg);

    return  err;
}



/*****************************************************************************************************************
 * @brief       This will write command to i2c device.
 * @param[in]   None
 * @param[in]   None
 * @param[in]   None
 * @retval      FSP_SUCCESS     Upon successful open of timer.
 * @retval      Any Other Error code apart from FSP_SUCCES on Unsuccessful open .
 ****************************************************************************************************************/

void    OLED_Write_Command(uint8_t reg, uint8_t data)
{
#ifdef ENABLE_OLED_DISPLAY
    uint8_t tx_buf[2];
    uint32_t    timeout_ms = 50;

    tx_buf[0] = reg;
    tx_buf[1] = data;

    /* Send data to I2C slave */
    g_i2c_callback_event = I2C_MASTER_EVENT_ABORTED;
    (void)R_IIC_MASTER_Write(&g_i2c_master0_ctrl, &tx_buf[0], 2, false);

    /* Block until callback trigger */
    while((I2C_MASTER_EVENT_TX_COMPLETE != g_i2c_callback_event) && timeout_ms)
    {
        R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
        timeout_ms--;
    }
    if(I2C_MASTER_EVENT_ABORTED == g_i2c_callback_event)
    {
        Recover_I2c_Lock();

     /*   while(TRUE)
        {
            (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_HIGH);
            R_BSP_SoftwareDelay(200U, BSP_DELAY_UNITS_MILLISECONDS);
            (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
            R_BSP_SoftwareDelay(200U, BSP_DELAY_UNITS_MILLISECONDS);
        }*/
    }
#endif
}






/*************************************************************************************************************************
* File Name:   OLED_WriteMulti
* Description: This function will write data on OLED display
*
*************************************************************************************************************************/

void    OLED_WriteMulti(uint8_t reg, uint8_t* data, uint8_t count)
{
#ifdef ENABLE_OLED_DISPLAY
   uint8_t timeout_ms, tx_buf[164];

   timeout_ms = 200;
   tx_buf[0] = reg;
   for(uint8_t i = 0; i < count; i++)
   {
       tx_buf[i+1] = data[i];
   }

   /* Send data to I2C slave */
   g_i2c_callback_event = I2C_MASTER_EVENT_ABORTED;
   (void)R_IIC_MASTER_Write(&g_i2c_master0_ctrl, &tx_buf[0], (uint32_t)count+1, false);

   /* Block until callback trigger */
   while((I2C_MASTER_EVENT_TX_COMPLETE != g_i2c_callback_event) && timeout_ms)
   {
       R_BSP_SoftwareDelay(1U, BSP_DELAY_UNITS_MILLISECONDS);
       timeout_ms--;
   }
   if(I2C_MASTER_EVENT_ABORTED == g_i2c_callback_event)
   {
       Recover_I2c_Lock();
       /*while(TRUE)
       {
           (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_HIGH);
           R_BSP_SoftwareDelay(200U, BSP_DELAY_UNITS_MILLISECONDS);
           (void)R_IOPORT_PinWrite(&g_ioport_ctrl, SENSOR_NOK_LED, BSP_IO_LEVEL_LOW);
           R_BSP_SoftwareDelay(200U, BSP_DELAY_UNITS_MILLISECONDS);
       }*/
   }
#endif
}



/*****************************************************************************************************************
 *  @brief      User defined I2C callback
 *  @param[in]  p_args  updates I2C event.
 *  @retval     None
 ****************************************************************************************************************/

void i2c_user_callback(i2c_master_callback_args_t *p_args)
{
    g_i2c_callback_event = p_args ->event;
}


/*******************************************************************************************************************
    Routine:            Recover_I2c_Lock
    Description:        This routine will be called when timeout occured ducting I2C event. This will reset I2C
                        controller.
    Inputs:             None
    Outputs:            None
    Return:             None
    Globals Modified:   None
    Globals Referenced: None
********************************************************************************************************************/
static  void    Recover_I2c_Lock(void)
{
     R_BSP_SoftwareDelay(100u, BSP_DELAY_UNITS_MILLISECONDS);
     open_i2c_module();
}






/*===================================================== End of File =========================================================*/
