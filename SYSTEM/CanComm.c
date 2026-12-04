#include <string.h>
#include "Touch.h"
#include "Third.h"
#include "can.h"
#include "timer.h"
#include "Global.h"
#include "Parallel.h"
#include "Modbus.h"
#include "BmsCtrl.h"
#include "CanComm.h"

CAN_TX_QUEUE_T              CanSendMsg;
THIRD_CAN_DATA_T            DataSeg;

//科耀协议
KOYOE_CANBUS_ID       		Id;
KOYOE_Tim				    CycleTime;
KOYOE_STA                   StateTable;

MEGAREVO_DATA          megarevo;

u8 m_CanSendOkFlg;
s32 Can2Handle;

//初始化
void CanComm_Init(void)
{
	memset(&StateTable, 0, sizeof(KOYOE_STA));
	memset(&megarevo, 0, sizeof(MEGAREVO_DATA));
}

void CanSendDeal(void)
{
	if(CanSendMsg.Nums)	//有需要发送的数据
	{
		//CAN1发送
		m_CanSendOkFlg =  CAN_Send(Can2Handle, 
									CanSendMsg.IdBuf[CanSendMsg.Rout].All, 
									CanSendMsg.DataSegBuf[CanSendMsg.Rout].Buf, 
									8, CAN2_FRAME_FORMAT_PCS);

		if(m_CanSendOkFlg == 0)		//发送成功
		{
			CanSendMsg.Rout++;
			CanSendMsg.Rout = CanSendMsg.Rout % CAN_MSGS;
			CanSendMsg.Nums--;			
		}
	}
}

/*************************************************科耀CAN通信******************************************************************/

