/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     gpio.c
  * @author   scf
  * @version  V1.00
  * @date     2021-08-10
  * @brief    gpio initialization/input io detection.
  ******************************************************************************
  * @history
  */

/* INCLUDES ----------------------------------------------------------------- */
#include "stm32f10x.h"
#include "stm32lib.h"
#include "gpio.h"
#include "timer.h"
#include "main.h"
#include "delay.h"	
#include "Global.h"
#include "Parallel.h"

/** 
 * @defgroup gpio
 * @brief gpio initialization/input io detection.
 * @{
 */

/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */

/* GLOBAL FUNCTIONS --------------------------------------------------------- */

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */



void GPIOInit(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB| RCC_APB2Periph_GPIOC| RCC_APB2Periph_GPIOD| RCC_APB2Periph_GPIOE, ENABLE);	//先使能端口时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);		//使能复用时钟	
	GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);	//SWD模式->释放PA15、PB3、PB4引脚	

//	PA输入端口配置
	//PA3--IN  for dectect balance OV. 
//	PA输出端口配置
	//PA15--URT4_EN
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			//上拉输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz		
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//根据设定参数配置GPIO
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;		//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz	
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//根据设定参数配置GPIO
//	GPIO_ResetBits(GPIOA, GPIO_Pin_All);//拉低	
	
	//	PB输入端口配置
	//PB4--IN1
	//PB7--IN2
	//PB8--IN3
	//PB9--IN4
	//	PB输出端口配置
	//PB2 --BOOT1, 用于 work led
	//PB10--EN4
	//PB11--EN5
	//PB12--EN6
	//PB13--EN7
	//PB14--EN8
	//PB15--EN9
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			//上拉输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz		
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//根据设定参数配置GPIO

    GPIO_InitStructure.GPIO_Pin =   GPIO_Pin_2  | GPIO_Pin_10 | GPIO_Pin_11 
								  | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;		//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz	
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//根据设定参数配置GPIO
//	GPIO_ResetBits(GPIOB, GPIO_Pin_All);//拉低	


	//	PC输入端口配置
	//PC13--IN12
	//	PC输出端口配置
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			//上拉输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz		
	GPIO_Init(GPIOC, &GPIO_InitStructure);					//根据设定参数配置GPIO
	
//	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;	
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;		//推挽输出
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz	
//	GPIO_Init(GPIOC, &GPIO_InitStructure);					//根据设定参数配置GPIO
//	GPIO_ResetBits(GPIOC, GPIO_Pin_All);//拉低	
	
	//	PD输出端口配置
	//PD3--URT5_EN
	//PD4--URT2_EN
	//PD10--URT3_EN
	//PD11--EN10
	//PD12--EN11
	//PD13--EN12
	//PD14--EN13
	//PD15--EN14
//	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_9;			
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;////GPIO_Mode_IPU;			//下拉输入
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz		
//	GPIO_Init(GPIOD, &GPIO_InitStructure);					//根据设定参数配置GPIO
	
	GPIO_InitStructure.GPIO_Pin =   GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_10 | GPIO_Pin_11
								  | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;		//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz	
	GPIO_Init(GPIOD, &GPIO_InitStructure);					//根据设定参数配置GPIO
//	GPIO_ResetBits(GPIOD, GPIO_Pin_All);//拉低	

	//	PE输入端口配置
	//PE0--IN5
	//PE1--IN6
	//PE2--IN7
	//PE3--IN8
	//PE4--IN9
	//PE5--IN10
	//PE6--IN11
	//PE10--FLASH_MISO
	//	PE输出端口配置
	//PE7--FLASH_MOSI
	//PE8--FLASH_CLK
	//PE9--FLASH_CE
	//PE13--EN1
	//PE14--EN2
	//PE15--EN3
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3
								 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_10; 	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			//上拉输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz		
	GPIO_Init(GPIOE, &GPIO_InitStructure);					//根据设定参数配置GPIO
	
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9
								 | GPIO_Pin_13| GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;		//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		//速度50MHz	
	GPIO_Init(GPIOE, &GPIO_InitStructure);					//根据设定参数配置GPIO
