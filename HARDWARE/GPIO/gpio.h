/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     gpio.c
  * @author   scf
  * @version  V1.00
  * @date     2021-08-10
  * @brief    gpio head file.
  ******************************************************************************
  * @history
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __GPIO_H_
#define __GPIO_H_

#ifdef __cplusplus
 extern "C" {
#endif  /* __cplusplus */

/* INCLUDES ----------------------------------------------------------------- */
#include "stm32f10x.h"
#include "sys.h"
#include "Global.h"
#include "CommonDefine.h"


/** 
 * @addtogroup gpio
 * @{
 */

/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */
#define OFF		0
#define ON		1

//input IO
#define GPIO_IN1	PBin(4)	//P-CHG-A，positive charge relay auxiliary point.
#define GPIO_IN2	PBin(7)	//N-CHG-A, negtive...
#define GPIO_IN3	PBin(8)	//P-DIS-A，positive discharge relay auxiliary point.
#define GPIO_IN4	PBin(9)	//N-DIS-A,
#define GPIO_IN5	PEin(0)	//CNT,断路器辅助触点
#define GPIO_IN6	PEin(1)	//WZ_G 万转开关 断开
#define GPIO_IN7	PEin(2)	//WZ_K 万转开关 闭合
#define GPIO_IN8	PEin(3)	//EPO,
#define GPIO_IN9	PEin(4)	//FIRE
#define GPIO_IN10	PEin(5)	//ISO,
#define GPIO_IN11	PEin(6)	//BAK1
#define GPIO_IN12	PCin(13)//BAK2
#define GPIO_IN13	PAin(3) //BAL_OV 均衡母线过压

//output IO
#define GPIO_EN1	PEout(13)	//P_CHG_V
#define GPIO_EN2	PEout(14)	//N_CHG_V
#define GPIO_EN3	PEout(15)	//P_DIS_V
#define GPIO_EN4	PBout(10)	//N_DIS_V
#define GPIO_EN5	PBout(11)	//PRE_DIS_V
#define GPIO_EN6	PBout(12)	//TRG, trip
#define GPIO_EN7	PBout(13)	//HEAT
#define GPIO_EN8	PBout(14)	//BAL, balance power switch
#define GPIO_EN9	PBout(15)	//OUT1, dry out1
#define GPIO_EN10	PDout(11)	//OUT1, dry out2
#define GPIO_EN11	PDout(12)	//BEEP,
#define GPIO_EN12	PDout(13)	//OUT12
#define GPIO_EN13	PDout(15)	//OUT13
#define GPIO_EN14	PDout(14)	//AUX_PWR

//TD321S485, when CON == 0:send; ==1:receive.
#define UART2_485_SND_EN()	(PDout(4) = 0)	//485 send enable
#define UART2_485_SND_DIS()	(PDout(4) = 1)	//485 send disenable
	
#define UART3_485_SND_EN()	(PDout(10)= 0)	//485 send enable
#define UART3_485_SND_DIS()	(PDout(10)= 1)	//485 send disenable
	
#define UART4_485_SND_EN()	(PAout(15)= 0)	//485 send enable
#define UART4_485_SND_DIS()	(PAout(15)= 1)	//485 send disenable
	
#define UART5_485_SND_EN()	(PDout(3) = 0)	//485 send enable
#define UART5_485_SND_DIS()	(PDout(3) = 1)	//485 send disenable

#define	GPIO_LED_WORK(Val)	(PBout(2) = Val)	//work led.

//for user	
#define  CHG_RELAY_POS(Val)	(GPIO_EN1 = Val) //P_CHG_V, charge relay postive
#define  CHG_RELAY_NEG(Val)	(GPIO_EN2 = Val) //N_CHG_V, charge relay negtive
#define  DIS_RELAY_POS(Val)	(GPIO_EN3 = Val) //P_DIS_V
#define  DIS_RELAY_NEG(Val)	(GPIO_EN4 = Val) //N_DIS_V	

#define  PRE_CHARGE(Val)	(GPIO_EN5 = Val) //PRE_DIS_V	

#define  TRIP_CTRL(Val)		(GPIO_EN6 = Val) //TRG, trip//脱扣
#define  HEAT_CTRL(Val)		(GPIO_EN7 = Val) //HEAT
#define  BAL_POWER(Val)		(GPIO_EN8 = Val) //BAL, balance power switch
#define  DRY_OUT1(Val)		(GPIO_EN9 = Val) //OUT1, dry out1
#define  DRY_OUT2(Val)		(GPIO_EN10 = Val) //OUT1, dry out2
#define  BEEP_CTRL(Val)		(GPIO_EN11 = Val) //0)////BEEP,0)////
#define  OUT12(Val)			  (GPIO_EN12 = Val) //OUT12
#define  OUT13(Val)			  (GPIO_EN13 = Val) //OUT13
#define  SYS_POWER(Val)		(GPIO_EN14 = (!Val)) //AUX_PWR

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */

/* GLOBAL FUNCTIONS --------------------------------------------------------- */
void GPIOInit(void); 
void GPIO_InputDetect(void);
void GPIO_SetOutRelay(u8 id, u8 val);
void GPIO_LedWork(void);

void GPIO_DisRlyOn(void);	//合放电继电器
void GPIO_PosDisRlyOn(void);//合 正 放电继电器
void GPIO_NegDisRlyOn(void);//合 负 放电继电器

void GPIO_DisRlyOff(void);	//断开放电继电器

void GPIO_ChgRlyOn(void);	//合充电继电器
void GPIO_PosChgRlyOn(void);//合 正 充电继电器
void GPIO_NegChgRlyOn(void);//合 负 充电继电器

void GPIO_ChgRlyOff(void);	//断开充电继电器
void GPIO_PosChgRlyOff(void);//断开Pos充电继电器
void GPIO_NegChgRlyOff(void);//断开Neg充电继电器

void GPIO_PreDisRlyOn(void);	//合预放电继电器
void GPIO_PreDisRlyOff(void);	//断开预放电继电器

void GRES_Run_Ctrl(u16 IO_val);
void GRES_Alm_Ctrl(u16 IO_val);

void GPIO_Test(u16 IO_val);//

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */



#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* __GPIO_H_ */

/**
 * @}
 */

/***************************** END OF FILE ************************************/