void KOYOE_CycleDealData(void)
{
	if(Timer_GetMsDif(CycleTime.CycleDealTim, Timer_GetMs()) >= 100)	//100ms
	{
		CycleTime.CycleDealTim = Timer_GetMs();
		
		//Table1
		if(g_Data.Sys.gbBattSta == CHARGE_MODE)
		{
			StateTable.table1.Bit.BmsChgSta = 1;
		}else if(g_Data.Sys.gbBattSta == WAIT_DIS_MODE){
			StateTable.table1.Bit.BmsChgSta = 2;
		}else{
			StateTable.table1.Bit.BmsChgSta = 0;
		}
		
		if(g_Data.Sys.AlarmSta == 1){
			StateTable.table1.Bit.BmsAlmLevel = 0;
		}else if(g_Data.Sys.AlarmSta == 2){
			StateTable.table1.Bit.BmsAlmLevel = 1;
		}else if(g_Data.Sys.AlarmSta == 3){
			StateTable.table1.Bit.BmsAlmLevel = 3;
		}else{
			StateTable.table1.Bit.BmsAlmLevel = 0;
		}
		//Table2
		if((g_Data.Sys.gbBattSta == POWERON_MODE)||(g_Data.Sys.gbBattSta == STANDBY_MODE))
		{
			StateTable.table2.Bit.BmsWorkSta = 1;
		}else if(g_Data.Sys.gbBattSta == ALONE_MODE)
		{
			StateTable.table2.Bit.BmsWorkSta = 2;
		}else if(g_Data.Sys.gbBattSta == DISCHG_MODE)
		{
			StateTable.table2.Bit.BmsWorkSta = 3;
		}else if(g_Data.Sys.gbBattSta == CHARGE_MODE){
			StateTable.table2.Bit.BmsWorkSta = 4;
		}else{
			StateTable.table2.Bit.BmsWorkSta = 0;
		}
		//Table3
		StateTable.table3.Bit.BattType = 3;
		//Table4
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P)
		{
			StateTable.table4.Bit.BatVoltFault = 2;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P){
			StateTable.table4.Bit.BatVoltFault = 1;
		}else{
			StateTable.table4.Bit.BatVoltFault = 0;
		}
		
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P)
		{
			StateTable.table4.Bit.CellVoltFault = 2;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P){
			StateTable.table4.Bit.CellVoltFault = 1;
		}else{
			StateTable.table4.Bit.CellVoltFault = 0;
		}
		
		if((g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP)||(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP))
		{
			StateTable.table4.Bit.BatTempFault = 2;
		}else if((g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempP)||(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP)){
			StateTable.table4.Bit.BatTempFault = 1;
		}else{
			StateTable.table4.Bit.BatTempFault = 0;
		}  
		//Table5
		if((g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1)
		  ||(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2)
		  ||(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3))
		{
			StateTable.table5.Bit.DisCurrFault = 1;
		}else{
			StateTable.table5.Bit.DisCurrFault = 0;
		} 
		
		if((g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1)
		  ||(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2)
		  ||(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3))
		{
			StateTable.table5.Bit.ChgCurrFault = 1;
		}else{
			StateTable.table5.Bit.ChgCurrFault = 0;
		}  
		//Table6
		if(g_Data.Sys.PackCommErrAlm)
		{
			StateTable.table6.Bit.BMUComErrFault = 1;
		}else{
			StateTable.table6.Bit.BMUComErrFault = 0;
		}
		//Table10
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_A)
		{
			StateTable.table10.Bit.BatVoltAlm = 2;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A)
		{
			StateTable.table10.Bit.BatVoltAlm = 1;
		}else{
			StateTable.table10.Bit.BatVoltAlm = 0;
		}
		
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_A)
		{
			StateTable.table10.Bit.CellVoltAlm = 2;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_A)
		{
			StateTable.table10.Bit.CellVoltAlm = 1;
		}else{
			StateTable.table10.Bit.CellVoltAlm = 0;
		}
		
		if((g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm)||(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm))
		{
			StateTable.table10.Bit.BatTempAlm = 2;
		}else if((g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)||(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm)){
			StateTable.table10.Bit.BatTempAlm = 1;
		}else{
			StateTable.table10.Bit.BatTempAlm = 0;
		}  
		//Table11
		if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A)
		{
			StateTable.table11.Bit.DisCurrAlm = 1;
		}else{
			StateTable.table11.Bit.DisCurrAlm = 0;
		}
		
		if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A)
		{
			StateTable.table11.Bit.ChgCurrAlm = 1;
		}else{
			StateTable.table11.Bit.ChgCurrAlm = 0;
		}
		//Table12
		if(g_Data.Sys.PackCommErrAlm)
		{
			StateTable.table12.Bit.BMUComErrAlm = 1;
		}else{
			StateTable.table12.Bit.BMUComErrAlm = 0;
		}

	}
}