//	GPIO_ResetBits(GPIOE, GPIO_Pin_All);//拉低		
//	GPIO_SetBits(GPIOE, GPIO_Pin_1 | GPIO_Pin_2);

	CHG_RELAY_POS(OFF); //P_CHG_V, charge relay postive
	CHG_RELAY_NEG(OFF); //N_CHG_V, charge relay negtive
	DIS_RELAY_POS(OFF); //P_DIS_V
	DIS_RELAY_NEG(OFF); //N_DIS_V	

	PRE_CHARGE(OFF);	//PRE_DIS_V	

	TRIP_CTRL(OFF);		//TRG, trip//脱扣
	HEAT_CTRL(OFF);		//HEAT
	BAL_POWER(ON);//(OFF);		//BAL, balance power switch
	DRY_OUT1(OFF);		//OUT1, dry out1
	DRY_OUT2(OFF);		//OUT1, dry out2
	
	GPIO_LED_WORK(0);//运行灯灭
	////	
//	CHG_RELAY_POS(ON); //P_CHG_V, charge relay postive
//	CHG_RELAY_NEG(ON); //N_CHG_V, charge relay negtive
//	DIS_RELAY_POS(ON); //P_DIS_V
//	DIS_RELAY_NEG(ON); //N_DIS_V	

//	PRE_CHARGE(ON);	//PRE_DIS_V	

//	TRIP_CTRL(ON);		//TRG, trip
//	HEAT_CTRL(ON);		//HEAT
//	BAL_POWER(ON);		//BAL, balance power switch
//	DRY_OUT1(ON);		//OUT1, dry out1
//	DRY_OUT2(ON);		//OUT1, dry out2
//	BEEP_CTRL(ON);		//BEEP,
//	delay_ms(500);
	////
	
	BEEP_CTRL(OFF);		//BEEP,

	SYS_POWER(ON);		//AUX_PWR
	
	
////	SYS_POWER(OFF);		//AUX_PWR
//	HEAT_CTRL(ON);		//HEAT//for start balance power.
	
	UART2_485_SND_DIS();//485 send disenable
	UART3_485_SND_DIS();//485 send disenable
	UART4_485_SND_DIS();//485 send disenable
	UART5_485_SND_DIS();//485 send disenable

}


/**
 * @brief  Input IO detect
 * @param  None
 * @return None
 * @retval None
 */
