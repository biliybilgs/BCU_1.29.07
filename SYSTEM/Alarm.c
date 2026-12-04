#include <string.h>
#include "Global.h"
#include "Alarm.h"
#include "main.h"
#include "DataSave.h"	
#include "Pack.h"	
#include "gpio.h"
#include "rtc.h"
#include "timer.h"
#include "Parallel.h"

ALARM_CTX  gAlarmCtx;
ALMRECPTR  AlmRecPtr;

void InitAlarm(void)
{
	g_Data.Flags.InitAlarmDly = INIT_ALARM_DLY_10S;		//上电初始化1s
	
	gAlarmCtx.RecRelaySta[0] = 0;					//干接点状态初始化	
	gAlarmCtx.RecRelaySta[1] = 0;
	gAlarmCtx.RecRelaySta[2] = 0;
	
	gAlarmCtx.LastBsuNum = g_Para.basic.packNum;
	gAlarmCtx.LastParallNum = g_Para.basic.BMS_NUM;
	
	
	gAlarmCtx.LastCellAvg = 0;	//0.001V,上一次总单体平均电压
	gAlarmCtx.LastCellMin = 0;	//0.001V,上一次单体最低电压
}

void fnAlarmDealProc(void)
{
	if(g_Data.Flags.InitAlarmDly)  return;
	if((g_Data.Sys.gbBattSta == POWERON_MODE)||(g_Data.Sys.gbBattSta == TEST_MODE))	return;
	
	fnAlarmDeal();
	ALARM_CellChangeRate();//电芯变化率计算 判断
	fnChkInRelaySta();
	fnChkOutRelaySta();
}

void fnAlarmDeal(void)
{	
	u8  byI;
	u8 i, j;
//	u16 u16Tmp;
//	static uint8_t BeepCnt = 0, BeepFlag = 0;
	
	if(Timer_GetMsDif(gAlarmCtx.AlarmTim, Timer_GetMs()) > 100)   //100ms
	{
		gAlarmCtx.AlarmTim = Timer_GetMs();
//=====================================  绝缘 ==================================		
		//绝缘监测通信告警
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsCommFault)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsCommFault = 0;
			fnCurAlm_DelOne(INS_COMM_ERR, 0);
			g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (INS_COMM_ERR-CAN_ALARM_OFFSET));							
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsCommFault = 1;
			fnCurAlm_AddOne(INS_COMM_ERR, 0);	//通信中断
			fnWarnRecStore(INS_COMM_ERR, 0);							
		}
	}
	
	//绝缘监测数据无效
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsDataInvalid)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsDataInvalid = 0;
			fnCurAlm_DelOne(INS_DATA_INVALID, 0);
			g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (INS_DATA_INVALID-CAN_ALARM_OFFSET));							
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsDataInvalid = 1;
			fnCurAlm_AddOne(INS_DATA_INVALID, 0);	//数据无效
			fnWarnRecStore(INS_DATA_INVALID, 0);							
		}
	}
		
	//绝缘保护
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsPct)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.InsPct)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsPct = 0;
			fnCurAlm_DelOne(INS_PCT, 0);
			g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (INS_PCT-CAN_ALARM_OFFSET));							
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.InsPct)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsPct = 1;
			fnCurAlm_AddOne(INS_PCT, 0);	//绝缘保护
			fnWarnRecStore(INS_PCT, 0);							
		}
	}	
	
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2CommFault)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2CommFault = 0;
			fnCurAlm_DelOne(H2_DEV_COMM_FAULT, 0);
			g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (H2_DEV_COMM_FAULT-CAN_ALARM_OFFSET));							
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2CommFault = 1;
			fnCurAlm_AddOne(H2_DEV_COMM_FAULT, 0);	//通信中断
			fnWarnRecStore(H2_DEV_COMM_FAULT, 0);							
		}
	}

	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Alarm)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm)
		{
			gAlarmCtx.gbChkDly[80]++;
			if(gAlarmCtx.gbChkDly[80] > 3)
			{
				gAlarmCtx.gbChkDly[80] = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Alarm = 0;
				fnCurAlm_DelOne(H2_ALARM, 0);
				g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (H2_ALARM-CAN_ALARM_OFFSET));
			}				
		}else{
			gAlarmCtx.gbChkDly[80] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm)
		{
			gAlarmCtx.gbChkDly[80]++;
			if(gAlarmCtx.gbChkDly[80] > 3)
			{
				gAlarmCtx.gbChkDly[80] = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Alarm = 1;
				fnCurAlm_AddOne(H2_ALARM, 0);	//通信中断
				fnWarnRecStore(H2_ALARM, 0);
			}				
		}else{
			gAlarmCtx.gbChkDly[80] = 0;
		}
	}
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Protect)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect)
		{
			gAlarmCtx.gbChkDly[81]++;
			if(gAlarmCtx.gbChkDly[81] > 3)
			{
				gAlarmCtx.gbChkDly[81] = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Protect = 0;
				fnCurAlm_DelOne(H2_PROTECTION, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << H2_PROTECTION);
			}				
		}else{
			gAlarmCtx.gbChkDly[81] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect)
		{
			gAlarmCtx.gbChkDly[81]++;
			if(gAlarmCtx.gbChkDly[81] > 3)
			{
				gAlarmCtx.gbChkDly[81] = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Protect = 1;
				fnCurAlm_AddOne(H2_PROTECTION, 0);	//通信中断
				fnWarnRecStore(H2_PROTECTION, 0);
			}				
		}else{
			gAlarmCtx.gbChkDly[81] = 0;
		}
	}
	
//=====================================  温度采样故障 ==================================	
	for(i = 0; i < g_Para.basic.packNum; i ++)
	{
		for(j = 0; j < BAT_TEMP_SENSOR_NUM; j ++)
		{
			if(g_Data.Pack[i].TempInvalidAlm[j])
			{
				if(g_Data.Pack[i].TempInvalid[j] == 0)
				{
					g_Data.Pack[i].TempInvalidAlm[j] = 0;
				}
			}else{
				if(g_Data.Pack[i].TempInvalid[j])
				{
					g_Data.Pack[i].TempInvalidAlm[j] = 1;
					fnWarnRecStore(TAMP_SAMP_FAULT, ((i*BAT_TEMP_SENSOR_NUM)+j+1));  //
					fnCurAlm_AddOne(TAMP_SAMP_FAULT, ((i*BAT_TEMP_SENSOR_NUM)+j+1));	
				}
			}
		}		
	}
	
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.TampSampFault)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.TampSampFault)
		{
			gAlarmCtx.gbChkDly[76]++;
			if(gAlarmCtx.gbChkDly[76] > 30)
			{
				gAlarmCtx.gbChkDly[76] = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.TampSampFault = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[76] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.TampSampFault)	
		{
			gAlarmCtx.gbChkDly[76]++;
			if(gAlarmCtx.gbChkDly[76] > 30)
			{
				gAlarmCtx.gbChkDly[76] = 0;				
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.TampSampFault = 1;		
			}	
		}else
		{
			gAlarmCtx.gbChkDly[76] = 0;	
		}	
	}	