void KOYOE_FramingAndSend(u32 Cmd)
{
	Id.Bits.Cmd = Cmd;
	Id.Bits.SourAddr = g_Para.basic.SYS_ID;
	
	switch(Cmd)
	{
		case KOYOE_CMD_SYS_DATA:
			DataSeg.Words.Word1 = g_Data.Sys.CoreVoltPos;
			if(g_Data.Sys.DisChgCurrPos > g_Data.Sys.ChgCurrPos)
			{
				DataSeg.Words.Word2 = 16000 - g_Data.Sys.DisChgCurrPos;
			}else
			{
				DataSeg.Words.Word2 =  16000 + g_Data.Sys.ChgCurrPos;
			}
			DataSeg.Bytes.Byte5 = g_Data.Sys.SocPos * 2.5;
			DataSeg.Bytes.Byte6 = g_Data.Sys.SohPos * 2.5;
			DataSeg.Bytes.Byte7 = StateTable.table1.All;
			DataSeg.Bytes.Byte8 = StateTable.table2.All;
			break;
		case KOYOE_CMD_SYS_DATA2:
			DataSeg.Words.Word1 = g_Para.basic.BAT_AH * 100;
			DataSeg.Words.Word2 = 320 * g_Para.basic.CellNum * g_Para.basic.packNum;
			DataSeg.Words.Word3 = (g_Data.Sys.ChgCntTotal + g_Data.Sys.DisCntTotal)/2;
			DataSeg.Bytes.Byte7 = StateTable.table3.All;
			DataSeg.Bytes.Byte8 = 0;
			break;
		case KOYOE_CMD_SYS_CURR_LIMIT:
			DataSeg.Words.Word1 = g_Data.Sys.ChgLimitCurrPos + 10000;
			DataSeg.Words.Word2 = g_Data.Sys.DisLimitCurrPos + 10000;
			DataSeg.Words.Word3 = 0;
			DataSeg.Words.Word4 = 0;
			break;
		case KOYOE_CMD_FAULT_DATA:
			DataSeg.Bytes.Byte1 = StateTable.table4.All;
			DataSeg.Bytes.Byte2 = StateTable.table5.All;
			DataSeg.Bytes.Byte3 = StateTable.table6.All;
			DataSeg.Bytes.Byte4 = 0;
			DataSeg.Bytes.Byte5 = 0;
			DataSeg.Bytes.Byte6 = 0;
			DataSeg.Bytes.Byte7 = 0;
			DataSeg.Bytes.Byte8 = 0;	
			break;
		case KOYOE_CMD_CELL_TEMP_DATA:
			DataSeg.Bytes.Byte1 = g_Data.Sys.BatMinTemp/10 + 40;
			DataSeg.Bytes.Byte2 = g_Data.Sys.MinTempInPack;
			DataSeg.Bytes.Byte3 = g_Data.Sys.MinTempInPackNum;
			DataSeg.Bytes.Byte4 = g_Data.Sys.BatMaxTemp/10 + 40;
			DataSeg.Bytes.Byte5 = g_Data.Sys.MaxTempInPack;
			DataSeg.Bytes.Byte6 = g_Data.Sys.MaxTempInPackNum;
			DataSeg.Bytes.Byte7 = 0;
			DataSeg.Bytes.Byte8 = 0;	
			break;
		case KOYOE_CMD_CELL_VOLT_DATA:
			DataSeg.Words.Word1 = g_Data.Sys.CellMin;
			DataSeg.Bytes.Byte3 = g_Data.Sys.CellMinPack;
			DataSeg.Bytes.Byte4 = g_Data.Sys.CellMinPackNum;
			DataSeg.Words.Word3 = g_Data.Sys.CellMax;
			DataSeg.Bytes.Byte7 = g_Data.Sys.CellMaxPack;
			DataSeg.Bytes.Byte8 = g_Data.Sys.CellMaxPackNum;	
			break;
		case KOYOE_CMD_ALARM_DATA:
			DataSeg.Bytes.Byte1 = StateTable.table10.All;
			DataSeg.Bytes.Byte2 = StateTable.table11.All;
			DataSeg.Bytes.Byte3 = StateTable.table12.All;
			DataSeg.Bytes.Byte4 = 0;
			DataSeg.Bytes.Byte5 = 0;
			DataSeg.Bytes.Byte6 = 0;
			DataSeg.Bytes.Byte7 = 0;
			DataSeg.Bytes.Byte8 = 0;	
			break;
		case KOYOE_CMD_BMS_VAR_DATA:
			DataSeg.Bytes.Byte1 = g_Data.Sys.DevVer1;
			DataSeg.Bytes.Byte2 = g_Data.Sys.DevVer2;
			DataSeg.Bytes.Byte3 = g_Data.Sys.DevVer3;
			DataSeg.Bytes.Byte4 = 0;
			DataSeg.Bytes.Byte5 = 0;
			DataSeg.Bytes.Byte6 = 0;
			DataSeg.Bytes.Byte7 = 0;
			DataSeg.Bytes.Byte8 = 0;	
			break;
		default :
			break;
	}
	
	if(CanSendMsg.Nums < CAN_MSGS)
	{
		CanSendMsg.Nums++;	
		CanSendMsg.IdBuf[CanSendMsg.Rin] = Id;
		CanSendMsg.DataSegBuf[CanSendMsg.Rin] = DataSeg;
		CanSendMsg.Rin++;
		CanSendMsg.Rin = CanSendMsg.Rin % CAN_MSGS;
	}

}