void GPIO_InputDetect(void)
{
	static u32  s_u32Time = 0;
	static u8 s_u8Cnt[26] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	                         0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
							 0, 0, 0, 0, 0, 0};

	if(Timer_GetMsDif(s_u32Time, Timer_GetMs()) < 10) {
		return;
	}
	s_u32Time = Timer_GetMs();
	
	//P-CHG-A，positive charge relay auxiliary point.
	if(GPIO_IN1 == 0) {
		s_u8Cnt[0]++;
		s_u8Cnt[1] = 0;
		if(s_u8Cnt[0] >= 6) {
			s_u8Cnt[0] = 0;
			g_Data.Sys.RelaySta |= CHG_CONTACT1_STA;//press KEY_IN()
		}
	} else {
		s_u8Cnt[0] = 0;
		s_u8Cnt[1]++;
		if(s_u8Cnt[1] >= 6) {
			s_u8Cnt[1] = 0;
			g_Data.Sys.RelaySta &= ~CHG_CONTACT1_STA; //release
		}
	}
	
	//N-CHG-A, negtive...
	if(GPIO_IN2 == 0) {
		s_u8Cnt[2]++;
		s_u8Cnt[3] = 0;
		if(s_u8Cnt[2] >= 6) {
			s_u8Cnt[2] = 0;
			g_Data.Sys.RelaySta |= CHG_CONTACT2_STA;//
		}
	} else {
		s_u8Cnt[2] = 0;
		s_u8Cnt[3]++;
		if(s_u8Cnt[3] >= 6) {
			s_u8Cnt[3] = 0;
			g_Data.Sys.RelaySta &= ~CHG_CONTACT2_STA; //
		}
	}
	
	//P-DIS-A，positive discharge relay auxiliary point.
	if(GPIO_IN3 == 0) {
		s_u8Cnt[4]++;
		s_u8Cnt[5] = 0;
		if(s_u8Cnt[4] >= 6) {
			s_u8Cnt[4] = 0;
			g_Data.Sys.RelaySta |= DIS_CHG_CONTACT1_STA;//
		}
	} else {
		s_u8Cnt[4] = 0;
		s_u8Cnt[5]++;
		if(s_u8Cnt[5] >= 6) {
			s_u8Cnt[5] = 0;
			g_Data.Sys.RelaySta &= ~DIS_CHG_CONTACT1_STA; //
		}
	}
	
	//N-DIS-A,
	if(GPIO_IN4 == 0) {
		s_u8Cnt[6]++;
		s_u8Cnt[7] = 0;
		if(s_u8Cnt[6] >= 6) {
			s_u8Cnt[6] = 0;
			g_Data.Sys.RelaySta |= DIS_CHG_CONTACT2_STA;//
		}
	} else {
		s_u8Cnt[6] = 0;
		s_u8Cnt[7]++;
		if(s_u8Cnt[7] >= 6) {
			s_u8Cnt[7] = 0;
			g_Data.Sys.RelaySta &= ~DIS_CHG_CONTACT2_STA; //
		}
	}
	
	//CNT,断路器辅助触点
	if(GPIO_IN5 == 0) {
		s_u8Cnt[8]++;
		s_u8Cnt[9] = 0;
		if(s_u8Cnt[8] >= 3) {
			s_u8Cnt[8] = 0;
//			if(!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH)) {
//			//设置一个标志位
//			BMS_Switch_Off = 1 ; //表示万转关闭状态
//			}
			if(!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH)){
					  g_ParallelLimitEvt.ForceCalcLimit = 1;
            g_ParallelLimitEvt.Reason = 1;  // 断路器断开
			}
			g_Data.Sys.RelaySta |= BMS_BREAKER_SWITCH;//
		}
	} else {
		s_u8Cnt[8] = 0;
		s_u8Cnt[9]++;
		if(s_u8Cnt[9] >= 3) {
			s_u8Cnt[9] = 0;
			g_Data.Sys.RelaySta &= ~BMS_BREAKER_SWITCH; //
			
		}
	}
	
	//WZ_G, 万转开关 断开
	if(GPIO_IN6 == 0) {
		s_u8Cnt[10]++;
		s_u8Cnt[11] = 0;
		if(s_u8Cnt[10] >= 3) {
			s_u8Cnt[10] = 0;
			g_Data.Flags.ManualOffLatched = 1;     //新增：锁存关机请求    lsy20261114
			//只在第一次检测到断开时触发,因为发送完成后会把 BMS_Switch_Off 清零。如果没有这个判断，万转开关一直处于断开位置时，GPIO 检测函数会每隔约 50 ms 再次将其设置为 1，导致重复发送。
//			if(!(g_Data.Sys.RelaySta & BMS_MANUAL_SWITCH_OFF)) {
//			//设置一个标志位
//			BMS_Switch_Off = 1 ; //表示万转关闭状态
//			}
			if(!(g_Data.Sys.RelaySta & BMS_MANUAL_SWITCH_OFF)){
					g_ParallelLimitEvt.ForceCalcLimit = 1;
					g_ParallelLimitEvt.Reason = 2;  // 万转开关断开
			}
		  g_Data.Sys.RelaySta |= BMS_MANUAL_SWITCH_OFF;
	
		}
	} else {
		s_u8Cnt[10] = 0;
		s_u8Cnt[11]++;
		if(s_u8Cnt[11] >= 3) {
			s_u8Cnt[11] = 0;
			g_Data.Sys.RelaySta &= ~BMS_MANUAL_SWITCH_OFF; //
		
		}
	}
	
	//WZ_K 万转开关 闭合
	if(GPIO_IN7 == 0) {
		s_u8Cnt[12]++;
		s_u8Cnt[13] = 0;
		if(s_u8Cnt[12] >= 5) {
			s_u8Cnt[12] = 0;
			g_Data.Sys.RelaySta |= BMS_MANUAL_SWITCH_ON;//
			
		}
	} else {
		s_u8Cnt[12] = 0;
		s_u8Cnt[13]++;
		if(s_u8Cnt[13] >= 5) {
			s_u8Cnt[13] = 0;
			g_Data.Sys.RelaySta &= ~BMS_MANUAL_SWITCH_ON; //
		}
	}
	
	//EPO,
	if(GPIO_IN8 == g_Para.basic.EpoStatus) {
		s_u8Cnt[14]++;
		s_u8Cnt[15] = 0;
		if(s_u8Cnt[14] >= 5) {
			s_u8Cnt[14] = 0;
			g_Data.Sys.RelaySta |= IN_EPO;//
		}
	} else {
		s_u8Cnt[14] = 0;
		s_u8Cnt[15]++;
		if(s_u8Cnt[15] >= 5) {
			s_u8Cnt[15] = 0;
			g_Data.Sys.RelaySta &= ~IN_EPO; //
		}
	}
	
	//FIRE
	if(GPIO_IN9 == 0) {
		s_u8Cnt[16]++;
		s_u8Cnt[17] = 0;
		if(s_u8Cnt[16] >= 5) {
			s_u8Cnt[16] = 0;
			g_Data.Sys.RelaySta |= IN_FIRE;//
		}
	} else {
		s_u8Cnt[16] = 0;
		s_u8Cnt[17]++;
		if(s_u8Cnt[17] >= 5) {
			s_u8Cnt[17] = 0;
			g_Data.Sys.RelaySta &= ~IN_FIRE; //
		}
	}
	
	//ISO,
	if(GPIO_IN10 == 0) {
		s_u8Cnt[18]++;
		s_u8Cnt[19] = 0;
		if(s_u8Cnt[18] >= 5) {
			s_u8Cnt[18] = 0;
			g_Data.Sys.RelaySta |= IN_ISO;//
		}
	} else {
		s_u8Cnt[18] = 0;
		s_u8Cnt[19]++;
		if(s_u8Cnt[19] >= 5) {
			s_u8Cnt[19] = 0;
			g_Data.Sys.RelaySta &= ~IN_ISO; //
		}
	}
	
	//bak1,
	if(GPIO_IN11 == 0) {
		s_u8Cnt[20]++;
		s_u8Cnt[21] = 0;
		if(s_u8Cnt[20] >= 9) {
			s_u8Cnt[20] = 0;
			g_Data.Sys.RelaySta |= IN_RLY1_STA;//
		}
	} else {
		s_u8Cnt[20] = 0;
		s_u8Cnt[21]++;
		if(s_u8Cnt[21] >= 9) {
			s_u8Cnt[21] = 0;
			g_Data.Sys.RelaySta &= ~IN_RLY1_STA; //
		}
	}
	
	//bak2,
	if(GPIO_IN12 == 0) {
		s_u8Cnt[22]++;
		s_u8Cnt[23] = 0;
		if(s_u8Cnt[22] >= 9) {
			s_u8Cnt[22] = 0;
			g_Data.Sys.RelaySta |= IN_RLY2_STA;//
		}
	} else {
		s_u8Cnt[22] = 0;
		s_u8Cnt[23]++;
		if(s_u8Cnt[23] >= 9) {
			s_u8Cnt[23] = 0;
			g_Data.Sys.RelaySta &= ~IN_RLY2_STA; //
		}
	}
	
	//BAL_OV 均衡母线过压
	if(GPIO_IN13 == 0) {
		s_u8Cnt[24]++;
		s_u8Cnt[25] = 0;
		if(s_u8Cnt[24] >= 5) {
			s_u8Cnt[24] = 0;
			g_Data.Sys.RelaySta |= IN_BAL_OV;//
		}
	} else {
		s_u8Cnt[24] = 0;
		s_u8Cnt[25]++;
		if(s_u8Cnt[25] >= 5) {
			s_u8Cnt[25] = 0;
			g_Data.Sys.RelaySta &= ~IN_BAL_OV; //
		}
	}

}

