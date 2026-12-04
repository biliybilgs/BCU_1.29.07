/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     Parallel.c
  * @author   scf
  * @version  V1.00
  * @date     2021-09-06
  * @brief    Parallel source file.
  ******************************************************************************
  * @history
  */

/* INCLUDES ----------------------------------------------------------------- */
/** 
 * @defgroup Parallel
 * @brief Parallel source file
 * @{
 */
 
#include <string.h>
#include "Parallel.h"
#include "Third.h"
#include "Pack.h"
#include "timer.h"
#include "can.h"
#include "gpio.h"
/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */
BMS_PARALL_DATA g_BmsParallData[PARALL_NUM];
BMS_PARALL_DEAL	g_BmsParallDeal;

PARALLEL_LIMIT_EVT g_ParallelLimitEvt;

extern s32 Can2Handle;
extern THIRD_CAN_DATA_T		ThirdTxBuf;

extern Pcs_THIRD_CAN_ID		PcsCanID;
extern Ups_THIRD_CAN_ID		UpsCanID;

extern CAN2_RX_QUEUE_T Can2RcvMsg;//can2接收BUF

/* GLOBAL FUNCTIONS --------------------------------------------------------- */

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */


/**
 * @brief  parallel initialization.
 * @param  None
 * @return None
 */
void PARALLEL_init(void)
{	
	g_BmsParallDeal.ParallCommOnlineChk = 0xFFFF;
	g_BmsParallDeal.HisParallelMode 	= g_Para.basic.WORK_MODE;
	g_BmsParallDeal.HisDeviceAddr 		= g_Para.basic.SYS_ID;
	g_BmsParallDeal.HisParallelNum 		= g_Para.basic.BMS_NUM;
	
	 g_ParallelLimitEvt.ForceCalcLimit = 0;
   g_ParallelLimitEvt.FastSendFlag   = 0;
   g_ParallelLimitEvt.FastSendCnt    = 0;
   g_ParallelLimitEvt.Reason         = 0;
}


/**
 * @brief  并机通信函数
 * @param  None
 * @return None
 */
void PARALLEL_CommTask(void)
{
	//并机数据传递
	if(g_Para.basic.WORK_MODE == 1)
	{ 
		//只有并机模式是才会上报和处理CAN2总线的并机数据
		//接收数据解析，在THIRD_Analyse()中调用。
		PARALLEL_CycleSend();
		PARALLEL_AddrConflictDeal();//并机地址冲突标志清零
	}else
	{
		g_BmsParallDeal.ParallCommOnlineChk = 0xFFFF;//通信异常标志清零
		PARALLEL_AddrConflictDeal();//并机地址冲突标志清零	
	}
}

/**
 * @brief  parallel data analyse.
 * @param[in] RecSourAdr- source address
 * @param[in] RecDestAdr- destination address
 * @param[in] RecCmd	- command
 * @return None
 */
