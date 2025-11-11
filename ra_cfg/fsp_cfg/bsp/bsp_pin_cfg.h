/* generated configuration header file - do not edit */
#ifndef BSP_PIN_CFG_H_
#define BSP_PIN_CFG_H_
#include "r_ioport.h"

/* Common macro for FSP header files. There is also a corresponding FSP_FOOTER macro at the end of this file. */
FSP_HEADER

#define SW_SENSE_ADC (BSP_IO_PORT_00_PIN_10)
#define BATV_ADC (BSP_IO_PORT_00_PIN_11)
#define SQB1_SNS_ADC (BSP_IO_PORT_00_PIN_12)
#define SOLENOID (BSP_IO_PORT_00_PIN_13)
#define FIRE_LED (BSP_IO_PORT_00_PIN_14)
#define SNS1_ADC (BSP_IO_PORT_00_PIN_15)
#define SP3_BUZZER_PWM_OP (BSP_IO_PORT_01_PIN_02)
#define SQB_NOK_LED (BSP_IO_PORT_01_PIN_03)
#define SP1_BUZZER_PWM_OP (BSP_IO_PORT_01_PIN_12)
#define SP2_IP (BSP_IO_PORT_02_PIN_00)
#define POWER_FAIL_LED (BSP_IO_PORT_02_PIN_07)
#define SYSTEM_OK_LED (BSP_IO_PORT_02_PIN_08)
#define MANUAL_OVERRIDE_IP (BSP_IO_PORT_02_PIN_12)
#define HOTER (BSP_IO_PORT_02_PIN_13)
#define BUZZER (BSP_IO_PORT_04_PIN_07)
#define SQB1_EN (BSP_IO_PORT_09_PIN_13)
#define SENSOR_NOK_LED (BSP_IO_PORT_09_PIN_14)

extern const ioport_cfg_t g_bsp_pin_cfg; /* R7FA2E1A52DFJ.pincfg */

void BSP_PinConfigSecurityInit();

/* Common macro for FSP header files. There is also a corresponding FSP_HEADER macro at the top of this file. */
FSP_FOOTER
#endif /* BSP_PIN_CFG_H_ */