/**
 * @brief   set out dry point.
 * @param[in]  id: 0-outDry1; 1-outDry2
 * @param[in]  val: 0-OFF; 1-ON
 * @param[out] None
 * @return  None
 */
void GPIO_SetOutRelay(u8 id, u8 val)
{
	switch(id)
	{
		case 1:
			DRY_OUT1(val);
			break;
		case 2:
			DRY_OUT2(val);
			break;
	}
}


/**
 * @brief   //合放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_DisRlyOn(void)
{
	
	if(g_Para.basic.CenterLine)
	{
		DIS_RELAY_POS(ON);
		//DIS_RELAY_NEG(ON);
		
		g_Data.Flags.DischgRlyCtrlPos = 1;
		g_Data.Flags.DischgRlyCtrlNeg = 1;
	}else{
		DIS_RELAY_POS(ON);	
		//DIS_RELAY_NEG(ON); 		//定制更改，普通的数据需要去掉
		g_Data.Flags.DischgRlyCtrlPos = 1;
		g_Data.Flags.DischgRlyCtrlNeg = 1;
	}
}

/**
 * @brief   //合 正 放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_PosDisRlyOn(void)
{
	if(g_Para.basic.CenterLine)
	{
		DIS_RELAY_POS(ON);
		g_Data.Flags.DischgRlyCtrlPos = 1;
	}
}

/**
 * @brief   //合 负 放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_NegDisRlyOn(void)
{
	if(g_Para.basic.CenterLine)
	{
		DIS_RELAY_NEG(ON);
		g_Data.Flags.DischgRlyCtrlNeg = 1;
	}
}

/**		
 * @brief   //断开放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_DisRlyOff(void)
{
	if(g_Para.basic.CenterLine)
	{
		DIS_RELAY_POS(OFF);
		//DIS_RELAY_NEG(OFF);
		
		g_Data.Flags.DischgRlyCtrlPos = 0;
		g_Data.Flags.DischgRlyCtrlNeg = 0;
	}else{
		DIS_RELAY_POS(OFF);
		//DIS_RELAY_NEG(OFF); // 定制的、正常系统去掉 
		g_Data.Flags.DischgRlyCtrlPos = 0;
		g_Data.Flags.DischgRlyCtrlNeg = 0;
	}
}


/**
 * @brief   //合充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_ChgRlyOn(void)
{
	if(g_Para.basic.CenterLine)
	{
		CHG_RELAY_POS(ON);
		CHG_RELAY_NEG(ON);

		g_Data.Flags.ChgRlyCtrlPos = 1;
		g_Data.Flags.ChgRlyCtrlNeg = 1;
	}else{
		CHG_RELAY_POS(ON);
		g_Data.Flags.ChgRlyCtrlPos = 1;	
	}
}

/**
 * @brief   //合 正 充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_PosChgRlyOn(void)
{
	if(g_Para.basic.CenterLine)
	{
		CHG_RELAY_POS(ON);
		g_Data.Flags.ChgRlyCtrlPos = 1;
	}
}

/**
 * @brief   //合 负 充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_NegChgRlyOn(void)
{
	if(g_Para.basic.CenterLine)
	{
		CHG_RELAY_NEG(ON);
		g_Data.Flags.ChgRlyCtrlNeg = 1;
	}
}

/**
 * @brief   //断开充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_ChgRlyOff(void)
{
	if(g_Para.basic.CenterLine)
	{
		CHG_RELAY_POS(OFF);
		CHG_RELAY_NEG(OFF);
		
		g_Data.Flags.ChgRlyCtrlPos = 0;
		g_Data.Flags.ChgRlyCtrlNeg = 0;
	}else{
		CHG_RELAY_POS(OFF);	
		g_Data.Flags.ChgRlyCtrlPos = 0;
	}
}

/**
 * @brief   //断开pos充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_PosChgRlyOff(void)
{
	CHG_RELAY_POS(OFF);
	g_Data.Flags.ChgRlyCtrlPos = 0;
}

/**
 * @brief   //断开Neg充电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_NegChgRlyOff(void)
{
	CHG_RELAY_NEG(OFF);
	g_Data.Flags.ChgRlyCtrlNeg = 0;
}

/**
 * @brief   //合预放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_PreDisRlyOn(void)
{
	PRE_CHARGE(ON);
	
	g_Data.Flags.PreDisChgContactCtrl = 1;
}


/**
 * @brief   //断开预放电继电器
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_PreDisRlyOff(void)
{
	PRE_CHARGE(OFF);
	
	g_Data.Flags.PreDisChgContactCtrl = 0;
}


/**
 * @brief  测试IO
 * @param  IO_val  需要设置的 IO 状态
 * @return None
 */