void PARALLEL_Analyse(u8 RecSourAdr, u8 RecDestAdr, u8 RecCmd)
{
	u32 TmpAlarm;
	u16 u16Tmp;
	
	//接收到数据后,解析传上来的并机数据
	if(RecSourAdr == g_Para.basic.SYS_ID)
	{
		//并机地址冲突
		if(g_BmsParallDeal.ParallAddrCOnflictCnt < 50)
		{
			g_BmsParallDeal.ParallAddrCOnflictCnt ++;
		}else
		{
			g_BmsParallDeal.ParallAddrCOnflictCnt = 0;
			
			g_BmsParallDeal.ParallAddrCOnflictChk = 1;	//并机地址冲突
		}
	}else if(RecSourAdr > 0)
	{
		if((RecSourAdr >= g_Para.basic.PARALL_STA_ID)&&(RecSourAdr < g_Para.basic.PARALL_STA_ID + g_Para.basic.BMS_NUM))
		{
			if(g_Para.basic.PARALL_STA_ID == 0)
			{
				//不在处理接收到的数据
				return;
			}else
			{
				u16Tmp = RecSourAdr - g_Para.basic.PARALL_STA_ID + 1;//g_Para.basic.BMS_NUM
			}

			RecSourAdr = u16Tmp;
//			if(RecSourAdr >= PARALL_NUM) {
//				return;//超出最大并机数
//			}
			
			switch(RecCmd)
			{
			case PARALL_CMD_CELL_TEMP:
				g_BmsParallData[RecSourAdr].SysCellMaxVolt = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].SysCellMinVolt = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				g_BmsParallData[RecSourAdr].SysBatMaxTemp = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4];
				g_BmsParallData[RecSourAdr].SysBatMinTemp = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6];
				
				//接收到数据后,通信异常计数清零
				g_BmsParallData[RecSourAdr].CommErrCount = 0;
				//通信正常,通信异常标志置1
				g_BmsParallDeal.ParallCommOnlineChk |= ((u32)1 << RecSourAdr);
				break;
			case PARALL_CMD_CHG_LIMIT:
				g_BmsParallData[RecSourAdr].ChgVoltLimitPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].ChgVoltLimitNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				g_BmsParallData[RecSourAdr].ChgCurrLimitPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4];
				g_BmsParallData[RecSourAdr].ChgCurrLimitNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6];
				break;
			case PARALL_CMD_VOLT_CURR:
				g_BmsParallData[RecSourAdr].ChgCurrPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].ChgCurrNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				g_BmsParallData[RecSourAdr].DisCurrPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4];
				g_BmsParallData[RecSourAdr].DisCurrNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6];
				break;
			case PARALL_CMD_SOC_SOH:
				g_BmsParallData[RecSourAdr].SysSoc = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].SysSoh = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1];
				g_BmsParallData[RecSourAdr].WorkMode = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				break;	
			case PARALL_CMD_ALARM_DATA:
				TmpAlarm =    ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0])
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1] << 8)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2] << 16)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3] << 24);
				g_BmsParallData[RecSourAdr].Alarm.VoltSta.All = TmpAlarm;

				TmpAlarm =    ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4])
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5] << 8)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6] << 16)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7] << 24);
				g_BmsParallData[RecSourAdr].Alarm.CurrSta.All = TmpAlarm;
				break;
			case PARALL_CMD_ALARM_DATA2:
				TmpAlarm =    ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0])
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1] << 8)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2] << 16)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3] << 24);
				g_BmsParallData[RecSourAdr].Alarm.TempSta.All = TmpAlarm;

				TmpAlarm =    ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4])
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5] << 8)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6] << 16)
							+ ((u32)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7] << 24);
				g_BmsParallData[RecSourAdr].Alarm.OtherSta.All = TmpAlarm;
				break;
			case PARALL_CMD_DIS_LIMIT:
				g_BmsParallData[RecSourAdr].DisVoltLimitPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].DisVoltLimitNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				g_BmsParallData[RecSourAdr].DisCurrLimitPos = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4];
				g_BmsParallData[RecSourAdr].DisCurrLimitNeg = (((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7]) << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6];
				break;
			case PARALL_CMD_CELL_TEMP_POS:
				g_BmsParallData[RecSourAdr].CellMaxPack 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
				g_BmsParallData[RecSourAdr].CellMaxPackNum 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1];
				g_BmsParallData[RecSourAdr].CellMinPack 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[2];
				g_BmsParallData[RecSourAdr].CellMinPackNum 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[3];
			
				g_BmsParallData[RecSourAdr].TempMaxPack 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[4];
				g_BmsParallData[RecSourAdr].TempMaxPackNum 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[5];
				g_BmsParallData[RecSourAdr].TempMinPack 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[6];
				g_BmsParallData[RecSourAdr].TempMinPackNum 	= Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[7];
				break;
			default:
				break;
			}
		}
	}
}

/**
 * @brief  parallel data cycle send.
 * @param  None
 * @return None
 */