//===================  单体电压过压/欠压告警  ======================
	//单体过压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P)
		{
			gAlarmCtx.gbChkDly[0]++;
			if(gAlarmCtx.gbChkDly[0] > 30)
			{
				gAlarmCtx.gbChkDly[0] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[0] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P)	
		{
			gAlarmCtx.gbChkDly[1]++;
			if(gAlarmCtx.gbChkDly[1] > 30)
			{
				gAlarmCtx.gbChkDly[1] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P = 1;
			}	
		}else
		{
			gAlarmCtx.gbChkDly[1] = 0;	
		}	
	}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		//负边 单体过压保护
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG)
		{
			if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P_NEG)
			{
				gAlarmCtx.gbChkDly[61]++;
				if(gAlarmCtx.gbChkDly[61] > 30)
				{
					gAlarmCtx.gbChkDly[61] = 0;
					
					g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[61] = 0;
			}		
		}else
		{
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P_NEG)	
			{
				gAlarmCtx.gbChkDly[61]++;
				if(gAlarmCtx.gbChkDly[61] > 30)
				{
					gAlarmCtx.gbChkDly[61] = 0;
					g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG = 1;
				}	
			}else
			{
				gAlarmCtx.gbChkDly[61] = 0;	
			}	
		}
	}
	
	//单体过压禁充
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg)
		{
			gAlarmCtx.gbChkDly[2] ++;
			if(gAlarmCtx.gbChkDly[2] > 3)
			{
				gAlarmCtx.gbChkDly[2] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[2] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg)
		{
			gAlarmCtx.gbChkDly[2] ++;
			if(gAlarmCtx.gbChkDly[2] > 3)
			{
				gAlarmCtx.gbChkDly[2] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg = 1;
			}			
		}else
		{
			gAlarmCtx.gbChkDly[2] = 0;
		}
	}
	
		//单体过压预警
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_A)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_A)
		{
			gAlarmCtx.gbChkDly[64] ++;
			if(gAlarmCtx.gbChkDly[64] > 10)
			{
				gAlarmCtx.gbChkDly[64] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_A = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[64] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_A)
		{
			gAlarmCtx.gbChkDly[64] ++;
			if(gAlarmCtx.gbChkDly[64] > 10)
			{
				gAlarmCtx.gbChkDly[64] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_A = 1;
			}			
		}else
		{
			gAlarmCtx.gbChkDly[64] = 0;
		}
	}
	
	//单体高压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_HV_P)
		{
			gAlarmCtx.gbChkDly[3] ++;
			if(gAlarmCtx.gbChkDly[3] > 20)
			{
				gAlarmCtx.gbChkDly[3] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P = 0;	
				
				fnCurAlm_DelOne(BAT_CELL_OVER_VOLT, g_Data.Sys.BmsCell_HV_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_CELL_OVER_VOLT);
			}
		}else
		{
			gAlarmCtx.gbChkDly[3] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_HV_P)
		{
			gAlarmCtx.gbChkDly[3] ++;
			if(gAlarmCtx.gbChkDly[3] > 50)
			{
				gAlarmCtx.gbChkDly[3] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P = 1;
				
				if(g_Data.Sys.CellMaxPack > 0) {
					g_Data.Sys.BmsCell_HV_Num = (g_Data.Sys.CellMaxPack-1) * g_Para.basic.CellNum + g_Data.Sys.CellMaxPackNum;
				}else {
					g_Data.Sys.BmsCell_HV_Num = 0;
				}
				fnWarnRecStore(BAT_CELL_OVER_VOLT, g_Data.Sys.BmsCell_HV_Num);
				fnCurAlm_AddOne(BAT_CELL_OVER_VOLT, g_Data.Sys.BmsCell_HV_Num);				
			}			
		}else
		{
			gAlarmCtx.gbChkDly[3] = 0;
		}
	}
			
	//单体欠压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_P)
		{
			gAlarmCtx.gbChkDly[4] ++;
			if(gAlarmCtx.gbChkDly[4] > 10)
			{
				gAlarmCtx.gbChkDly[4] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P = 0;					
			}
		}else
		{
			gAlarmCtx.gbChkDly[4] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_P)	
		{
			gAlarmCtx.gbChkDly[5] ++;
			if(gAlarmCtx.gbChkDly[5] > 10)
			{
				gAlarmCtx.gbChkDly[5] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[5] = 0;			
		}
	}
	
	//单体欠压禁放
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_F_Dis)	
		{
			gAlarmCtx.gbChkDly[6] ++;	
			if(gAlarmCtx.gbChkDly[6] > 10)
			{
				gAlarmCtx.gbChkDly[6] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis = 0;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[6] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_F_Dis)
		{
			gAlarmCtx.gbChkDly[6] ++;	
			if(gAlarmCtx.gbChkDly[6] > 10)
			{
				gAlarmCtx.gbChkDly[6] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[6] = 0;
		}
	}
	
		//单体欠压预警
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_A)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_A)	
		{
			gAlarmCtx.gbChkDly[65] ++;	
			if(gAlarmCtx.gbChkDly[65] > 10)
			{
				gAlarmCtx.gbChkDly[65] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_A = 0;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[65] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_A)
		{
			gAlarmCtx.gbChkDly[65] ++;	
			if(gAlarmCtx.gbChkDly[65] > 10)
			{
				gAlarmCtx.gbChkDly[65] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_A = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[65] = 0;
		}
	}
	
	//单体低压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_LV_P)	
		{
			gAlarmCtx.gbChkDly[7] ++;	
			if(gAlarmCtx.gbChkDly[7] > 15)
			{
				gAlarmCtx.gbChkDly[7] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P = 0;
				
				fnCurAlm_DelOne(BAT_CELL_UNDER_VOLT, g_Data.Sys.BmsCell_LV_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_CELL_UNDER_VOLT);			
			}
		}else
		{
			gAlarmCtx.gbChkDly[7] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_LV_P)
		{
			gAlarmCtx.gbChkDly[7] ++;	
			if(gAlarmCtx.gbChkDly[7] > 14)
			{
				gAlarmCtx.gbChkDly[7] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P = 1;
				
				if(g_Data.Sys.CellMinPack > 0) {
					g_Data.Sys.BmsCell_LV_Num = (g_Data.Sys.CellMinPack-1) * g_Para.basic.CellNum + g_Data.Sys.CellMinPackNum;
				}else {
					g_Data.Sys.BmsCell_LV_Num = 0;
				}
				fnWarnRecStore(BAT_CELL_UNDER_VOLT, g_Data.Sys.BmsCell_LV_Num);
				fnCurAlm_AddOne(BAT_CELL_UNDER_VOLT, g_Data.Sys.BmsCell_LV_Num);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[7] = 0;
		}
	}

/**************************    放电温度    ******************************/
	//放电过温开风机
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempStartFan)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempStartFan)
		{
			gAlarmCtx.gbChkDly[8] ++;
			if(gAlarmCtx.gbChkDly[8] > 50)
			{
				gAlarmCtx.gbChkDly[8] = 0;
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempStartFan = 0;						
			}
		}else
		{
			gAlarmCtx.gbChkDly[8] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempStartFan)
		{
			gAlarmCtx.gbChkDly[9] ++;
			if(gAlarmCtx.gbChkDly[9] > 50)
			{
				gAlarmCtx.gbChkDly[9] = 0;
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempStartFan = 1;				
			}
		}else
		{
			gAlarmCtx.gbChkDly[9] = 0;
		}
	}	
	
	//放电过温预警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempEarlyWarn)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempEarlyWarn)
		{
			gAlarmCtx.gbChkDly[75] ++;
			if(gAlarmCtx.gbChkDly[75] > 15)
			{
				gAlarmCtx.gbChkDly[75] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempEarlyWarn = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[75] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempEarlyWarn)
		{
			gAlarmCtx.gbChkDly[75] ++;
			if(gAlarmCtx.gbChkDly[75] > 15)
			{
				gAlarmCtx.gbChkDly[75] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempEarlyWarn = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[75] = 0;
		}
	}
	
	//放电过温告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempAlarm)
		{
			gAlarmCtx.gbChkDly[10] ++;
			if(gAlarmCtx.gbChkDly[10] > 50)
			{
				gAlarmCtx.gbChkDly[10] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_TEMP);					
			}
		}else
		{
			gAlarmCtx.gbChkDly[10] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempAlarm)
		{
			gAlarmCtx.gbChkDly[11] ++;
			if(gAlarmCtx.gbChkDly[11] > 50)
			{
				gAlarmCtx.gbChkDly[11] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm = 1;
				if(g_Data.Sys.MaxTempInPack > 0) {
					g_Data.Sys.BmsDis_OT_Num = (g_Data.Sys.MaxTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MaxTempInPackNum;
				}else {
					g_Data.Sys.BmsDis_OT_Num = 0;
				}
				fnWarnRecStore(DISCHARGE_OVER_TEMP, g_Data.Sys.BmsDis_OT_Num);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[11] = 0;
		}
	}

	//放电过温保护
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempP)	
		{
			gAlarmCtx.gbChkDly[12] ++;	
			if(gAlarmCtx.gbChkDly[12] > 50)
			{
				gAlarmCtx.gbChkDly[12] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP = 0;	
				fnCurAlm_DelOne(DISCHARGE_OVER_TEMP_P, g_Data.Sys.BmsDis_OT_P_Num);
				fnWarnRecStore(DISCHARGE_OVER_TEMP_P_OK, g_Data.Sys.BmsDis_OT_P_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_TEMP_P);						
			}				
		}else
		{
			gAlarmCtx.gbChkDly[12] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempP)	
		{
			gAlarmCtx.gbChkDly[13] ++;
			if(gAlarmCtx.gbChkDly[13] > 50)
			{
				gAlarmCtx.gbChkDly[13] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP = 1;
				if(g_Data.Sys.MaxTempInPack > 0) {
					g_Data.Sys.BmsDis_OT_P_Num = (g_Data.Sys.MaxTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MaxTempInPackNum;
				}else {
					g_Data.Sys.BmsDis_OT_P_Num = 0;
				}
				fnWarnRecStore(DISCHARGE_OVER_TEMP_P, g_Data.Sys.BmsDis_OT_P_Num);
				fnCurAlm_AddOne(DISCHARGE_OVER_TEMP_P, g_Data.Sys.BmsDis_OT_P_Num);				
			}			
		}else
		{
			gAlarmCtx.gbChkDly[13] = 0;
		}	
	}

	//放电低温启动加热
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempHeat)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempHeat)	
		{
			gAlarmCtx.gbChkDly[72] ++;
			if(gAlarmCtx.gbChkDly[72] > 50) 
			{
				gAlarmCtx.gbChkDly[72] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempHeat = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[72] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempHeat)
		{
			gAlarmCtx.gbChkDly[73] ++;
			if(gAlarmCtx.gbChkDly[73] > 50)
			{
				gAlarmCtx.gbChkDly[73] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempHeat = 1;
			} 
		}else
		{
			gAlarmCtx.gbChkDly[73] = 0;
		}
	}		
	
	//放电低温预警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempEarlyWarn)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempEarlyWarn)	
		{
			gAlarmCtx.gbChkDly[74] ++;
			if(gAlarmCtx.gbChkDly[74] > 15) 
			{
				gAlarmCtx.gbChkDly[74] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempEarlyWarn = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[74] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempEarlyWarn)
		{
			gAlarmCtx.gbChkDly[74] ++;
			if(gAlarmCtx.gbChkDly[74] > 15)
			{
				gAlarmCtx.gbChkDly[74] = 0;				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempEarlyWarn = 1;
			} 
		}else
		{
			gAlarmCtx.gbChkDly[74] = 0;
		}
	}
	
	//放电低温告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempAlarm)	
		{
			gAlarmCtx.gbChkDly[14] ++;
			if(gAlarmCtx.gbChkDly[14] > 50) 
			{
				gAlarmCtx.gbChkDly[14] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_UNDER_TEMP);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[14] = 0;
		}	
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempAlarm)
		{
			gAlarmCtx.gbChkDly[15] ++;
			if(gAlarmCtx.gbChkDly[15] > 50)
			{
				gAlarmCtx.gbChkDly[15] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm = 1;
				if(g_Data.Sys.MinTempInPack > 0) {
					g_Data.Sys.BmsDis_UT_Num = (g_Data.Sys.MinTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MinTempInPackNum;
				}else {
					g_Data.Sys.BmsDis_UT_Num = 0;
				}
				fnWarnRecStore(DISCHARGE_UNDER_TEMP, g_Data.Sys.BmsDis_UT_Num);
			} 
		}else
		{
			gAlarmCtx.gbChkDly[15] = 0;
		}
	}
	
	//放电低温保护/不可放电
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempP)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempP)
		{
			gAlarmCtx.gbChkDly[16] ++;
			if(gAlarmCtx.gbChkDly[16] > 50)
			{
				gAlarmCtx.gbChkDly[16] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempP = 0;
				fnCurAlm_DelOne(DISCHARGE_UNDER_TEMP_P, g_Data.Sys.BmsDis_UT_P_Num);
				fnWarnRecStore(DISCHARGE_UNDER_TEMP_P_OK, g_Data.Sys.BmsDis_UT_P_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_UNDER_TEMP_P);	
			}	
		}else
		{
			gAlarmCtx.gbChkDly[16] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempP)
		{
			gAlarmCtx.gbChkDly[17] ++;
			if(gAlarmCtx.gbChkDly[17] > 50)
			{
				gAlarmCtx.gbChkDly[17] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempP = 1;	
				if(g_Data.Sys.MinTempInPack > 0) {
					g_Data.Sys.BmsDis_UT_P_Num = (g_Data.Sys.MinTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MinTempInPackNum;
				}else {
					g_Data.Sys.BmsDis_UT_P_Num = 0;
				}
				fnWarnRecStore(DISCHARGE_UNDER_TEMP_P, g_Data.Sys.BmsDis_UT_P_Num);
				fnCurAlm_AddOne(DISCHARGE_UNDER_TEMP_P, g_Data.Sys.BmsDis_UT_P_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[17] = 0;
		}
	}

/**************************   充电温度     *****************/
	//充电过温/开启风机（不需告警）	
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempStartFan)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempStartFan)
		{
			gAlarmCtx.gbChkDly[18] ++;
			if(gAlarmCtx.gbChkDly[18] > 50)
			{
				gAlarmCtx.gbChkDly[18] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempStartFan = 0;						
			}
		}else
		{
			gAlarmCtx.gbChkDly[18] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempStartFan)
		{
			gAlarmCtx.gbChkDly[19] ++;
			if(gAlarmCtx.gbChkDly[19] > 50)
			{
				gAlarmCtx.gbChkDly[19] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempStartFan = 1;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[19] = 0;
		}
	}		
	
	//充电过温/告警	
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempAlarm)
		{
			gAlarmCtx.gbChkDly[20] ++;
			if(gAlarmCtx.gbChkDly[20] > 50)
			{
				gAlarmCtx.gbChkDly[20] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_TEMP);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[20] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempAlarm)
		{
			gAlarmCtx.gbChkDly[21] ++;
			if(gAlarmCtx.gbChkDly[21] > 50)
			{
				gAlarmCtx.gbChkDly[21] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm = 1;
				
				if(g_Data.Sys.gbBattSta != DISCHG_MODE) 
				{
					if(g_Data.Sys.MaxTempInPack > 0) {
						g_Data.Sys.BmsChg_OT_Num = (g_Data.Sys.MaxTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MaxTempInPackNum;
					}else {
						g_Data.Sys.BmsChg_OT_Num = 0;
					}
					fnWarnRecStore(CHARGE_OVER_TEMP, g_Data.Sys.BmsChg_OT_Num);
				}
			}
		}else
		{
			gAlarmCtx.gbChkDly[21] = 0;
		}
	}

	//充电过温保护/不可充电	
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempP)
		{
			gAlarmCtx.gbChkDly[22] ++;
			if(gAlarmCtx.gbChkDly[22] >50)
			{
				gAlarmCtx.gbChkDly[22] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP = 0;				
				fnCurAlm_DelOne(CHARGE_OVER_TEMP_P, g_Data.Sys.BmsChg_OT_P_Num);
				fnWarnRecStore(CHARGE_OVER_TEMP_P_OK, g_Data.Sys.BmsChg_OT_P_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_TEMP_P);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[22] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempP)
		{
			gAlarmCtx.gbChkDly[23] ++;
			if(gAlarmCtx.gbChkDly[23] > 50)
			{
				gAlarmCtx.gbChkDly[23] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP = 1;
				
				if(g_Data.Sys.MaxTempInPack > 0) {
					g_Data.Sys.BmsChg_OT_P_Num = (g_Data.Sys.MaxTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MaxTempInPackNum;
				}else {
					g_Data.Sys.BmsChg_OT_P_Num = 0;
				}
				fnWarnRecStore(CHARGE_OVER_TEMP_P, g_Data.Sys.BmsChg_OT_P_Num);	
				fnCurAlm_AddOne(CHARGE_OVER_TEMP_P, g_Data.Sys.BmsChg_OT_P_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[23] = 0;
		}
	}

	//充电低温启动加热
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempHeat)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempHeat)
		{
			gAlarmCtx.gbChkDly[70] ++;
			if(gAlarmCtx.gbChkDly[70] > 50)
			{
				gAlarmCtx.gbChkDly[70] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempHeat = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[70] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempHeat)
		{
			gAlarmCtx.gbChkDly[71] ++;
			if(gAlarmCtx.gbChkDly[71] > 50)
			{
				gAlarmCtx.gbChkDly[71] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempHeat = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[71] = 0;
		}
	}
	
	//充电低温/告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempAlarm)
		{
			gAlarmCtx.gbChkDly[24] ++;
			if(gAlarmCtx.gbChkDly[24] > 50)
			{
				gAlarmCtx.gbChkDly[24] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_UNDER_TEMP);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[24] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempAlarm)
		{
			gAlarmCtx.gbChkDly[24] ++;
			if(gAlarmCtx.gbChkDly[24] > 50)
			{
				gAlarmCtx.gbChkDly[24] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm = 1;
				if(g_Data.Sys.MinTempInPack > 0) {
					g_Data.Sys.BmsChg_UT_Num = (g_Data.Sys.MinTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MinTempInPackNum;
				}else {
					g_Data.Sys.BmsChg_UT_Num = 0;
				}
				fnWarnRecStore(CHARGE_UNDER_TEMP, g_Data.Sys.BmsChg_UT_Num);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[24] = 0;
		}
	}
	

	//充电低温保护/不可充电
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempP)
		{
			gAlarmCtx.gbChkDly[26] ++;
			if(gAlarmCtx.gbChkDly[26] > 50)
			{
				gAlarmCtx.gbChkDly[26] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP = 0;
				fnCurAlm_DelOne(CHARGE_UNDER_TEMP_P, g_Data.Sys.BmsChg_UT_P_Num);
				fnWarnRecStore(CHARGE_UNDER_TEMP_P_OK, g_Data.Sys.BmsChg_UT_P_Num);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_UNDER_TEMP_P);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[26] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempP)
		{
			gAlarmCtx.gbChkDly[26] ++;
			if(gAlarmCtx.gbChkDly[26] > 50)
			{
				gAlarmCtx.gbChkDly[26] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP = 1;
				if(g_Data.Sys.MinTempInPack > 0) {
					g_Data.Sys.BmsChg_UT_P_Num = (g_Data.Sys.MinTempInPack-1) * BAT_TEMP_SENSOR_NUM + g_Data.Sys.MinTempInPackNum;
				}else {
					g_Data.Sys.BmsChg_UT_P_Num = 0;
				}
				fnWarnRecStore(CHARGE_UNDER_TEMP_P, g_Data.Sys.BmsChg_UT_P_Num);	
				fnCurAlm_AddOne(CHARGE_UNDER_TEMP_P, g_Data.Sys.BmsChg_UT_P_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[26] = 0;
		}
	}
	
	//风道温度差告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.WindPassT_DiffAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.WindPassT_DiffAlarm)
		{
			gAlarmCtx.gbChkDly[27] ++;
			if(gAlarmCtx.gbChkDly[27] > 50)
			{
				gAlarmCtx.gbChkDly[27] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.WindPassT_DiffAlarm = 0;						
			}
		}else
		{
			gAlarmCtx.gbChkDly[27] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.WindPassT_DiffAlarm)
		{
			gAlarmCtx.gbChkDly[27] ++;
			if(gAlarmCtx.gbChkDly[27] > 50)
			{
				gAlarmCtx.gbChkDly[27] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.WindPassT_DiffAlarm = 1;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[27] = 0;
		}
	}		

	//所有位置温度差告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.TempDiffAlarm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.TempDiffAlarm)
		{
			gAlarmCtx.gbChkDly[25] ++;
			if(gAlarmCtx.gbChkDly[25] > 50)
			{
				gAlarmCtx.gbChkDly[25] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.TempDiffAlarm = 0;						
			}
		}else
		{
			gAlarmCtx.gbChkDly[25] = 0;
		}		
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.TempDiffAlarm)
		{
			gAlarmCtx.gbChkDly[25] ++;
			if(gAlarmCtx.gbChkDly[25] > 50)
			{
				gAlarmCtx.gbChkDly[25] = 0;

				g_Data.Sys.BattAlarmSta.TempSta.Bit.TempDiffAlarm = 1;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[25] = 0;
		}
	}
	//动力插件过温告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverAlm)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverAlm)
		{
			gAlarmCtx.gbChkDly[77] ++;
			if(gAlarmCtx.gbChkDly[77] > 50)
			{
				gAlarmCtx.gbChkDly[77] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverAlm = 0;
				fnCurAlm_DelOne(POW_CONN_TEMP_OVER_ALM, g_Data.Sys.PowConnOT_A_Num);
				g_Data.Sys.glExiAlmList2 &= ~((uint64_t)1 << (POW_CONN_TEMP_OVER_ALM - CAN_ALARM_OFFSET));	
			}
		}else
		{
			gAlarmCtx.gbChkDly[77] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverAlm)
		{
			gAlarmCtx.gbChkDly[77] ++;
			if(gAlarmCtx.gbChkDly[77] > 50)
			{
				gAlarmCtx.gbChkDly[77] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverAlm = 1;
				if(g_Data.Sys.PowConnTempMaxPackNum > 0) {
					g_Data.Sys.PowConnOT_A_Num = (g_Data.Sys.PowConnTempMaxPackNum-1) * SYS_II_TEMP_SENSOR_NUM + g_Data.Sys.PowConnTempMaxCellNum;
				}else {
					g_Data.Sys.PowConnOT_A_Num = 0;
				}
				fnWarnRecStore(POW_CONN_TEMP_OVER_ALM, g_Data.Sys.PowConnOT_A_Num);	
				fnCurAlm_AddOne(POW_CONN_TEMP_OVER_ALM, g_Data.Sys.PowConnOT_A_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[77] = 0;
		}
	}

	//动力插件过温禁充禁放
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverF)
		{
			gAlarmCtx.gbChkDly[78] ++;
			if(gAlarmCtx.gbChkDly[78] > 50)
			{
				gAlarmCtx.gbChkDly[78] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF = 0;
				fnCurAlm_DelOne(POW_CONN_TEMP_OVER_F, g_Data.Sys.PowConnOT_F_Num);
				g_Data.Sys.glExiAlmList2 &= ~((uint64_t)1 << (POW_CONN_TEMP_OVER_F - CAN_ALARM_OFFSET));	
			}
		}else
		{
			gAlarmCtx.gbChkDly[78] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverF)
		{
			gAlarmCtx.gbChkDly[78] ++;
			if(gAlarmCtx.gbChkDly[78] > 50)
			{
				gAlarmCtx.gbChkDly[78] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF = 1;
				if(g_Data.Sys.PowConnTempMaxPackNum > 0) {
					g_Data.Sys.PowConnOT_F_Num = (g_Data.Sys.PowConnTempMaxPackNum-1) * SYS_II_TEMP_SENSOR_NUM + g_Data.Sys.PowConnTempMaxCellNum;
				}else {
					g_Data.Sys.PowConnOT_F_Num = 0;
				}
				fnWarnRecStore(POW_CONN_TEMP_OVER_F, g_Data.Sys.PowConnOT_F_Num);	
				fnCurAlm_AddOne(POW_CONN_TEMP_OVER_F, g_Data.Sys.PowConnOT_F_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[78] = 0;
		}
	}
	
		//动力插件过温告警
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverP)
	{
		if(!g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverP)
		{
			gAlarmCtx.gbChkDly[79] ++;
			if(gAlarmCtx.gbChkDly[79] > 50)
			{
				gAlarmCtx.gbChkDly[79] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverP = 0;
				fnCurAlm_DelOne(POW_CONN_TEMP_OVER_P, g_Data.Sys.PowConnOT_P_Num);
				g_Data.Sys.glExiAlmList2 &= ~((uint64_t)1 << (POW_CONN_TEMP_OVER_P - CAN_ALARM_OFFSET));	
			}
		}else
		{
			gAlarmCtx.gbChkDly[79] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverP)
		{
			gAlarmCtx.gbChkDly[79] ++;
			if(gAlarmCtx.gbChkDly[79] > 50)
			{
				gAlarmCtx.gbChkDly[79] = 0;
				
				g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverP = 1;
				if(g_Data.Sys.PowConnTempMaxPackNum > 0) {
					g_Data.Sys.PowConnOT_P_Num = (g_Data.Sys.PowConnTempMaxPackNum-1) * SYS_II_TEMP_SENSOR_NUM + g_Data.Sys.PowConnTempMaxCellNum;
				}else {
					g_Data.Sys.PowConnOT_P_Num = 0;
				}
				fnWarnRecStore(POW_CONN_TEMP_OVER_P, g_Data.Sys.PowConnOT_P_Num);	
				fnCurAlm_AddOne(POW_CONN_TEMP_OVER_P, g_Data.Sys.PowConnOT_P_Num);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[79] = 0;
		}
	}
	
/**********************     过流保护       *************************/	
	//充电过流预警	
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A)
		{
			gAlarmCtx.gbChkDly[28] ++;
			if(gAlarmCtx.gbChkDly[28] >  300)
			{
				gAlarmCtx.gbChkDly[28] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A = 0;
				fnWarnRecStore(CHARGE_CURR_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_CURR);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[28] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A)
		{
			gAlarmCtx.gbChkDly[29] ++;
			if(gAlarmCtx.gbChkDly[29] > 20)
			{
				gAlarmCtx.gbChkDly[29] = 0;
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A = 1;
				
				
				fnWarnRecStore(CHARGE_OVER_CURR, 0);					
				g_Data.Flags.ChgOverCurrCnt++;
			}
		}else
		{
			gAlarmCtx.gbChkDly[29] = 0;
		}
	}	
	
	//充电过流1级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1)
		{
			gAlarmCtx.gbChkDly[30] ++;
			if(gAlarmCtx.gbChkDly[30] > 100)
			{
				gAlarmCtx.gbChkDly[30] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1 = 0;
				fnCurAlm_DelOne(CHARGE_OVER_CURR_P1, 0);
				fnWarnRecStore(CHARGE_OVER_CURR_P1_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_CURR_P1);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[30] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1)
		{
			gAlarmCtx.gbChkDly[31] ++;
			if(gAlarmCtx.gbChkDly[31] > 100)
			{
				gAlarmCtx.gbChkDly[31] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1 = 1;
				fnWarnRecStore(CHARGE_OVER_CURR_P1, 0);
				fnCurAlm_AddOne(CHARGE_OVER_CURR_P1, 0);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[31] = 0;
		}
	}	
	
	//充电过流2级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2)
		{
			gAlarmCtx.gbChkDly[32] ++;
			if(gAlarmCtx.gbChkDly[32] > 50)
			{
				gAlarmCtx.gbChkDly[32] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2 = 0;
				fnCurAlm_DelOne(CHARGE_OVER_CURR_P2, 0);
				fnWarnRecStore(CHARGE_OVER_CURR_P2_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_CURR_P2);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[32] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2)
		{
			gAlarmCtx.gbChkDly[33] ++;
			if(gAlarmCtx.gbChkDly[33] > 50)
			{
				gAlarmCtx.gbChkDly[33] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2 = 1;
				fnWarnRecStore(CHARGE_OVER_CURR_P2, 0);	
				fnCurAlm_AddOne(CHARGE_OVER_CURR_P2, 0);
			}
		}else
		{
			gAlarmCtx.gbChkDly[33] = 0;
		}
	}	
	
	//充电过流3级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3)
		{
			gAlarmCtx.gbChkDly[34] ++;
			if(gAlarmCtx.gbChkDly[34] > 5)
			{
				gAlarmCtx.gbChkDly[34] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3 = 0;
				fnCurAlm_DelOne(CHARGE_OVER_CURR_P3, 0);
				fnWarnRecStore(CHARGE_OVER_CURR_P3_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_OVER_CURR_P3);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[34] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3)
		{
			gAlarmCtx.gbChkDly[35] ++;
			if(gAlarmCtx.gbChkDly[35] > 5)
			{
				gAlarmCtx.gbChkDly[35] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3 = 1;
				fnWarnRecStore(CHARGE_OVER_CURR_P3, 0);	
				fnCurAlm_AddOne(CHARGE_OVER_CURR_P3, 0);
			}
		}else
		{
			gAlarmCtx.gbChkDly[35] = 0;
		}
	}	
	
	//放电过流预警
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A)
		{
			gAlarmCtx.gbChkDly[36] ++;
			if(gAlarmCtx.gbChkDly[36] > 600)
			{
				gAlarmCtx.gbChkDly[36] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A = 0;
				fnWarnRecStore(DISCHARGE_CURR_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_CURR);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[36] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A)
		{
			gAlarmCtx.gbChkDly[37] ++;
			if(gAlarmCtx.gbChkDly[37] > 10)
			{
				gAlarmCtx.gbChkDly[37] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A = 1;
				fnWarnRecStore(DISCHARGE_OVER_CURR, 0);	
				g_Data.Flags.DisOverCurrCnt++;				
			}
		}else
		{
			gAlarmCtx.gbChkDly[37] = 0;
		}
	}	
	
	//放电过流1级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1)
		{
			gAlarmCtx.gbChkDly[38] ++;
			if(gAlarmCtx.gbChkDly[38] > 100)
			{
				gAlarmCtx.gbChkDly[38] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1 = 0;
				fnCurAlm_DelOne(DISCHARGE_OVER_CURR_P1, 0);
				fnWarnRecStore(DISCHARGE_OVER_CURR_P1_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_CURR_P1);					
			}
		}else
		{
			gAlarmCtx.gbChkDly[38] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1)
		{
			gAlarmCtx.gbChkDly[39] ++;
			if(gAlarmCtx.gbChkDly[39] > 100)
			{
				gAlarmCtx.gbChkDly[39] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1 = 1;				
				fnWarnRecStore(DISCHARGE_OVER_CURR_P1, 0);
				fnCurAlm_AddOne(DISCHARGE_OVER_CURR_P1, 0);			
			}
		}else
		{
			gAlarmCtx.gbChkDly[39] = 0;
		}
	}		

	//放电过流2级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2)
		{
			gAlarmCtx.gbChkDly[40] ++;
			if(gAlarmCtx.gbChkDly[40] > 10)
			{
				gAlarmCtx.gbChkDly[40] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2 = 0;
				fnCurAlm_DelOne(DISCHARGE_OVER_CURR_P2, 0);
				fnWarnRecStore(DISCHARGE_OVER_CURR_P2_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_CURR_P2);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[40] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2)
		{
			gAlarmCtx.gbChkDly[41] ++;
			if(gAlarmCtx.gbChkDly[41] > 10)
			{
				gAlarmCtx.gbChkDly[41] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2 = 1;	
				fnWarnRecStore(DISCHARGE_OVER_CURR_P2, 0);	
				fnCurAlm_AddOne(DISCHARGE_OVER_CURR_P2, 0);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[41] = 0;
		}
	}	

	//放电过流3级保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
	{
		if(!g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3)
		{
			gAlarmCtx.gbChkDly[66] ++;
			if(gAlarmCtx.gbChkDly[66] > 10)
			{
				gAlarmCtx.gbChkDly[66] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3 = 0;
//				fnCurAlm_DelOne(DISCHARGE_OVER_CURR_P2, 0);
//				fnWarnRecStore(DISCHARGE_OVER_CURR_P2_OK, 0);
//				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHARGE_OVER_CURR_P2);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[66] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3)
		{
			gAlarmCtx.gbChkDly[67] ++;
			if(gAlarmCtx.gbChkDly[67] > 10)
			{
				gAlarmCtx.gbChkDly[67] = 0;
				
				g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3 = 1;	
//				fnWarnRecStore(DISCHARGE_OVER_CURR_P2, 0);	
//				fnCurAlm_AddOne(DISCHARGE_OVER_CURR_P2, 0);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[67] = 0;
		}
	}
	
/**********************     过压保护       *************************/
	//总过压禁充，充电电压限制
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg)
		{
			gAlarmCtx.gbChkDly[42] ++;
			if(gAlarmCtx.gbChkDly[42] > 3)
			{
				gAlarmCtx.gbChkDly[42] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg = 0;	
			}
		}else
		{
			gAlarmCtx.gbChkDly[42] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg)
		{
			gAlarmCtx.gbChkDly[42] ++;
			if(gAlarmCtx.gbChkDly[42] > 3)
			{
				gAlarmCtx.gbChkDly[42] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[42] = 0;
		}
	}
	
	//总电压过压预警
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_A)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A)
		{
			gAlarmCtx.gbChkDly[43] ++;
			if(gAlarmCtx.gbChkDly[43] > 10)
			{
				gAlarmCtx.gbChkDly[43] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_A = 0;
				fnWarnRecStore(BAT_VOLT_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_OVER_VOLT);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[43] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A)
		{
			gAlarmCtx.gbChkDly[43] ++;
			if(gAlarmCtx.gbChkDly[43] > 10)
			{
				gAlarmCtx.gbChkDly[43] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_A = 1;	
				fnWarnRecStore(BAT_OVER_VOLT, 0);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[43] = 0;
		}
	}	

	//总电压过压保护 pos
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P)
		{
			gAlarmCtx.gbChkDly[44] ++;
			if(gAlarmCtx.gbChkDly[44] > 30)
			{
				gAlarmCtx.gbChkDly[44] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[44] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P)
		{
			gAlarmCtx.gbChkDly[44] ++;
			if(gAlarmCtx.gbChkDly[44] > 30)
			{
				gAlarmCtx.gbChkDly[44] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P = 1;	
			}
		}else
		{
			gAlarmCtx.gbChkDly[44] = 0;
		}
	}
	
	
	//总电压过压保护 Neg
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG)
		{
			if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P_NEG)
			{
				gAlarmCtx.gbChkDly[60] ++;
				if(gAlarmCtx.gbChkDly[60] > 30)
				{
					gAlarmCtx.gbChkDly[60] = 0;
					g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[60] = 0;
			}
		}else
		{
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P_NEG)
			{
				gAlarmCtx.gbChkDly[60] ++;
				if(gAlarmCtx.gbChkDly[60] > 30)
				{
					gAlarmCtx.gbChkDly[60] = 0;
					g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG = 1;
				}
			}else
			{
				gAlarmCtx.gbChkDly[60] = 0;
			}
		}
	}
		
	//总电压高压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P)
		{
			gAlarmCtx.gbChkDly[45] ++;
			if(gAlarmCtx.gbChkDly[45] > 20)
			{
				gAlarmCtx.gbChkDly[45] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P = 0;
				fnCurAlm_DelOne(BAT_OVER_VOLT_P, 0);
				fnWarnRecStore(BAT_OVER_VOLT_P_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_OVER_VOLT_P);
			}
		}else
		{
			gAlarmCtx.gbChkDly[45] = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P)
		{
			gAlarmCtx.gbChkDly[45] ++;
			if(gAlarmCtx.gbChkDly[45] > 20)
			{
				gAlarmCtx.gbChkDly[45] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P = 1;	
				fnWarnRecStore(BAT_OVER_VOLT_P, 0);
				fnCurAlm_AddOne(BAT_OVER_VOLT_P, 0);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[45] = 0;
		}
	}

	//总电压欠压禁放
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis)
		{
			gAlarmCtx.gbChkDly[46] ++;
			if(gAlarmCtx.gbChkDly[46] > 10)
			{
				gAlarmCtx.gbChkDly[46] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis = 0;		
			}
		}else
		{
			gAlarmCtx.gbChkDly[46] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis)
		{
			gAlarmCtx.gbChkDly[46] ++;
			if(gAlarmCtx.gbChkDly[46] > 10)
			{
				gAlarmCtx.gbChkDly[46] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis = 1;
			}
		}else
		{
			gAlarmCtx.gbChkDly[46] = 0;
		}
	}
	
	//总电压欠压预警
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A)
		{
			gAlarmCtx.gbChkDly[47] ++;
			if(gAlarmCtx.gbChkDly[47] > 10)
			{
				gAlarmCtx.gbChkDly[47] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A = 0;
				fnWarnRecStore(BAT_VOLT_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_UNDER_VOLT);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[47] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A)
		{
			gAlarmCtx.gbChkDly[47] ++;
			if(gAlarmCtx.gbChkDly[47] > 10)
			{
				gAlarmCtx.gbChkDly[47] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A = 1;	
				fnWarnRecStore(BAT_UNDER_VOLT, 0);		
			}
		}else
		{
			gAlarmCtx.gbChkDly[47] = 0;
		}
	}

	//总电压欠压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P)
		{
			gAlarmCtx.gbChkDly[48] ++;
			if(gAlarmCtx.gbChkDly[48] > 20)
			{
				gAlarmCtx.gbChkDly[48] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P = 0;	
			}
		}else
		{
			gAlarmCtx.gbChkDly[48] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P)
		{
			gAlarmCtx.gbChkDly[48] ++;
			if(gAlarmCtx.gbChkDly[48] > 20)
			{
				gAlarmCtx.gbChkDly[48] = 0;
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P = 1;	
			}
		}else
		{
			gAlarmCtx.gbChkDly[48] = 0;
		}
	}
	
	//总电压低压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P)
	{
		if(!g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P)
		{
			gAlarmCtx.gbChkDly[49] ++;
			if(gAlarmCtx.gbChkDly[49] > 20)
			{
				gAlarmCtx.gbChkDly[49] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P = 0;
				fnCurAlm_DelOne(BAT_UNDER_VOLT_P, 0);
//				fnWarnRecStore(BAT_OVER_VOLT_P_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_UNDER_VOLT_P);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[49] = 0;
		}			
	}else
	{
		if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P)
		{
			gAlarmCtx.gbChkDly[49] ++;
			if(gAlarmCtx.gbChkDly[49] > 20)
			{
				gAlarmCtx.gbChkDly[49] = 0;
				
				g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P = 1;	
				fnWarnRecStore(BAT_UNDER_VOLT_P, 0);
				fnCurAlm_AddOne(BAT_UNDER_VOLT_P, 0);				
			}
		}else
		{
			gAlarmCtx.gbChkDly[49] = 0;
		}
	}
	
	#ifdef BAT_FIRE_PTC_EN
	//消防异常
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal)
	{ 
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.Fire_Abnormal)
		{ // 无告警 
			gAlarmCtx.gbChkDly[50] ++;
			if(gAlarmCtx.gbChkDly[50] > 9)
			{
				gAlarmCtx.gbChkDly[50] = 0;
				
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal = 0;
				fnCurAlm_DelOne(FIRE_PROTECTION, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << FIRE_PROTECTION);	
			}
		}else
		{
			gAlarmCtx.gbChkDly[50] = 0;
		}			
	}else
	{ // 有消防告警
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.Fire_Abnormal)
		{
			gAlarmCtx.gbChkDly[51] ++;
			if(gAlarmCtx.gbChkDly[51] > 9)
			{
				gAlarmCtx.gbChkDly[51] = 0;
				
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal = 1;	
				fnWarnRecStore(FIRE_PROTECTION, 0); // 告警原因
				fnCurAlm_AddOne(FIRE_PROTECTION, 0); //增加一个告警				
			}
		}else
		{
			gAlarmCtx.gbChkDly[51] = 0;
		}
	}
	#endif
	
	//系统开启/停止
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.WorkOnOff)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.WorkOnOff)    //关机
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.WorkOnOff = 0;
			fnWarnRecStore(SYS_STOP, g_Data.Sys.BmsLockReason);
			fnCurAlm_AddOne(SYS_STOP, g_Data.Sys.BmsLockReason);
			g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << SYS_START);					
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.WorkOnOff)    //开机
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.WorkOnOff = 1;
			fnCurAlm_DelOne(SYS_STOP, g_Data.Sys.BmsLockReason);
			fnWarnRecStore(SYS_START, 0);
			g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << SYS_STOP);
		}
	}
	
	//风机状态
	if((g_Data.Flags.FanEn != 0)||(g_Data.Flags.SysFanStartup))
	{
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState = 1;
	}else{
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState = 0;
	}

