/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     main.c
  * @author   scf
  * @version  V1.00
  * @date     2021-08-10
  * @brief    main file.
  ******************************************************************************
  * @history
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H_
#define __MAIN_H_

#ifdef __cplusplus
 extern "C" {
#endif  /* __cplusplus */

/* INCLUDES ----------------------------------------------------------------- */
#include "stm32f10x.h"
#include "CommonDefine.h"
#include "Global.h"
#include "gpio.h"
#include "spi_gpio.h"

////#include "config.h"	  
////#include "upProtocol.h"
////#include "Message.h"

//#include "adc.h"
//#include "spi.h"
//#include "iic.h"
//#include "timer.h"
//#include "can.h"
//#include "samp.h"
//#include "datasave.h"
//#include "check.h"
//#include "alarm.h"
//#include "cancomm.h"
//#include "ml5238.h" 
//#include "bmsctrl.h"
//#include "Incontact.h"
//#include "uart.h"
//#include "pc485.h"
//#include "battcalc.h"
#include "delay.h"
//#include <stdbool.h>
//#include <stdio.h>

/** 
 * @addtogroup main
 * @{
 */

/* MACROS  ------------------------------------------------------------------ */


/* TYPEDEFS ----------------------------------------------------------------- */

typedef struct 
{
	struct tm   	RealTime;	
	ALARM_RECORD_T 	gbyaAlmRecList;
}APP_CTX;

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */
extern APP_CTX g_AppCtx; //应用上下文

/* GLOBAL FUNCTIONS --------------------------------------------------------- */
void GenVersion(void);
void GPIO_GetPackNum(void);
void GPIO_GetCellAh(void);

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* __MAIN_H_ */

/**
 * @}
 */

/***************************** END OF FILE ************************************/