void KOYOE_CycleSendProc(void)
{
	if(Timer_GetMsDif(CycleTime.CycleSendTim, Timer_GetMs()) >= 100)	//100ms
	{
		CycleTime.CycleSendTim = Timer_GetMs();
		KOYOE_FramingAndSend(KOYOE_CMD_SYS_DATA);
		KOYOE_FramingAndSend(KOYOE_CMD_SYS_DATA2);
		KOYOE_FramingAndSend(KOYOE_CMD_FAULT_DATA);
		
		CycleTime.Dly500msCnt++;
		if(CycleTime.Dly500msCnt >= DLY_100MS_5)
		{
			CycleTime.Dly500msCnt = 0;
			KOYOE_FramingAndSend(KOYOE_CMD_ALARM_DATA);
		}
		
		CycleTime.Dly1000msCnt++;
		if(CycleTime.Dly1000msCnt >= DLY_100MS_10)
		{
			CycleTime.Dly1000msCnt = 0;
			KOYOE_FramingAndSend(KOYOE_CMD_SYS_CURR_LIMIT);
			KOYOE_FramingAndSend(KOYOE_CMD_CELL_TEMP_DATA);
			KOYOE_FramingAndSend(KOYOE_CMD_CELL_VOLT_DATA);
		}
		
		CycleTime.Dly5000msCnt++;
		if(CycleTime.Dly5000msCnt >= DLY_100MS_50)
		{
			CycleTime.Dly5000msCnt = 0;
			KOYOE_FramingAndSend(KOYOE_CMD_BMS_VAR_DATA);
		}
		
	}

}

/***********************************************************************************************************************/

/************************************************迈格瑞能CAN通信************************************************************/
void MEGAREVO_FramingAndSend(u32 Cmd)
{
	Id.All = Cmd | (g_Para.basic.SYS_ID << 3);
	
	switch(Cmd)
	{
		case MEGAREVO_CMD_SYS_CURR_LIMIT:
			DataSeg.Words.Word1 = g_Data.Sys.ChgLimitVoltPos;
			DataSeg.Words.Word2 = g_Data.Sys.DisLimitVoltPos;
			DataSeg.Words.Word3 = g_Data.Sys.ChgLimitCurrPos;
			DataSeg.Words.Word4 = g_Data.Sys.DisLimitCurrPos;
			break;
		case MEGAREVO_CMD_SYS_DATA:
			DataSeg.Words.Word1 = g_Data.Sys.SocPos;
			DataSeg.Words.Word2 = g_Data.Sys.SohPos;
			DataSeg.Words.Word3 = g_Data.Sys.CoreVoltPos;
			if(g_Data.Sys.DisChgCurrPos > g_Data.Sys.ChgCurrPos)
			{
				DataSeg.Words.Word4 = g_Data.Sys.DisChgCurrPos;
			}else
			{
				DataSeg.Words.Word4 = -g_Data.Sys.ChgCurrPos;
			}
			break;
		case MEGAREVO_CMD_CELL_DATA:
			DataSeg.Words.Word1 = g_Data.Sys.CellMax;
			DataSeg.Words.Word2 = g_Data.Sys.CellMin;
			DataSeg.Words.Word3 = g_Data.Sys.BatMaxTemp;
			DataSeg.Words.Word4 = g_Data.Sys.BatMinTemp;
			break;
		case MEGAREVO_CMD_ALARM_DATA:
			DataSeg.Words.Word1 = megarevo.AlarmLevel;
			if(g_Data.Sys.CanntChgEn == 0x55)
			{
				DataSeg.Words.Word2 = 2;
			}else{
				DataSeg.Words.Word2 = 1;
			}
			if((g_Data.Sys.CanntDisEn & 0x0004)||(g_Data.Sys.CanntDisEn & 0x0001))
			{
				DataSeg.Words.Word3 = 2;
			}else{
				DataSeg.Words.Word3 = 1;
			}			
			DataSeg.Words.Word4 = 0;
			break;
		case MEGAREVO_CMD_POWER_LIMIT:
			DataSeg.Words.Word1 = ((u32)g_Data.Sys.CoreVoltPos * g_Data.Sys.ChgLimitCurrPos)/10000;
			DataSeg.Words.Word2 = ((u32)g_Data.Sys.CoreVoltPos * g_Data.Sys.DisLimitCurrPos)/10000;
			DataSeg.Words.Word3 = megarevo.RemainChgCap;
			DataSeg.Words.Word4 = megarevo.RemainDisCap;
			break;
		default :
			break;
	}
	
	if(CanSendMsg.Nums < CAN_MSGS)
	{
		CanSendMsg.Nums++;	
		CanSendMsg.IdBuf[CanSendMsg.Rin] = Id;
		CanSendMsg.DataSegBuf[CanSendMsg.Rin] = DataSeg;
		CanSendMsg.Rin++;
		CanSendMsg.Rin = CanSendMsg.Rin % CAN_MSGS;
	}

}

