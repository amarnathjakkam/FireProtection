/**********************************************************************************************************************************//**
                COPYRIGHT  ETIKALA RAJESH 2025

   PUBLISHED IN ONLY A LIMITED, COPYRIGHT SENSE AND ALL RIGHTS, INCLUDING
                      TRADE SECRET RIGHTS, ARE RESERVED

   Project      :   Fire Protection Unit
   File         :   timer_fp.h
   Author       :   VINOD R. MISHRA
   Functions    :   None






    Version History:

    Revision    1.1 22/09/22    1:25p
    Basic code integration

 **************************************************************************************************************************************/

#ifndef TIMER_FP_H_
#define TIMER_FP_H_

#define GTP_MSEC_PER_SEC    (1000)

#define POWERFAIL_RESTORE_CONFIRMATION  5
#define ENABLE_PWM_BUZZER               1

extern  bool    gb_displayToggle;
extern  bool    gb_startSecoundTick;
extern  bool    gb_startMinuteTick;
extern uint32_t volatile gu32_10msCounterTick;

extern  bool    volatile    gb_DisplaySupply;
extern  uint8_t volatile    gu8_countSecound;
extern  uint8_t volatile    gu8_minuteCounter;
extern uint8_t volatile    gu8_powerfailConfirmation, gu8_powerOnConfirmation;
void    EVT_Systick_Initialize(uint32_t u32_ticks);



#endif /* TIMER_FP_H_ */

/*====================================================== End of File ===========================================================*/