void GPIO_Test(u16 IO_val)
{
	u16 uTmp;
	u16 uTmp2;

	uTmp	= 0;
	//1-0x0001
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		CHG_RELAY_POS(ON); //P_CHG_V, charge relay postive
	} else {
		CHG_RELAY_POS(OFF); //P_CHG_V, charge relay postive
	}
	//2-0x0002
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		CHG_RELAY_NEG(ON); //N_CHG_V, charge relay negtive
	} else {
		CHG_RELAY_NEG(OFF); //N_CHG_V, charge relay negtive
	}
	//3-0x0004
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		DIS_RELAY_POS(ON); //P_DIS_V
	} else {
		DIS_RELAY_POS(OFF); //P_DIS_V
	}
	//4-0x0008
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		DIS_RELAY_NEG(ON); //N_DIS_V	
	} else {
		DIS_RELAY_NEG(OFF); //N_DIS_V	
	}
	//5-0x0010
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		PRE_CHARGE(ON);	//PRE_DIS_V	
	} else {
		PRE_CHARGE(OFF);	//PRE_DIS_V	
	}
	//6-0x0020
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		TRIP_CTRL(ON);		//TRG, trip//脱扣
	} else {
		TRIP_CTRL(OFF);		//TRG, trip//脱扣
	}
	//7-0x0040
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		HEAT_CTRL(ON);		//HEAT
	} else {
		HEAT_CTRL(OFF);		//HEAT
	}
	//8-0x0080
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		BAL_POWER(ON);//(OFF);		//BAL, balance power switch
	} else {
		BAL_POWER(OFF);//(OFF);		//BAL, balance power switch
	}
	//9-0x0100
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		DRY_OUT1(ON);		//OUT1, dry out1
	} else {
		DRY_OUT1(OFF);		//OUT1, dry out1
	}
	//10-0x0200
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		DRY_OUT2(ON);		//OUT1, dry out2
	} else {
		DRY_OUT2(OFF);		//OUT1, dry out2
	}
	//11-0x0400
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		BEEP_CTRL(ON);
	} else {
		BEEP_CTRL(OFF);
	}
	//12-0x0800
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		OUT12(ON);
	} else {
		OUT12(OFF);
	}
	//13-0x1000
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		OUT13(ON);
	} else {
		OUT13(OFF);
	}
	
	//14-0x2000
	uTmp2	= ( (IO_val >> uTmp) & 0x0001);
	uTmp++;
	if(uTmp2 == 1) {
		SYS_POWER(OFF);
	} else {
		SYS_POWER(ON);
	}

}


//GRES状态指示灯
//使用负充接触器电路控制
void GRES_Run_Ctrl(u16 IO_val)
{
	if(IO_val)
	{
		DIS_RELAY_NEG(ON);

	}else
	{
		DIS_RELAY_NEG(OFF);
	}
}

//GRES故障指示灯
//使用负放接触器电路控制
void GRES_Alm_Ctrl(u16 IO_val)
{
	if(IO_val)
	{
		CHG_RELAY_NEG(ON);

	}else
	{
		CHG_RELAY_NEG(OFF);
	}
}


/**
 * @brief   work led，flash every 1 sec.
 * @param[in]  None
 * @param[out] None
 * @return  None
 */
void GPIO_LedWork(void)
{	
	static u8   s_u8LedVal = 0;
	static u32  s_u32Time = 0;
	
	if(Timer_GetMsDif(s_u32Time, Timer_GetMs()) >= 500)
	{
		s_u32Time = Timer_GetMs();
		
		s_u8LedVal ^= 1;
		GPIO_LED_WORK(s_u8LedVal);
	}
}


/**
 * @}
 */