/*************      模块通信告警       ***************/
	// BattPack 通信故障
	for(byI = 1; byI <= g_Para.basic.packNum; byI++)
	{
		if(g_Data.Sys.PackCommErrAlm & ((u32)1 << (byI-1)))
		{
			if(g_Data.Sys.PackCommErrChk & ((u32)1 << (byI-1)))  //通信正常
			{
				g_Data.Sys.PackCommErrAlm &= ~((u32)1 << (byI-1));
				
				fnCurAlm_DelOne(BSU_COMM_FAIL, byI);			
			}		
		}else if(!(g_Data.Sys.PackCommErrChk & ((u32)1 << (byI-1))))  //通信异常
		{
			g_Data.Sys.PackCommErrAlm |= ((u32)1 << (byI-1));
			
			//通信异常清空模组数据
			memset((u8*)&g_Data.Pack[byI-1].CellVolt[0], 0, sizeof(BAT_PACK_DAT));
			
			fnWarnRecStore(BSU_COMM_FAIL, byI);	
			fnCurAlm_AddOne(BSU_COMM_FAIL, byI);					
		}
	}
		
	//电池包个数更改时清除通信故障记录
	if(gAlarmCtx.LastBsuNum ^ g_Para.basic.packNum)
	{
		//提示通信正常
		g_Data.Sys.PackCommErrChk = 0xFFFF;
		
		//清当前告警记录
		for(byI = 1; byI <= gAlarmCtx.LastBsuNum; byI++)
		{
			if(g_Data.Sys.PackCommErrAlm & ((u16)1 << (byI-1)))
			{
				if(g_Data.Sys.PackCommErrChk & ((u16)1 << (byI-1)))  //通信正常
				{
					g_Data.Sys.PackCommErrAlm &= ~((u16)1 << (byI-1));
					
					fnCurAlm_DelOne(BSU_COMM_FAIL, byI);			
				}		
			}
		}
		
		//提示通信正常
		g_Data.Sys.PackCommErrAlm = 0;
		
		gAlarmCtx.LastBsuNum = g_Para.basic.packNum;
	}
	
	if(g_Data.Sys.glExiAlmList & ((uint64_t)1 << BSU_COMM_FAIL))
	{
		if(fnCommPackAlm())
		{
			g_Data.Sys.glExiAlmList &= ~(((uint64_t)1 << BSU_COMM_FAIL));
			fnWarnRecStore(BMU_COMM_OK, 0);	
		}		
	}
	
	
