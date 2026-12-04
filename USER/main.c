/*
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

/* INCLUDES ----------------------------------------------------------------- */
#include "main.h"
#include "timer.h"
#include "Modbus.h"
#include "uart.h" 
#include "Touch.h"
#include "can.h"
#include "Pack.h"
#include "Sample.h"
#include "wdg.h"
#include "rtc.h"
#include "Check.h"
#include "Alarm.h"
#include "BattCalc.h"
#include "BmsCtrl.h"
#include "Third.h"
#include "Ins.h"
#include "sdcard.h"


/** 
 * @defgroup main
 * @brief main file
 * @{
 */

/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */
APP_CTX g_AppCtx; //应用上下文
TERMINAL_DATA_T	g_Data;//终端数据
TERMINAL_PARA_T	g_Para;//终端参数
DEVICE_CTRL		g_Ctrl;//控制信息

u8 BMS_Switch_Off;
/* GLOBAL FUNCTIONS --------------------------------------------------------- */

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */
void GlobleInit(void);

/**
 * @brief  main funtiong
 * @param  None
 * @return None
 */
int main(void)
{
//	VECT_TAB_OFFSET-------0x10000		//Bootloader时需将system_stm32f10x.c文件更改此处为0x1000
//	HSE_STARTUP_TIMEOUT	//GD
 	
	GlobleInit();
	
	while(1) 
	{		
		#if (CFG_IWDG_EN)
			IWDG_ReloadCounter();	//watch dog
		#endif
				
		GPIO_LedWork();		//work led
		GPIO_InputDetect();	//detect\ input gpio // 关机，消防，EPO ,水浸，绝缘监测
		SAMP_Process();		//AD sample	  电池电流采样 ，DC侧外侧电压采样 
		Ins_Process();	    //insulation monitor
		MODBUS_Process();	//modbus process 
		fnDataSave();		//data save	
		PACK_Comm();		//pack CAN comm process		
		THIRD_Process();	//extern CAN comm process，并机地址怎么发送
		fnBattCalcProc();	//soc calculation
		fnCheckProc();		//check process	电池的个数，设置电池个数 ，电芯的个数
		fnAlarmDealProc();	//alarm process	
		fnBmsCtrlProc();	//control process		
		TOUCH_process();	//touch screen
		
		SDCard_Task();		//SD CARD
		
	}
}

/**
 * @brief  Globle initialization
 * @param  None
 * @return None
 */
void GlobleInit(void)
{	
	SystemInit();  
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);		//中断使用2号分组--2位为抢占优先级2位为响应优先级	

	delay_init();
	sysRtcHwInit();	// RTC初始化
	GPIOInit();
	InitSST25VF_GPIO();
	
	#if (CFG_IWDG_EN)
	sysIWdgInit();	//watch dog
	#endif
	
	TIM3_Int_Init(500,71);	//72M/72=1000Khz的计数频率，计数到500为500us
	
	InitData();
	GPIO_GetPackNum();
	GPIO_GetCellAh();

	MODBUS_InitData();
	UART2_Init(g_Para.basic.RS485_RATE);		//使用系统参数
	USART2_Init(g_Para.basic.RS485_RATE, g_Para.basic.RS485_Parity, g_Para.basic.RS485_Stop_Bits);

	if(g_Para.basic.InsMonitorEn == 1)
	{
		Ins_InitData();
		UART3_Init(9600);// 与绝缘检测仪通信
	}
	
	UART4_Init(9600);//for dgus screen.
	TOUCH_init();
	
	CANPowerOnInit();// can
	PACK_Init();
	THIRD_Init();
	
	SAMP_Init();
	TIM2_Int_Init(624,71);
	
	InitCheck();
	InitAlarm();
	InitBattCalc();
	InitBmsCtrl();
	
	//SD初始化
	SDCard_Init();
	
	GenVersion();//生成版本号
}

/**
 * @brief  Generate version
 * @param  None
 * @return None
 */
void GenVersion(void)
{
	u8 Ver2temdata1,Ver2temdata2,Ver3temdata1,Ver3temdata2;

	Ver2temdata1 = 	CtrlSoftVer[3] - 0x30;
	Ver2temdata2 = 	CtrlSoftVer[4] - 0x30;
	
	Ver3temdata1 = 	CtrlSoftVer[6] - 0x30;
	Ver3temdata2 = 	CtrlSoftVer[7] - 0x30;
	
	g_Data.Sys.DevVer1 = CtrlSoftVer[1] - 0x30;
	g_Data.Sys.DevVer2 = (Ver2temdata1<<4) | Ver2temdata2;
	g_Data.Sys.DevVer3 = (Ver3temdata1<<4) | Ver3temdata2;
	
}

/**
 * @brief  get pack number, 
 * @param  None
 * @return None
 * @retval None
 */
void GPIO_GetPackNum(void)
{
	//电芯个数
	g_Data.Sys.CellQty = ( (g_Para.basic.CellNum * g_Para.basic.packNum) + (BAT_CELL_NUM_S1));
}

/**
 * @brief  get cell Ah, 
 * @param  None
 * @return None
 * @retval None
 */
void GPIO_GetCellAh(void)
{
	g_Para.basic.BAT_KWH = g_Data.Sys.CellQty * 32 * g_Para.basic.BAT_AH / 1000;
}





/**
 * @}
 */
