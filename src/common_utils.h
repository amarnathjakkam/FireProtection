/*********************************************************************************************************************************************//****
 * File Name    :common_utils.h
 *
 * Description  :Contains macros, data structures and functions used common to the Project
 ************************************************************************************************************************************************/

#ifndef COMMON_UTILS_H_
#define COMMON_UTILS_H_


// generic headers
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "hal_data.h"



#define RESET_VALUE         (0x00)
#define LVL_ERR             (1U)            // error conditions
#define FW_VERSION          ("V2.00.00")

#define TRUE                (bool)1
#define FALSE               (bool)0

#define APP_ERR_TRAP(err)   if(err) {__NVIC_SystemReset();}



#endif /* COMMON_UTILS_H_ */