/*************      模块风机告警       ***************/	
	
	
	for(byI = 1; byI <= g_Para.basic.packNum; byI++)
	{
		if(g_Data.Sys.PackFanFaultAlm & ((u32)1 << (byI-1)))
		{
			if(!(g_Data.Sys.PackFanFaultChk & ((u32)1 << (byI-1))))  //风机正常
			{			
					g_Data.Sys.PackFanFaultAlm &= ~((u32)1 << (byI-1));			
					fnCurAlm_DelOne(PACK_FAN_FAULT, byI);				
			}		
		}else if(g_Data.Sys.PackFanFaultChk & ((u32)1 << (byI-1)))  //风机故障
		{
				g_Data.Sys.PackFanFaultAlm |= ((u32)1 << (byI-1));				
				fnWarnRecStore(PACK_FAN_FAULT, byI);	
				fnCurAlm_AddOne(PACK_FAN_FAULT, byI);					
		}
	}
	
	if(!g_Data.Sys.PackFanFaultChk)  //风机正常
	{
		g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (PACK_FAN_FAULT-CAN_ALARM_OFFSET));
	}else{
		g_Data.Sys.glExiAlmList2 |= ((u32)1 << (PACK_FAN_FAULT-CAN_ALARM_OFFSET));
	}
		