void PARALLEL_CycleSend(void)
{
	int ret;
	

	if(g_ParallelLimitEvt.FastSendFlag)
	{
			PARALLEL_Send(PARALL_CMD_CHG_LIMIT, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
			PARALLEL_Send(PARALL_CMD_DIS_LIMIT, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);

			g_ParallelLimitEvt.FastSendCnt++;
			if(g_ParallelLimitEvt.FastSendCnt >= 2)
			{
					g_ParallelLimitEvt.FastSendCnt = 0;
					g_ParallelLimitEvt.FastSendFlag = 0;
					g_ParallelLimitEvt.Reason = 0;
					
			}
			return;
	}
	


	
	//100ms
	//万转关机时，只要 BMS_Switch_Off == 2，立即进入，不等待剩余的 100 ms。
	if(Timer_GetMsDif(g_Pack.ParallelCommTime, Timer_GetMs()) > PARALLEL_SEND_INTERVAL)	 
	{
		g_Pack.ParallelCommTime = Timer_GetMs();
		
		
		
		//定时计算通信异常计数
		PARALLEL_CommErrDeal();
		
//		if(BMS_Switch_Off == 2)
//		{
//				//发送一次充电限压、限流帧
//				PARALLEL_Send(PARALL_CMD_CHG_LIMIT,
//											0,
//											ADDR_BROADCAST,
//											g_Para.basic.SYS_ID,
//											0,
//											0);

//				//发送一次放电限压、限流帧
//				PARALLEL_Send(PARALL_CMD_DIS_LIMIT,
//											0,
//											ADDR_BROADCAST,
//											g_Para.basic.SYS_ID,
//											0,
//											0);

//				//本次主动通知已经处理完成
//				BMS_Switch_Off = 0;

//				
//				return;
//		}
		
		
		//自己的数据字节赋值--增加组数之后，不能再直接使用当前地址赋值了
		//举例：6组电池，1-7，2-8，3-9，4-10，5-11，6-12
		//2号系统：2号系统自己的数据应放在g_BmsParallData[1]位置，接收的8号系统数据放在g_BmsParallData[2]位置
		//8号系统：8号系统自己的数据应放在g_BmsParallData[2]位置，接收的2号系统数据放在g_BmsParallData[1]位置

		
		
		if(g_Para.basic.PARALL_STA_ID == 0)
		{
			//自己的数据不再赋值
			return;
		}else
		{
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysCellMaxVolt = g_Data.Sys.CellMax;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysCellMinVolt = g_Data.Sys.CellMin;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysBatMaxTemp = g_Data.Sys.BatMaxTemp;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysBatMinTemp = g_Data.Sys.BatMinTemp;

			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgVoltLimitPos = g_Data.Sys.ChgLimitVoltPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgVoltLimitNeg = g_Data.Sys.ChgLimitVoltNeg;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgCurrLimitPos = g_Data.Sys.ChgLimitCurrPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgCurrLimitNeg = g_Data.Sys.ChgLimitCurrNeg;

			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisVoltLimitPos = g_Data.Sys.DisLimitVoltPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisVoltLimitNeg = g_Data.Sys.DisLimitVoltNeg;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisCurrLimitPos = g_Data.Sys.DisLimitCurrPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisCurrLimitNeg = g_Data.Sys.DisLimitCurrNeg;
			
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgCurrPos = g_Data.Sys.ChgCurrPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].ChgCurrNeg = g_Data.Sys.ChgCurrNeg;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisCurrPos = g_Data.Sys.DisChgCurrPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].DisCurrNeg = g_Data.Sys.DisChgCurrNeg;
			
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysSoc = g_Data.Sys.SocPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].SysSoh = g_Data.Sys.SohPos;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].WorkMode = g_Data.Sys.gbBattSta;
			
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].Alarm.VoltSta.All = g_Data.Sys.BattAlarmSta.VoltSta.All;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].Alarm.CurrSta.All = g_Data.Sys.BattAlarmSta.CurrSta.All;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].Alarm.TempSta.All = g_Data.Sys.BattAlarmSta.TempSta.All;
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].Alarm.OtherSta.All = g_Data.Sys.BattAlarmSta.OtherSta.All;
			
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].CellMaxPack 	= g_Data.Sys.CellMaxPack;	//最高单体所在PACK
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].CellMaxPackNum 	= g_Data.Sys.CellMaxPackNum;//最高单体编号
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].CellMinPack 	= g_Data.Sys.CellMinPack;	//最低单体所在PACK
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].CellMinPackNum 	= g_Data.Sys.CellMinPackNum;//最低单体编号
			
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].TempMaxPack 	= g_Data.Sys.MaxTempInPack;   	//最高温度单体所在PACK
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].TempMaxPackNum 	= g_Data.Sys.MaxTempInPackNum;  //最高温度单体编号
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].TempMinPack 	= g_Data.Sys.MinTempInPack;   	//最低温度单体所在PACK
			g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].TempMinPackNum 	= g_Data.Sys.MinTempInPackNum;  //最低温度单体编号
		}

		//主动向总线上报电池数据
		switch(g_Pack.ParallReportStep)
		{
			case 0:
				ret = PARALLEL_Send(PARALL_CMD_CELL_TEMP, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 1;
				break;
			case 1:
				ret = PARALLEL_Send(PARALL_CMD_CHG_LIMIT, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 2;
				break;
			case 2:
				ret = PARALLEL_Send(PARALL_CMD_VOLT_CURR, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 3;
				break;
			case 3:	
				ret = PARALLEL_Send(PARALL_CMD_SOC_SOH, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 4;					
				break;
			case 4:	
				ret = PARALLEL_Send(PARALL_CMD_ALARM_DATA, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 5;					
				break;
			case 5:	
				ret = PARALLEL_Send(PARALL_CMD_ALARM_DATA2, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 6;					
				break;
			case 6:	
				ret = PARALLEL_Send(PARALL_CMD_DIS_LIMIT, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 7;					
				break;
			case 7:	
				ret = PARALLEL_Send(PARALL_CMD_CELL_TEMP_POS, 0, ADDR_BROADCAST, g_Para.basic.SYS_ID, 0, 0);
				g_Pack.ParallReportStep = 0;					
				break;
			default:
				break;
		}
	}	
	ret = ret;
}


/**
 * @brief  并机通信异常判断和处理
 * @param  None
 * @return None
 */
void PARALLEL_CommErrDeal(void)
{
	u8 byI=0;
	
	for(byI=1; byI <= g_Para.basic.BMS_NUM; byI++)
	{
		if(g_BmsParallData[byI].CommErrCount < 50)	//5s
		{
			g_BmsParallData[byI].CommErrCount ++;
		}else
		{
			//标志位清零
			g_BmsParallDeal.ParallCommOnlineChk &= ~((u16)1 << byI);
			
			//清除并机系统数据
//			memset((u8*)&g_BmsParallData[byI].SysCellMaxVolt,0,sizeof(BMS_PARALL_DATA));
		}
	}
	
	//在自身不纳入异常计算
	if(g_Para.basic.PARALL_STA_ID == 0)
	{
		//自身的标志位清零,报自身通信异常,也可以此判断并机组数值为0
		g_BmsParallDeal.ParallCommOnlineChk &= ~((u16)1 << (g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1));
	}else
	{
		g_BmsParallData[g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1].CommErrCount = 0;
		g_BmsParallDeal.ParallCommOnlineChk |= (u16)1 << (g_Para.basic.SYS_ID - g_Para.basic.PARALL_STA_ID + 1);
	}
}


/**
 * @brief  并机-发送数据
 * @param  None
 * @return data number sent,-1 error
 */
int PARALLEL_Send(u8 Cmd, u8 Ptp, u8 DestAddr, u8 SourAddr, u8 Cnt, u8 DSeg)
{	
	int ret=0;
	u8 len=0;

	//发送数据
	switch(Cmd)
	{
	case PARALL_CMD_CELL_TEMP://最高最低单体电压
		ThirdTxBuf.Words.Word1 = g_Data.Sys.CellMax;
		ThirdTxBuf.Words.Word2 = g_Data.Sys.CellMin;
		ThirdTxBuf.Words.Word3 = g_Data.Sys.BatMaxTemp;
		ThirdTxBuf.Words.Word4 = g_Data.Sys.BatMinTemp;
		len = 8;	
		break;
	case PARALL_CMD_CHG_LIMIT://充电限压限流
		ThirdTxBuf.Words.Word1 = g_Data.Sys.ChgLimitVoltPos;	//充电限压+
		ThirdTxBuf.Words.Word2 = g_Data.Sys.ChgLimitVoltNeg;	//充电限压-
		ThirdTxBuf.Words.Word3 = g_Data.Sys.ChgLimitCurrPos;	//充电限流+
		ThirdTxBuf.Words.Word4 = g_Data.Sys.ChgLimitCurrNeg;	//充电限流-
		len = 8;	
		break;
	case PARALL_CMD_VOLT_CURR:
		ThirdTxBuf.Words.Word1 = g_Data.Sys.ChgCurrPos;
		ThirdTxBuf.Words.Word2 = g_Data.Sys.ChgCurrNeg;
		ThirdTxBuf.Words.Word3 = g_Data.Sys.DisChgCurrPos;
		ThirdTxBuf.Words.Word4 = g_Data.Sys.DisChgCurrNeg;
		len = 8;
		break;
	case PARALL_CMD_SOC_SOH:
		ThirdTxBuf.Buf[0] = (u8)(g_Data.Sys.SocPos & 0xFF);
		ThirdTxBuf.Buf[1] = (u8)(g_Data.Sys.SohPos & 0xFF);	
		ThirdTxBuf.Buf[2] = (u8)(g_Data.Sys.gbBattSta & 0xFF);
		ThirdTxBuf.Buf[3] = 0;
		ThirdTxBuf.Words.Word3 = 0;
		ThirdTxBuf.Words.Word4 = 0;
		len = 8;
		break;
	case PARALL_CMD_ALARM_DATA:
		ThirdTxBuf.Words.Word1 = (u16)(g_Data.Sys.BattAlarmSta.VoltSta.All & 0xFFFF);
		ThirdTxBuf.Words.Word2 = (u16)(g_Data.Sys.BattAlarmSta.VoltSta.All >> 16);
		ThirdTxBuf.Words.Word3 = (u16)(g_Data.Sys.BattAlarmSta.CurrSta.All & 0xFFFF);
		ThirdTxBuf.Words.Word4 = (u16)(g_Data.Sys.BattAlarmSta.CurrSta.All >> 16);
		len = 8;
		break;
	case PARALL_CMD_ALARM_DATA2:
		ThirdTxBuf.Words.Word1 = (u16)(g_Data.Sys.BattAlarmSta.TempSta.All & 0xFFFF);
		ThirdTxBuf.Words.Word2 = (u16)(g_Data.Sys.BattAlarmSta.TempSta.All >> 16);
		ThirdTxBuf.Words.Word3 = (u16)(g_Data.Sys.BattAlarmSta.OtherSta.All & 0xFFFF);
		ThirdTxBuf.Words.Word4 = (u16)(g_Data.Sys.BattAlarmSta.OtherSta.All >> 16);
		len = 8;
		break;
	case PARALL_CMD_DIS_LIMIT://放电限压限流
		ThirdTxBuf.Words.Word1 = g_Data.Sys.DisLimitVoltPos;	//放电限压+
		ThirdTxBuf.Words.Word2 = g_Data.Sys.DisLimitVoltNeg;	//放电限压-
		ThirdTxBuf.Words.Word3 = g_Data.Sys.DisLimitCurrPos;	//放电限流+
		ThirdTxBuf.Words.Word4 = g_Data.Sys.DisLimitCurrNeg;	//放电限流-
		len = 8;	
		break;
	case PARALL_CMD_CELL_TEMP_POS://单体电压、温度最值定位
		ThirdTxBuf.Bytes.Byte1 = g_Data.Sys.CellMaxPack;	//最高单体所在PACK
		ThirdTxBuf.Bytes.Byte2 = g_Data.Sys.CellMaxPackNum; //最高单体编号
		ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.CellMinPack;	//最低单体所在PACK
		ThirdTxBuf.Bytes.Byte4 = g_Data.Sys.CellMinPackNum; //最低单体编号
	
		ThirdTxBuf.Bytes.Byte5 = g_Data.Sys.MaxTempInPack;   	//最高温度单体所在PACK
		ThirdTxBuf.Bytes.Byte6 = g_Data.Sys.MaxTempInPackNum;   //最高温度单体编号
		ThirdTxBuf.Bytes.Byte7 = g_Data.Sys.MinTempInPack;   	//最低温度单体所在PACK
		ThirdTxBuf.Bytes.Byte8 = g_Data.Sys.MinTempInPackNum;   //最低温度单体编号
		len = 8;	
		break;
	default:
		break;
	}

	if(g_Para.basic.canProtocol == SCU_PCS)
	{
		PcsCanID.Bits.DataSeg = DSeg;
		PcsCanID.Bits.CNT = Cnt;
		PcsCanID.Bits.SourAddr = SourAddr;
		PcsCanID.Bits.DestAddr = DestAddr;
		PcsCanID.Bits.PTP = Ptp;
		PcsCanID.Bits.Cmd = Cmd;	
	
		ret = CAN_Send(Can2Handle, PcsCanID.All, ThirdTxBuf.Buf, len, CAN2_FRAME_FORMAT_PCS);
	}else if(g_Para.basic.canProtocol == SCU_UPS)
	{
		UpsCanID.Bits.DataSeg = DSeg;
		UpsCanID.Bits.CNT = Cnt;
		UpsCanID.Bits.SourAddr = SourAddr;
		UpsCanID.Bits.DestAddr = DestAddr;
		UpsCanID.Bits.PTP = Ptp;
		UpsCanID.Bits.Cmd = Cmd;
	
		ret = CAN_Send(Can2Handle, UpsCanID.All, ThirdTxBuf.Buf, len, CAN2_FRAME_FORMAT_PCS);
	}	
	return ret;
}


/**
 * @brief  并机地址冲突处理和判断
 * @param  None
 * @return None
 */
void PARALLEL_AddrConflictDeal(void)
{
	//地址和模式改变时,清除一下地址冲突告警
	if(g_BmsParallDeal.HisParallelMode ^ g_Para.basic.WORK_MODE)
	{
		g_BmsParallDeal.HisParallelMode = g_Para.basic.WORK_MODE;
		
		g_BmsParallDeal.ParallAddrCOnflictChk = 0;
		g_BmsParallDeal.ParallAddrCOnflictCnt = 0;
	}
	
	if(g_BmsParallDeal.HisDeviceAddr ^ g_Para.basic.SYS_ID)
	{
		g_BmsParallDeal.HisDeviceAddr = g_Para.basic.SYS_ID;
		
		g_BmsParallDeal.ParallAddrCOnflictChk = 0;
		g_BmsParallDeal.ParallAddrCOnflictCnt = 0;
	}
	
	if(g_BmsParallDeal.HisParallelNum ^ g_Para.basic.BMS_NUM)
	{
		g_BmsParallDeal.HisParallelNum = g_Para.basic.BMS_NUM;
		
		g_BmsParallDeal.ParallAddrCOnflictChk = 0;
		g_BmsParallDeal.ParallAddrCOnflictCnt = 0;
	}	
}


/**
 * @}
 */