void MEGAREVO_CycleDealData(void)
{
	if(((g_Data.Sys.BatMaxTemp > (g_Para.basic.OVER_TEMP_F_DC * 10))&& (g_Para.basic.OVER_TEMP_F_DC < g_Para.basic.OVER_TEMP_P_DC))
	   ||((g_Data.Sys.BatMinTemp < (g_Para.basic.UNDER_TEMP_F_DC * 10))&&(g_Para.basic.UNDER_TEMP_F_DC > g_Para.basic.UNDER_TEMP_P_DC))
	   ||((g_Data.Sys.BatMaxTemp > (g_Para.basic.OVER_TEMP_F_C * 10))&&(g_Para.basic.OVER_TEMP_F_C < g_Para.basic.OVER_TEMP_P_C))
	   ||( (g_Data.Sys.BatMinTemp < (g_Para.basic.UNDER_TEMP_F_C * 10))&&(g_Para.basic.UNDER_TEMP_F_C > g_Para.basic.UNDER_TEMP_P_C)))
	{
		megarevo.AlarmLevel = 1;
	}else if(g_Data.Sys.AlarmSta == 2){
		megarevo.AlarmLevel = 2;
	}else if(g_Data.Sys.AlarmSta == 3){
		megarevo.AlarmLevel = 3;
	}else{
		megarevo.AlarmLevel = 0;
	}
	
	megarevo.RemainChgCap = g_Para.basic.BAT_KWH - ((u32)g_Para.basic.BAT_KWH * g_Data.Sys.SocPos/100);
	megarevo.RemainDisCap = (u32)g_Para.basic.BAT_KWH * g_Data.Sys.SocPos/100; 
}

void MEGAREVO_CycleSendProc(void)
{
	if(Timer_GetMsDif(megarevo.CycleTime, Timer_GetMs()) >= 500)	//500ms
	{
		megarevo.CycleTime = Timer_GetMs();
		MEGAREVO_FramingAndSend(MEGAREVO_CMD_SYS_CURR_LIMIT);
		MEGAREVO_FramingAndSend(MEGAREVO_CMD_SYS_DATA);
		MEGAREVO_FramingAndSend(MEGAREVO_CMD_CELL_DATA);
		MEGAREVO_FramingAndSend(MEGAREVO_CMD_ALARM_DATA);
		MEGAREVO_FramingAndSend(MEGAREVO_CMD_POWER_LIMIT);
	}
}