/*************      模块保险温度高告警       ***************/	// 
	for(byI = 1; byI <= g_Para.basic.packNum; byI++)
	{
		if(g_Data.Sys.PackFuseTempHAlm & ((u32)1 << (byI-1)))
		{
			if(!(g_Data.Sys.PackFuseTempHChk & ((u32)1 << (byI-1))))  //保险温度正常
			{
					g_Data.Sys.PackFuseTempHAlm &= ~((u32)1 << (byI-1));
					fnCurAlm_DelOne(PACK_FUSE_TEMP_H, byI);						
			}		
		}else if(g_Data.Sys.PackFuseTempHChk & ((u32)1 << (byI-1)))  
		{				
				g_Data.Sys.PackFuseTempHAlm |= ((u32)1 << (byI-1));			
				fnWarnRecStore(PACK_FUSE_TEMP_H, byI);	
				fnCurAlm_AddOne(PACK_FUSE_TEMP_H, byI);						
		}
	}
	if(!g_Data.Sys.PackFuseTempHChk)  //
	{
		g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (PACK_FUSE_TEMP_H-CAN_ALARM_OFFSET));
	}else{
		g_Data.Sys.glExiAlmList2 |= ((u32)1 << (PACK_FUSE_TEMP_H-CAN_ALARM_OFFSET));
	}
	
/*************      并机通信告警       ***************/
	//并机通信异常
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{
		if(g_BmsParallDeal.ParallCommOnlineAlm & ((u16)1 << byI))	//注:1表示通信异常
		{
			if(g_BmsParallDeal.ParallCommOnlineChk & ((u16)1 << byI))  //注:1表示通信正常
			{
				g_BmsParallDeal.ParallCommOnlineAlm &= ~((u16)1 << byI);
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.ParallCommOnlineAlm = 0 ; // 并机通信正常
				
				fnCurAlm_DelOne(PARALLEL_COMM_ERR, byI);			
			}		
		}else if(!(g_BmsParallDeal.ParallCommOnlineChk & ((u16)1 << byI)))
		{
			g_BmsParallDeal.ParallCommOnlineAlm |= ((u16)1 << byI);
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.ParallCommOnlineAlm = 1 ; // 并机地址异常
			fnWarnRecStore(PARALLEL_COMM_ERR, byI);	
			fnCurAlm_AddOne(PARALLEL_COMM_ERR, byI);	
			
		}
	}
	//并机个数更改时清除通信故障记录
	if(gAlarmCtx.LastParallNum ^ g_Para.basic.BMS_NUM)
	{
		//提示通信正常
		g_BmsParallDeal.ParallCommOnlineChk = 0xFFFF;
		
		//清当前告警记录
		for(byI = 1; byI <= gAlarmCtx.LastParallNum; byI++)
		{
			if(g_BmsParallDeal.ParallCommOnlineAlm & ((u16)1 << byI))
			{
				if(g_BmsParallDeal.ParallCommOnlineChk & ((u16)1 << byI))  //通信正常
				{
					g_BmsParallDeal.ParallCommOnlineAlm &= ~((u16)1 << byI);
					fnCurAlm_DelOne(PARALLEL_COMM_ERR, byI);			
				}		
			}
			g_BmsParallData[byI].CommErrCount = 0;
		}

		//提示通信正常
		g_BmsParallDeal.ParallCommOnlineAlm = 0;
		
		gAlarmCtx.LastParallNum = g_Para.basic.BMS_NUM;
	}

	if(g_Data.Sys.glExiAlmList & ((uint64_t)1 << PARALLEL_COMM_ERR))
	{
		if(fnCommParallelAlm())
		{
			g_Data.Sys.glExiAlmList &= ~(((uint64_t)1 << PARALLEL_COMM_ERR));
		}		
	}
	
/************* end ***************/

	//并机地址冲突
	if(g_BmsParallDeal.ParallAddrCOnflictAlm)
	{
		if(!g_BmsParallDeal.ParallAddrCOnflictChk)
		{
			g_BmsParallDeal.ParallAddrCOnflictAlm = 0;
			
			fnCurAlm_DelOne(PARALLEL_ADDR_CONFLICT, 0);
			g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << PARALLEL_ADDR_CONFLICT);
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.ParallAddOnlineAlm = 0; // 并机地址合法
			
		}
	}else
	{
		if(g_BmsParallDeal.ParallAddrCOnflictChk)
		{
			g_BmsParallDeal.ParallAddrCOnflictAlm = 1;
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.ParallAddOnlineAlm = 1; //并机地址异常
			fnCurAlm_AddOne(PARALLEL_ADDR_CONFLICT, 0);				
			fnWarnRecStore(PARALLEL_ADDR_CONFLICT, 0);
		}
	}
	
	// SOC过低
	if(g_Data.Sys.BattCheckSta.OtherSta.Bit.SOCTooLowAlm)
	{
		if(g_Data.Sys.gbBattSta > STANDBY_MODE)
		{
			if(!g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm)
			{
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm = 1;
				fnWarnRecStore(BAT_SOC_TOO_LOW, 0);		
			}
		}else
		{
			if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm)
			{
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm = 0;
				fnWarnRecStore(BAT_SOC_OK, 0);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_SOC_TOO_LOW);
			}
		}
	}else
	{
		if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm = 0;
			fnWarnRecStore(BAT_SOC_OK, 0);
			g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BAT_SOC_TOO_LOW);
		}
	}	
	
	if(g_Para.basic.breakerPointEn == 1)
	{
		//断路器闭合
		if(g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOn)
		{
			if(!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))
			{
				g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOn = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BREAKER_ON);
			}
		}else
		{
			if(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH)
			{
				gAlarmCtx.gbChkDly[54]++;
				if(gAlarmCtx.gbChkDly[54] >= 6)
				{
					gAlarmCtx.gbChkDly[54] = 0;
					g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOn = 1;
					fnWarnRecStore(BREAKER_ON, 0);		//断路器闭合提示	
				}
			}
		}
			
		//断路器断开
		if(g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOff)
		{
			if(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH)
			{
				g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOff = 0;
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << BREAKER_OFF);
			}
		}else
		{			
			if(!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))
			{
				gAlarmCtx.gbChkDly[55]++;
				if(gAlarmCtx.gbChkDly[55] >= 6)
				{
					gAlarmCtx.gbChkDly[55] = 0;
					g_Data.Sys.RelayStu.InRelayStu.Bit.BreakerOff = 1;
					fnWarnRecStore(BREAKER_OFF, g_Data.Sys.BmsTripReason);		//断路器断开提示						
				}
			}
		}
	}
		
