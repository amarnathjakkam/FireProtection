/*	श्री राजाराम जी
**************************************************************************************************************************************
										COPYRIGHTS(C)	VINOD R. MISHRA		2022
						PUBLISHED IN ONLY A LIMITED, COPYRIGHTS SENSE AND ALL RIGHTS RESERVED, 
									INCLUDING TRADE SECRETE RIGHTS, ARE RESERVED
				
	Project:	FireProtection
	File:		Comm_Iot.h			2 नव॰ 2022			9:07:44 अपराह्न
	Path:		/FireProtection/src/Comm_Iot.h
	Author:

	Functions:	This file implements event queue functionality to put the event and get the event from the ISR as well as from the				
				background. To avoid reentrancy issue seperate functions are provided for background and foreground event logging.
				
				
				
				
	Revision 1.1	2 नव॰ 2022		9:07:44 अपराह्न
				Build 0 Check in				
****************************************************************************************************************************************/

#ifndef COMM_IOT_H_
#define COMM_IOT_H_


/***************************************************************************************************************************************
*	Include Files	*/

/***************************************************************************************************************************************
*	Global Constant Macro Definitions 	*/

/***************************************************************************************************************************************
*	Global Function Macro Definitions 	*/

/***************************************************************************************************************************************
*	Global Enumerated Data Types Definitions 	*/

/***************************************************************************************************************************************
*	Global Data Types Definitions 	*/

/***************************************************************************************************************************************
*	Global Data Decelerations 	*/

/***************************************************************************************************************************************
*	Global Function Definitions 	*/
fsp_err_t   COMM_Initialize_Iot_Uart(void);
fsp_err_t   COMM_Send_Message(uint8_t isForce);



#endif /* COMM_IOT_H_ */
/*========================================================= End of File ===============================================================*/