/*******************单边/正边接触器****************************/	
	
	//放电接触器吸合故障
	if(!g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOn)	
	{
		if(g_Data.Flags.DischgRlyCtrlPos)		//吸合动作命令已下达
		{
			if(!(g_Data.Sys.RelaySta & DIS_CHG_CONTACT1_STA))
			{
				gAlarmCtx.gbChkDly[56] ++;
				if(gAlarmCtx.gbChkDly[56] > 50)
				{
					gAlarmCtx.gbChkDly[56] = 0;
					
					g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOn = 1;
					fnWarnRecStore(DISCHARGE_CONTACTOR_FAULT, POS_CONTACTOR_ON_FAULT);
					fnCurAlm_AddOne(DISCHARGE_CONTACTOR_FAULT, POS_CONTACTOR_ON_FAULT);						
				}
			}else
			{
				gAlarmCtx.gbChkDly[56] = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[56] = 0;
		}	
	}
	
	//放电接触器断开故障
	if(!g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOff)	
	{
		if(!g_Data.Flags.DischgRlyCtrlPos)		//断开动作命令已下达
		{
			if(g_Data.Sys.RelaySta & DIS_CHG_CONTACT1_STA)		
			{
				gAlarmCtx.gbChkDly[57] ++;
				if(gAlarmCtx.gbChkDly[57] > 50)
				{
					gAlarmCtx.gbChkDly[57] = 0;
					
					g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOff = 1;
					fnWarnRecStore(DISCHARGE_CONTACTOR_FAULT, POS_CONTACTOR_OFF_FAULT);
					fnCurAlm_AddOne(DISCHARGE_CONTACTOR_FAULT, POS_CONTACTOR_OFF_FAULT);						
				}
			}else
			{
				gAlarmCtx.gbChkDly[57] = 0;
			}			
		}else
		{
			gAlarmCtx.gbChkDly[57] = 0;
		}	
	}
		
	//pos充电接触器吸合故障
	if(!g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOn)	
	{
		if(g_Data.Flags.ChgRlyCtrlPos)	//吸合动作命令已下达
		{
			if(!(g_Data.Sys.RelaySta & CHG_CONTACT1_STA))
			{
				gAlarmCtx.gbChkDly[58] ++;
				if(gAlarmCtx.gbChkDly[58] > 50)
				{
					gAlarmCtx.gbChkDly[58] = 0;
					
					g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOn = 1;
					fnWarnRecStore(CHARGE_CONTACTOR_FAULT, POS_CONTACTOR_ON_FAULT);
					fnCurAlm_AddOne(CHARGE_CONTACTOR_FAULT, POS_CONTACTOR_ON_FAULT);						
				}
			}else
			{
				gAlarmCtx.gbChkDly[58] = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[58] = 0;
		}	
	}
	
	//pos充电接触器断开故障
	if(!g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOff)	
	{
		if(!g_Data.Flags.ChgRlyCtrlPos)		//断开动作命令已下达
		{
			if(g_Data.Sys.RelaySta & CHG_CONTACT1_STA)
			{
				gAlarmCtx.gbChkDly[59] ++;
				if(gAlarmCtx.gbChkDly[59] > 50)
				{
					gAlarmCtx.gbChkDly[59] = 0;
					
					g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOff = 1;
					fnWarnRecStore(CHARGE_CONTACTOR_FAULT, POS_CONTACTOR_OFF_FAULT);
					fnCurAlm_AddOne(CHARGE_CONTACTOR_FAULT, POS_CONTACTOR_OFF_FAULT);						
				}
			}else
			{
				gAlarmCtx.gbChkDly[59] = 0;
			}
		}else
		{
			gAlarmCtx.gbChkDly[59] = 0;
		}	
	}
	
/*************双边负边接触器***********/
	if(g_Para.basic.CenterLine)
	{
		//Neg放电接触器吸合故障
		if(!g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOn)
		{
			if(g_Data.Flags.DischgRlyCtrlNeg)	//吸合动作命令已下达
			{
				if(!(g_Data.Sys.RelaySta & DIS_CHG_CONTACT2_STA))
				{
					gAlarmCtx.gbChkDly[52] ++;
					if(gAlarmCtx.gbChkDly[52] > 50)
					{
						gAlarmCtx.gbChkDly[52] = 0;
						
						g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOn = 1;
						fnWarnRecStore(DISCHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_ON_FAULT);
						fnCurAlm_AddOne(DISCHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_ON_FAULT);						
					}
				}else
				{
					gAlarmCtx.gbChkDly[52] = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[52] = 0;
			}	
		}

		//Neg放电接触器断开故障
		if(!g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOff)
		{
			if(!g_Data.Flags.DischgRlyCtrlNeg)	//断开动作命令已下达
			{
				if(g_Data.Sys.RelaySta & DIS_CHG_CONTACT2_STA)
				{
					gAlarmCtx.gbChkDly[53] ++;
					if(gAlarmCtx.gbChkDly[53] > 50)
					{
						gAlarmCtx.gbChkDly[53] = 0;
						
						g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOff = 1;
						fnWarnRecStore(DISCHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_OFF_FAULT);
						fnCurAlm_AddOne(DISCHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_OFF_FAULT);						
					}
				}else
				{
					gAlarmCtx.gbChkDly[53] = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[53] = 0;
			}	
		}
	
		//Neg充电接触器吸合故障
		if(!g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOn)
		{
			if(g_Data.Flags.ChgRlyCtrlNeg)	//吸合动作命令已下达
			{
				if(!(g_Data.Sys.RelaySta & CHG_CONTACT2_STA))
				{
					gAlarmCtx.gbChkDly[62] ++;
					if(gAlarmCtx.gbChkDly[62] > 50)
					{
						gAlarmCtx.gbChkDly[62] = 0;
						
						g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOn = 1;
						fnWarnRecStore(CHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_ON_FAULT);
						fnCurAlm_AddOne(CHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_ON_FAULT);						
					}
				}else
				{
					gAlarmCtx.gbChkDly[62] = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[62] = 0;
			}	
		}

		//Neg充电接触器断开故障
		if(!g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOff)	
		{
			if(!g_Data.Flags.ChgRlyCtrlNeg)		//断开动作命令已下达
			{
				if(g_Data.Sys.RelaySta & CHG_CONTACT2_STA)
				{
					gAlarmCtx.gbChkDly[63] ++;
					if(gAlarmCtx.gbChkDly[63] > 50)
					{
						gAlarmCtx.gbChkDly[63] = 0;
						
						g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOff = 1;
						fnWarnRecStore(CHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_OFF_FAULT);
						fnCurAlm_AddOne(CHARGE_CONTACTOR_FAULT, NEG_CONTACTOR_OFF_FAULT);						
					}
				}else
				{
					gAlarmCtx.gbChkDly[63] = 0;
				}
			}else
			{
				gAlarmCtx.gbChkDly[63] = 0;
			}	
		}
	}
	
	/*************      CANHall通信告警       ***************/	
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallDataInvalid)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid)
		{
			gAlarmCtx.CanCommChkDly ++;
			if(gAlarmCtx.CanCommChkDly > 600)
			{
				gAlarmCtx.CanCommChkDly = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallDataInvalid = 0;
				fnCurAlm_DelOne(CAN_HALL_DATA_INVALID, 0);
				g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (CAN_HALL_DATA_INVALID-CAN_ALARM_OFFSET));				
			}
		}else
		{
			gAlarmCtx.CanCommChkDly = 0;
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid)
		{
			gAlarmCtx.CanCommChkDly ++;
			if(gAlarmCtx.CanCommChkDly > 600)
			{
				gAlarmCtx.CanCommChkDly = 0;
				g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallDataInvalid = 1;
				fnCurAlm_AddOne(CAN_HALL_DATA_INVALID, 0);	//数据无效
				fnWarnRecStore(CAN_HALL_DATA_INVALID, 0);				
			}
		}else
		{
			gAlarmCtx.CanCommChkDly = 0;
		}
	}
	
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallCommFault)
	{
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallCommFault = 0;
			fnCurAlm_DelOne(CAN_HALL_COMM_ERR, 0);
			g_Data.Sys.glExiAlmList2 &= ~((u32)1 << (CAN_HALL_COMM_ERR-CAN_ALARM_OFFSET));							
		}
	}else
	{
		if(g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallCommFault = 1;
			fnCurAlm_AddOne(CAN_HALL_COMM_ERR, 0);	//通信中断
			fnWarnRecStore(CAN_HALL_COMM_ERR, 0);							
		}
	}
	
	g_Data.Sys.BattAlarmSta.OtherSta.Bit.WaterImmersionAla =  ((g_Data.Sys.glExiAlmList>>42) & 0x01);
	g_Data.Sys.BattAlarmSta.OtherSta.Bit.WaterImmersionPro =   ((g_Data.Sys.glExiAlmList>>43) & 0x1);
	
	Beep_Ctrl();
	}
}

void Beep_Ctrl(void)
{
	static uint8_t  lastCounter = 0;//cnt = 0,flag = 0, 
	static uint8_t BeepCnt = 0, BeepFlag = 0;
//	uint16_t res;
    uint8_t i;
    uint8_t tmpAlmPrior = 0;
	uint8_t alarmCounter = 0; // 蜂鸣计数不包含SOC校准提示 lsy20261114
	
	// SOC校准提示增减不重新使能已有告警的蜂鸣 lsy20261114
	for(i=0; i<g_Data.gCurAlm.SaveCnt; i++)
	{
		if(g_Data.gCurAlm.Alarm[i].AlmNo != SOC_CALIBRATED)
			alarmCounter++;
	}
	// 当前实际告警数量发生改变时沿用原处理 lsy20261114
	if(lastCounter ^ alarmCounter)
    {
        if(alarmCounter > lastCounter)
        {
//			if(LimVal[PARAM_EnBeep] == 1)
				g_Data.Flags.BeepEn = BEEP_ENABLE;
        }
        lastCounter = alarmCounter;
    }
	
    for(i=0; i<g_Data.gCurAlm.SaveCnt; i++)
    {
		if(cbyaAlmStr[g_Data.gCurAlm.Alarm[i].AlmNo] > tmpAlmPrior)
		{
			tmpAlmPrior = cbyaAlmStr[g_Data.gCurAlm.Alarm[i].AlmNo];
		}
    }
	
	if(tmpAlmPrior >= KEY_ALARM)      // 关键报警
	{
		g_Data.Flags.BeepStyle = BEEP_CONTINUE;
		g_Data.Sys.AlarmSta = 3;				//关键报警运行状态显示为故障，普通报警运行状态显示为告警，提示及其他显示为正常	ds
		
//		AlmLedCtrl(1);
	}else if(tmpAlmPrior >= WEAK_ALARM)
	{
		g_Data.Flags.BeepStyle = BEEP_NONE;
		g_Data.Sys.AlarmSta = 2;			
//		AlmLedCtrl(0);
	}else
	{
		g_Data.Flags.BeepStyle = BEEP_NONE;
		g_Data.Sys.AlarmSta = 1;	

//		AlmLedCtrl(0);			
	}
	
	BeepCnt++;
//		if(! (BeepCnt % 5) )   //500ms
	if(BeepCnt >= 5)   //500ms //优化取余% //20220718, scf.
	{
		BeepCnt = 0;
		if(g_Data.Flags.BeepEn == BEEP_DISABLE)  //蜂鸣器关闭
		{
			BEEP_CTRL(0);
			if(g_Para.basic.CenterLine == 0)
			{						
				GRES_Alm_Ctrl(0);
			}
		}else   
		{
			switch(g_Data.Flags.BeepStyle)
			{
				case BEEP_SLOW:
					if(!BeepFlag) 	
					{
						BEEP_CTRL(1);
						if(g_Para.basic.CenterLine == 0)
						{						
							GRES_Alm_Ctrl(1);
						}
					}else
					{
						BEEP_CTRL(0);
						if(g_Para.basic.CenterLine == 0)
						{						
							GRES_Alm_Ctrl(0);
						}
					}

					BeepFlag = ~BeepFlag;
				break;
				case BEEP_CONTINUE:
					BEEP_CTRL(1);
					if(g_Para.basic.CenterLine == 0)
					{						
						GRES_Alm_Ctrl(1);
					}
				break;
				case BEEP_NONE:
					BEEP_CTRL(0);
					if(g_Para.basic.CenterLine == 0)
					{						
						GRES_Alm_Ctrl(0);
					}
				break;
			}
		}
	}

}

bool fnCommPackAlm(void)
{
	uint8_t byI,m;
	
	for(m=0, byI = 0; byI < g_Para.basic.packNum; byI++)
	{	
		if(!(g_Data.Sys.PackCommErrAlm & ((u32)1 << byI)))  //通信正常
		{
			m++;		
		}	
	}
	
	if(m == g_Para.basic.packNum)
	{
		return TRUE;	
	}
		
	return FALSE;
}

bool fnCommParallelAlm(void)
{
	uint8_t byI,m;
	
	for(m=0, byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			m++;		
		}	
	}
	
	if(m == g_Para.basic.BMS_NUM)
	{
		return TRUE;
	}
		
	return FALSE;
}

void fnChkInRelaySta(void)
{
	static uint8_t InRlyChkCnt[3];
	u16 bDoAct[2]={0};	
	
	if(Timer_GetMsDif(gAlarmCtx.InRlyChkTim, Timer_GetMs()) > 50)
	{
		gAlarmCtx.InRlyChkTim = Timer_GetMs();
		
		//判断输入干接点1
		if((g_Data.Sys.RelaySta & IN_RLY1_STA) ^ (gAlarmCtx.RecRelaySta[0] & IN_RLY1_STA))
		{
			InRlyChkCnt[0] ++;
			if (InRlyChkCnt[0] > MAX_INRLY_CHK_CNT)
			{
				InRlyChkCnt[0] = 0;
				
				if (g_Para.basic.IN1S) {
					bDoAct[0] = 0;
				}else {
					bDoAct[0] = IN_RLY1_STA;
				}
				
				switch(g_Para.basic.IN1)
				{
				case DRY_IN_NONE://未定义	
					break;
				case DRY_IN_EPO://EPO关机
					if((g_Data.Sys.RelaySta & IN_RLY1_STA) ^ bDoAct[0])		//断路动作
					{
						g_Data.Flags.InRelayEpoStop = 1;
						fnWarnRecStore(EPO_OFF, 0);//报警
					}
					break;
				case DRY_IN_BSTS://电池脱扣
					if((g_Data.Sys.RelaySta & IN_RLY1_STA) ^ bDoAct[0])
					{
						g_Data.Flags.InRlyBreakerTrip = 1;
					}		
					break;
				case DRY_IN_FORCE_CHG://强制充电	
					break;
				case DRY_IN_FORCE_DIS://强制放电
					break;	
				}
				
				gAlarmCtx.RecRelaySta[0] = (gAlarmCtx.RecRelaySta[0] & (~IN_RLY1_STA)) | (g_Data.Sys.RelaySta & IN_RLY1_STA);			
			}
		}else
		{
			InRlyChkCnt[0] = 0;
		}

		//判断输入干接点2
		if((g_Data.Sys.RelaySta & IN_RLY2_STA) ^ (gAlarmCtx.RecRelaySta[1] & IN_RLY2_STA))
		{
			InRlyChkCnt[1] ++;
			if (InRlyChkCnt[1] > MAX_INRLY_CHK_CNT)
			{
				InRlyChkCnt[1] = 0;
				
				if (g_Para.basic.IN2S) {
					bDoAct[1] = 0;
				}else {
					bDoAct[1] = IN_RLY2_STA;
				}				
				switch(g_Para.basic.IN2)
				{
				case DRY_IN_NONE://未定义	
					break;
				case DRY_IN_EPO://EPO关机
					if((g_Data.Sys.RelaySta & IN_RLY2_STA) ^ bDoAct[1])		//断路动作
					{
						g_Data.Flags.InRelayEpoStop = 1;
						fnWarnRecStore(EPO_OFF, 0);//报警
					}
					break;
				case DRY_IN_BSTS://电池脱扣
					if((g_Data.Sys.RelaySta & IN_RLY2_STA) ^ bDoAct[1])
					{
						g_Data.Flags.InRlyBreakerTrip = 1;
					}		
					break;
				case DRY_IN_FORCE_CHG://强制充电	
					break;
				case DRY_IN_FORCE_DIS://强制放电
					break;		
				}
				gAlarmCtx.RecRelaySta[1] = (gAlarmCtx.RecRelaySta[1] & (~IN_RLY2_STA)) | (g_Data.Sys.RelaySta & IN_RLY2_STA);			
			}
		}else {
			InRlyChkCnt[1] = 0;
		}
		
		#ifdef ALONE_EPO
		//EPO输入--注:断路是EPO使能
		if((g_Data.Sys.RelaySta & IN_EPO) ^ (gAlarmCtx.RecRelaySta[2] & IN_EPO))
		{
			InRlyChkCnt[2] ++;
			if (InRlyChkCnt[2] > 10)	//500ms
			{
				InRlyChkCnt[2] = 0;

				//短路有效
				if(g_Data.Sys.RelaySta & IN_EPO)
				{
					g_Data.Flags.InRelayEpoStop = 1;
					fnWarnRecStore(EPO_OFF, 0);//报警
					
					gAlarmCtx.RecRelaySta[2] = (gAlarmCtx.RecRelaySta[2] & (~IN_EPO)) | (g_Data.Sys.RelaySta & IN_EPO);	
				}
			}
		}else
		{
			InRlyChkCnt[2] = 0;
		}
		#endif

	}	
}

//输出干接点
//GRES模式下,输出干接点1用于系统风机控制
//GRES模式下,输出干接点2用于系统加热器控制
void fnChkOutRelaySta(void)
{
	
	uint8_t OutRlyM, OutRlyS, RLY_BIT, i;

	if(Timer_GetMsDif(gAlarmCtx.OutRlyChkTim, Timer_GetMs()) > 50)
	{
		gAlarmCtx.OutRlyChkTim = Timer_GetMs();
			
		for (i=0; i<2; i++)
		{
			switch(i)
			{
			case 0: 
				OutRlyM = g_Para.basic.OUT1;
				OutRlyS = g_Para.basic.OUT1S;
				RLY_BIT = 1;
				break;
			case 1: 
				OutRlyM = g_Para.basic.OUT2;
				OutRlyS = g_Para.basic.OUT2S;
				RLY_BIT = 2;
				break;		
			}
			
			switch(OutRlyM)
			{
			case DRY_OUT_NONE://未定义	
				break;
			case DRY_OUT_FORBID_CHG://禁止充电
 				if (OutRlyS == NORMAL_CLOSED)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg == 1)
					{
						GPIO_SetOutRelay(RLY_BIT, 0);					
					}else {
						GPIO_SetOutRelay(RLY_BIT, 1);					
					}
				}else {
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg == 1)
					{
						GPIO_SetOutRelay(RLY_BIT, 1);
					}else {
						GPIO_SetOutRelay(RLY_BIT, 0);					
					}
				}
				break;
			case DRY_OUT_FORBID_DIS://禁止放电
				if (OutRlyS == NORMAL_CLOSED)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg)
					{
						GPIO_SetOutRelay(RLY_BIT, 0);					
					}else {
						GPIO_SetOutRelay(RLY_BIT, 1);					
					}

				}else {
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg)
					{
						GPIO_SetOutRelay(RLY_BIT, 1);					
					}else {
						GPIO_SetOutRelay(RLY_BIT, 0);
					}
				}
				break;
			case DRY_OUT_SYS_ALARM://系统告警
				if (OutRlyS == NORMAL_CLOSED) {
					if(2 == g_Data.Sys.AlarmSta) {
						GPIO_SetOutRelay(RLY_BIT, 0);					
					}else {
						GPIO_SetOutRelay(RLY_BIT, 1);					
					}
				}else {
					if(2 == g_Data.Sys.AlarmSta) {
						GPIO_SetOutRelay(RLY_BIT, 1);
					}else {
						GPIO_SetOutRelay(RLY_BIT, 0);
					}		
				}
				break;	
			case DRY_OUT_SYS_FAULT://系统故障
				if (OutRlyS == NORMAL_CLOSED) {
					if(3 == g_Data.Sys.AlarmSta) {
						GPIO_SetOutRelay(RLY_BIT, 0);
					}else {
						GPIO_SetOutRelay(RLY_BIT, 1);
					}	
				}else {
					if(3 == g_Data.Sys.AlarmSta) {
						GPIO_SetOutRelay(RLY_BIT, 1);
					}else {
						GPIO_SetOutRelay(RLY_BIT, 0);
					}
					
				}
				break;
			case DRY_OUT_SYS_FAN:
				if(g_Data.Flags.SysFanStartup == 1)
				{
					GPIO_SetOutRelay(RLY_BIT, 1);
				}else{
					GPIO_SetOutRelay(RLY_BIT, 0);
				}
				break;
			default:
				break;
			}
		}
	}
}


uint8_t fnGetMaxPriUnder(uint8_t UpLvl)
{
	uint8_t i, Max, Pri;

	for (Max=0,i=0, Pri=WEAK_ALARM-1; i<ALM_ARY_LENGTH; i++)
	{
		if ((cbyaAlmStr[i] > Pri) && (g_Data.Sys.glExiAlmList & ((uint64_t)1 << i)) && (cbyaAlmStr[i] < UpLvl))
		{
			Max = i;
			Pri = cbyaAlmStr[Max];
		}
	}
	return Max;
}

//读取历史事件指针
void fnReadHistoryPara(void)
{
	u8 *byAdjPtr, byI;
	u16 biSum=0;
	u16 byH,byL;
	
	//读取其他参数
	SST25_ReadFast(EVENTS_PTR_ADDR, (u8 *)&AlmRecPtr, sizeof(AlmRecPtr));
	byAdjPtr = (u8 *)&AlmRecPtr;
	for (byI=0; byI<((sizeof(AlmRecPtr)>>1)-1); byI++)
	{
		byL = *byAdjPtr++;
		byH = *byAdjPtr++;	
		biSum += (byH << 8) + byL;
	}

	if(biSum != AlmRecPtr.AlmRecChk)
	{		
//		//再赋值默认数据
//		AlmRecPtr.AlmRecHead = 0;
//		AlmRecPtr.AlmRecTail = 0;
//		AlmRecPtr.AlmPcComm = 0;
//		AlmRecPtr.AlmRecChk = 0;
//		//再写入默认值
//		fnSaveEventPtrPara();	
		fnDeleteHistory();//对于SST25,时间指针变为0时，把内存也清除下。//20211107,scf.
	}
}

//保存历史事件指针
void fnSaveEventPtrPara(void)
{
	u8 byI, *pbDes;
	u16 biSum=0;
	u16 byH,byL;

  	pbDes = (u8 *)&AlmRecPtr;
	for(byI = 0; byI <((sizeof(AlmRecPtr)>>1)-1); byI++)
	{
		byL = *pbDes++;
		byH = *pbDes++;
		
		biSum += (byH << 8) + byL;	
	}
	AlmRecPtr.AlmRecChk = biSum;
	
	SST25_Erase_4K(EVENTS_PTR_ADDR);	//先进行4K扇区擦除
		
	pbDes = (u8 *)&AlmRecPtr;
	SST25_WriteAAI(EVENTS_PTR_ADDR, (u8*)pbDes, sizeof(AlmRecPtr));
}

//擦除历史告警信息
void fnDeleteHistory(void)
{
	AlmRecPtr.AlmRecHead = 0;
	AlmRecPtr.AlmRecTail = 0;
	AlmRecPtr.AlmPcComm = 0;
	AlmRecPtr.AlmRecChk = AlmRecPtr.AlmRecHead + AlmRecPtr.AlmRecTail + AlmRecPtr.AlmPcComm;//计算校验
	fnSaveEventPtrPara();	//保存
	SST25_Erase_64K(EVENTS_EEPROM_ADDR_01);		//擦除历史告警信息-64K
}

//当前告警增加一条
void fnCurAlm_AddOne(uint8_t AlmNo, uint8_t byUnit)
{
    signed char i;

	//时间赋值
	g_AppCtx.gbyaAlmRecList.Time.S.Year =  g_AppCtx.RealTime.tm_year;
	g_AppCtx.gbyaAlmRecList.Time.S.Mon  =  g_AppCtx.RealTime.tm_mon;
	g_AppCtx.gbyaAlmRecList.Time.S.Day  =  g_AppCtx.RealTime.tm_mday;
	g_AppCtx.gbyaAlmRecList.Time.S.Hour =  g_AppCtx.RealTime.tm_hour;
	g_AppCtx.gbyaAlmRecList.Time.S.Min  =  g_AppCtx.RealTime.tm_min;
	g_AppCtx.gbyaAlmRecList.Time.S.Sec  =  g_AppCtx.RealTime.tm_sec;
	g_AppCtx.gbyaAlmRecList.AlmNo = AlmNo;
	g_AppCtx.gbyaAlmRecList.AlmRem2 = byUnit;

    //计算code
    g_AppCtx.gbyaAlmRecList.AlmCode = (g_AppCtx.gbyaAlmRecList.AlmNo<<8) | g_AppCtx.gbyaAlmRecList.AlmRem2;

	//当前告警为0
	if(g_Data.gCurAlm.SaveCnt == 0)
	{
		memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[0], (uint8_t *)&g_AppCtx.gbyaAlmRecList.Time.S.Year, sizeof(ALARM_RECORD_T));
	    g_Data.gCurAlm.SaveCnt = g_Data.gCurAlm.SaveCnt + 1;
	}else if(g_Data.gCurAlm.SaveCnt < PAGE_ALM_SAVE_MAX)   //当前告警未满，直接加到第一条位置，后面的依次后移
	{  
		for(i=g_Data.gCurAlm.SaveCnt-1; i>=0; i--)
		{
			memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[i+1], (uint8_t *)&g_Data.gCurAlm.Alarm[i], sizeof(ALARM_RECORD_T));
		}
        memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[0], (uint8_t *)&g_AppCtx.gbyaAlmRecList.Time.S.Year, sizeof(ALARM_RECORD_T));
        g_Data.gCurAlm.SaveCnt += 1;
    }else         //当前告警已满，删除最后第一条，增加到第一条
	{
        for(i=PAGE_ALM_SAVE_MAX-2; i>=0; i--)
		{
            memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[i+1], (uint8_t *)&g_Data.gCurAlm.Alarm[i], sizeof(ALARM_RECORD_T));
        }
        memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[0], (uint8_t *)&g_AppCtx.gbyaAlmRecList.Time.S.Year, sizeof(ALARM_RECORD_T));
    }

	g_Data.gCurAlm.FreshCnt = 0;
	g_Data.gCurAlm.FreshFlag = 1;
}

//当前告警减少一条
void fnCurAlm_DelOne(uint8_t AlmNo, uint8_t byUnit)
{
    uint8_t i, j;
    uint16_t code;

    if(g_Data.gCurAlm.SaveCnt == 0)
	{
        return;
    }

    //计算code
    code = (uint16_t)((AlmNo<<8)) | byUnit;

    //寻找code相同的当前告警项，删除
    for(i=0; i<g_Data.gCurAlm.SaveCnt; i++)
	{
        if(g_Data.gCurAlm.Alarm[i].AlmCode == code)
		{
            g_Data.gCurAlm.SaveCnt -= 1;
            for(j=i; j<g_Data.gCurAlm.SaveCnt; j++)
			{
                memcpy((uint8_t *)&g_Data.gCurAlm.Alarm[j], (uint8_t *)&g_Data.gCurAlm.Alarm[j+1], sizeof(ALARM_RECORD_T));
            }
            break;
        }
    }

	g_Data.gCurAlm.FreshCnt = 0;
    g_Data.gCurAlm.FreshFlag = 1;	
}

void fnWarnRecStore(uint8_t byFrameType, uint16_t byUnit)
{
	u8  *pbDes;
	u32 Addr;
	u8 socIndex; // 当前页面只保留最近一次SOC校准提示 lsy20261114
	
	g_AppCtx.RealTime = Time_GetCalendarTime();
	
	if((byFrameType != BSU_COMM_FAIL)&&(byFrameType != SOC_CALIBRATED)&&(byFrameType != SOC_NEED_CALIBRATION))
	{
		if((byFrameType < 64))
		{
			g_Data.Sys.glExiAlmList |= (uint64_t)1 << byFrameType;
		}else if(byFrameType < SOC_CALIBRATED){
			g_Data.Sys.glExiAlmList2 |= (uint32_t)1 << (byFrameType - CAN_ALARM_OFFSET);
		}else{
			g_Data.Sys.glExiAlmList2 |= (uint32_t)1 << (byFrameType - (CAN_ALARM_OFFSET+2));
		}
	}
	
	if (cbyaAlmStr[byFrameType] >= WEAK_ALARM)
		g_Data.Flags.BeepEn = BEEP_ENABLE;

	//时间赋值
	g_AppCtx.gbyaAlmRecList.Time.S.Year =  g_AppCtx.RealTime.tm_year;
	g_AppCtx.gbyaAlmRecList.Time.S.Mon  =  g_AppCtx.RealTime.tm_mon;
	g_AppCtx.gbyaAlmRecList.Time.S.Day  =  g_AppCtx.RealTime.tm_mday;
	g_AppCtx.gbyaAlmRecList.Time.S.Hour =  g_AppCtx.RealTime.tm_hour;
	g_AppCtx.gbyaAlmRecList.Time.S.Min  =  g_AppCtx.RealTime.tm_min;
	g_AppCtx.gbyaAlmRecList.Time.S.Sec  =  g_AppCtx.RealTime.tm_sec;
	
	g_AppCtx.gbyaAlmRecList.AlmNo =  byFrameType;
	g_AppCtx.gbyaAlmRecList.AlmRem2 = byUnit;

	//保存
	pbDes = (u8 *)&g_AppCtx.gbyaAlmRecList;
	Addr = EVENTS_EEPROM_ADDR_01 + AlmRecPtr.AlmRecHead * 16;
	SST25_WriteAAI(Addr, (u8*)pbDes, sizeof(ALARM_RECORD_T));

	AlmRecPtr.AlmRecHead++;
	//说明下一次存储会放在下一个扇区,这是需要擦除下一个要写入的扇区
//	if((AlmRecPtr.AlmRecHead % 256) == 0)
	if((AlmRecPtr.AlmRecHead & 0x00FF) == 0)	//优化取余% //20220718, scf.
	{
		if(AlmRecPtr.AlmRecHead == 4096)	//下次存储进入1号扇区时,先清空1号扇区
		{
			AlmRecPtr.AlmRecHead = 0;
			
			SST25_Erase_4K(EVENTS_EEPROM_ADDR_01);	//	擦除第一个扇区
		}else
		{
			//按顺序擦除下一个扇区
//			SST25_Erase_4K(EVENTS_EEPROM_ADDR_01 + ((AlmRecPtr.AlmRecHead / 256) * SECTOR_DIFF_NUM));	//进行4K扇区擦除
			SST25_Erase_4K(EVENTS_EEPROM_ADDR_01 + ((AlmRecPtr.AlmRecHead >> 8) * SECTOR_DIFF_NUM));	//进行4K扇区擦除	//优化取余% //20220718, scf.
		}
	}
	
	//计算最后一位告警的位置
	if(AlmRecPtr.AlmRecTail == 0)//报警尾处于0位置标识报警条数未达到256条或存储已经循环了一个周期
	{
		if((AlmRecPtr.AlmRecHead - AlmRecPtr.AlmRecTail) > MAX_EVENT_NUM)	//报警条数达到256条
		{
			AlmRecPtr.AlmRecTail++;
		}
	}else	//报警尾跟着报警头在递增
	{
		AlmRecPtr.AlmRecTail++;
		if(AlmRecPtr.AlmRecTail >= TOTAL_EVENT_NUM)
		{
			AlmRecPtr.AlmRecTail = 0;
		}
	}
	
	AlmRecPtr.AlmRecChk = AlmRecPtr.AlmRecHead + AlmRecPtr.AlmRecTail + AlmRecPtr.AlmPcComm;//计算校验
	fnSaveEventPtrPara();	//保存-AlmRecChk
	// 历史存储完成后同步当前提示；原有历史记录继续保存 lsy20261114
	if(byFrameType == SOC_CALIBRATED)
	{
		for(socIndex=0; socIndex<g_Data.gCurAlm.SaveCnt; socIndex++)
		{
			if(g_Data.gCurAlm.Alarm[socIndex].AlmNo == SOC_CALIBRATED)
				break;
		}

		// 已有提示原位更新；列表满时不挤掉其他告警 lsy20261114
		if(socIndex >= g_Data.gCurAlm.SaveCnt)
		{
			if(g_Data.gCurAlm.SaveCnt >= PAGE_ALM_SAVE_MAX)
				return;
			for(socIndex=g_Data.gCurAlm.SaveCnt; socIndex>0; socIndex--)
				g_Data.gCurAlm.Alarm[socIndex] = g_Data.gCurAlm.Alarm[socIndex-1];
			g_Data.gCurAlm.SaveCnt++;
		}

		// 保留完整附加参数；本提示随RAM初始化清除 lsy20261114
		g_Data.gCurAlm.Alarm[socIndex] = g_AppCtx.gbyaAlmRecList;
		g_Data.gCurAlm.Alarm[socIndex].AlmCode = (uint16_t)((byFrameType << 8) | byUnit);
		g_Data.gCurAlm.FreshCnt = 0;
		g_Data.gCurAlm.FreshFlag = 1;
	}

}

/**
 * @brief  电芯变化率计算，电芯变化率比平均单体变化率差异大于（10%），认为电芯出现异常，不再充放电
 * @param  None
 * @return None
 */
void ALARM_CellChangeRate(void)
{
	static u32 s_TimeCell = 0;
	static u8  s_ValidCnt = 0;
	
	if((s_ValidCnt < 6) && (Timer_GetMsDif(s_TimeCell, Timer_GetMs()) >= 10000)	)//每隔 ms
	{
		s_TimeCell = Timer_GetMs();
		
//		if(g_Data.Sys.gbBattSta != ALONE_MODE) {
//			return;
//		}
		
		if(g_Data.Sys.PackCommErrAlm) { //通信异常，返回
			return;
		}
		
		if(0 == gAlarmCtx.LastCellAvg)//被除数不能为0
		{
			gAlarmCtx.LastCellAvg = 1;	//0.001V,上一次总单体平均电压
		}
		if(0 == gAlarmCtx.LastCellMin)
		{
			gAlarmCtx.LastCellMin = 1;	//0.001V,上一次单体最低电压
		}
		//0.001V,总单体平均电压 变化率
		gAlarmCtx.CellAvgRate = ((s32)gAlarmCtx.LastCellAvg - g_Data.Sys.CellAvgVolt) * 100 / gAlarmCtx.LastCellAvg;
		//0.001V,单体最低电压 变化率
		gAlarmCtx.CellMinRate = ((s32)gAlarmCtx.LastCellMin - g_Data.Sys.CellMin) * 100 / gAlarmCtx.LastCellMin;
		
		gAlarmCtx.LastCellAvg = g_Data.Sys.CellAvgVolt;	//0.001V,上一次总单体平均电压
		gAlarmCtx.LastCellMin = g_Data.Sys.CellMin;	//0.001V,上一次单体最低电压
		
		if((gAlarmCtx.CellAvgRate >= 0) && (gAlarmCtx.CellMinRate >= 0))//变小 变小
		{
			if(gAlarmCtx.CellMinRate > (gAlarmCtx.CellAvgRate + 10))
			{
				s_ValidCnt++;
			}
		}else// if((gAlarmCtx.CellAvgRate >= 0) && (gAlarmCtx.CellAvgRate < 0))//变小 变大
			 //else if((gAlarmCtx.CellAvgRate < 0) && (gAlarmCtx.CellAvgRate <= 0))//变大 变大
			 //else if((gAlarmCtx.CellAvgRate < 0) && (gAlarmCtx.CellAvgRate > 0))//变大 变小
		{
			s_ValidCnt = 0;
		}
		
		if(s_ValidCnt >= 6)
		{
			g_Data.Sys.BattAlarmSta.VoltSta.Bit.CellRatePct = 1;//
		}
	}
}




