 
#include "Check.h"
#include "Global.h"
#include "timer.h"
#include "Pack.h"
#include <string.h>
#include "Ins.h"

CHECK_CTX g_CheckCtx; //应用上下文


void InitCheck(void)
{
	u8 i,j;
	g_Data.Sys.BattCheckSta.VoltSta.All = 0;
	g_Data.Sys.BattCheckSta.CurrSta.All = 0;
	g_Data.Sys.BattCheckSta.TempSta.All = 0;
	g_Data.Sys.BattCheckSta.OtherSta.All = 0;
	g_Data.Sys.BattAlarmSta.VoltSta.All = 0;
	g_Data.Sys.BattAlarmSta.CurrSta.All = 0;
	g_Data.Sys.BattAlarmSta.TempSta.All = 0;
	g_Data.Sys.BattAlarmSta.OtherSta.All = 0;
	for(i = 0; i < g_Para.basic.packNum; i ++)
	{	
		g_Data.Pack[i].EnvTempInvalid = FALSE;
		for(j = 0; j < 8; j ++)
		{
			g_Data.Pack[i].TempInvalid[j] = FALSE;
			g_Data.Pack[i].TempInvalidAlm[j] = FALSE;
		}
	}
}


void fnCheckProc(void)
{
	u8  byI, byX, byV=0, byT=0;
	u16 CellNum;  //当前电池包里 电芯个数 
	u32 temp  = 0;
	u32 temp2 = 0;

	u16 CellMaxTmp		;//单体最高电压
	u16 CellMaxPackTmp	;//最高单体所在PACK
	u16 CellMaxPackNumTmp;//最高单体编号

	u16 CellMinTmp		;//单体最低电压
	u16 CellMinPackTmp	;//最低单体所在PACK
	u16 CellMinPackNumTmp;//最低单体编号

	u16 PackVoltMaxTmp = 0;
	u16 PackVoltMaxNumTmp = 0;
	u16 PackVoltMinTmp = 0xFFFF;
	u16 PackVoltMinNumTmp = 0;
	s16 Temp3MaxTmp = -1000;
	s16 Temp3MinTmp = 1000;
	s16 PowConnTempMaxTmp = -1000;
	u16 PowConnTempMaxPackNumTmp = 0;
	u16 PowConnTempMaxCellNumTmp = 0;
	s16 EnvTempSum = 0;
	s32 BatTempSum = 0;
	u8 TempValidCnt = 0;
	u8 EnvTempValidCnt = 0;
	u8 BmuOnlineNum = 0;
	temp = temp;
	
	if(Timer_GetMsDif(g_CheckCtx.chkTim, Timer_GetMs()) > CHECK_DLY_10MS)
	{
		g_CheckCtx.chkTim = Timer_GetMs();
		
		if(g_Data.Flags.InitAlarmDly)
		{
			g_Data.Flags.InitAlarmDly--;
			return;
		}

		if(g_Para.basic.CanHallEn == 1)
		{
			if(CanHall.CommFlg == 1) //通信正常
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault = 0;
				if(CanHall.DataValid == -1)
				{
					g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid = 1;
				}else{
					g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid = 0;
				}				
			}else if(CanHall.CommFlg == -1){
				g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault = 1;
				g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid = 0;
			}else{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault = 0;
				g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid = 0;
			}
		}else{
			g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallCommFault = 0;
			g_Data.Sys.BattCheckSta.OtherSta.Bit.CallHallDataInvalid = 0;
		}
		
		if(g_Para.basic.H2MonitorEn)
		{
			if(H2.CommFlg == 1) //通信正常
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault = 0;
				if(g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm)
				{
					if((g_Data.Sys.H2Data[0] < g_Para.basic.H2_Concentration_A - 50)
						&&(g_Data.Sys.H2Data[1] < g_Para.basic.H2_Concentration_A - 50)
						&&(g_Data.Sys.H2Data[2] < g_Para.basic.H2_Concentration_A - 50)
						&&(g_Data.Sys.H2Data[3] < g_Para.basic.H2_Concentration_A - 50))
					{
						g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm = 0;
					}
				}else
				{
					if((g_Data.Sys.H2Data[0] >= g_Para.basic.H2_Concentration_A)
						||(g_Data.Sys.H2Data[1] >= g_Para.basic.H2_Concentration_A)
						||(g_Data.Sys.H2Data[2] >= g_Para.basic.H2_Concentration_A)
						||(g_Data.Sys.H2Data[3] >= g_Para.basic.H2_Concentration_A))
					{
						g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm = 1;
					}
				}
				
				if(g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect)
				{
					if((g_Data.Sys.H2Data[0] < g_Para.basic.H2_Concentration_P - 50)
						&&(g_Data.Sys.H2Data[1] < g_Para.basic.H2_Concentration_P - 50)
						&&(g_Data.Sys.H2Data[2] < g_Para.basic.H2_Concentration_P - 50)
						&&(g_Data.Sys.H2Data[3] < g_Para.basic.H2_Concentration_P - 50))
					{
						g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect = 0;
					}
				}else
				{
					if((g_Data.Sys.H2Data[0] >= g_Para.basic.H2_Concentration_P)
						||(g_Data.Sys.H2Data[1] >= g_Para.basic.H2_Concentration_P)
						||(g_Data.Sys.H2Data[2] >= g_Para.basic.H2_Concentration_P)
						||(g_Data.Sys.H2Data[3] >= g_Para.basic.H2_Concentration_P))
					{
						g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect = 1;
					}
				}
			}else if(H2.CommFlg == -1){
				g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault = 1;
			}else{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault = 0;
			}
		}else{
			g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Alarm = 0;
			g_Data.Sys.BattCheckSta.OtherSta.Bit.H2Protect = 0;
			g_Data.Sys.BattCheckSta.OtherSta.Bit.H2CommFault = 0;
		}
			
		if(g_Para.basic.InsMonitorEn == 1)
		{
			if(Ins.InsCommFlg == 1) //通信正常
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault = 0;
				if(Ins.InsDataValid == -1)
				{
					g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid = 1;
				}else{
					g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid = 0;
				}				
			}else if(Ins.InsCommFlg == -1){
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault = 1;
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid = 0;
			}else{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault = 0;
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid = 0;
			}
			
			//绝缘保护
			if(Ins.InsPct == 1)
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsPct = 1;
			}else{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.InsPct = 0;
			}
		}else{
			g_Data.Sys.BattCheckSta.OtherSta.Bit.InsPct = 0;
			g_Data.Sys.BattCheckSta.OtherSta.Bit.InsCommFault = 0;
			g_Data.Sys.BattCheckSta.OtherSta.Bit.InsDataInvalid = 0;
		}
		
		if(!g_Data.Sys.PackCommErrAlm)
		{
			//总过压禁充，充电电压限制
			temp = ((long)g_Para.basic.battOV_F - 50) * g_Data.Sys.CellQty / 100;
			temp2 = (long)g_Para.basic.battOV_F * g_Data.Sys.CellQty / 100;
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg)		
			{
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CoreVoltPos <= (temp>>1)) && (g_Data.Sys.CoreVoltNeg <= (temp>>1)) )
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg = 0;												
					}
				}else{
					if(g_Data.Sys.CoreVoltPos <= temp)
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg = 0;
					}
				}
			}else
			{		
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CoreVoltPos > (temp2>>1)) && (g_Data.Sys.CoreVoltNeg > (temp2>>1)) )
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg = 1;
					}
				}else{
					if(g_Data.Sys.CoreVoltPos > temp2)	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_F_Chg = 1;	
					}
				}
			}
			//总过压预警
			temp = ((long)g_Para.basic.battOV_A - 50) * g_Data.Sys.CellQty / 100;
			temp2 = (long)g_Para.basic.battOV_A * g_Data.Sys.CellQty / 100;
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A)		
			{
				if(g_Para.basic.CenterLine)
				{
					if (Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) <= (temp>>1))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A = 0;		
					}
				}else{
					if(g_Data.Sys.CoreVoltPos <= temp)
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A = 0;		
					}
				}		

			}else
			{
				if(g_Para.basic.CenterLine)
				{
					if(Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) > (temp2>>1))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A = 1;	
					}
				}else{
					if(g_Data.Sys.CoreVoltPos > temp2)		
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_A = 1;	
					}
				}			
			}
			
			//总过压保护-Pos
			temp = ((long)g_Para.basic.battOV_P - 50) * g_Data.Sys.CellQty / 100;
			temp2 = (long)g_Para.basic.battOV_P * g_Data.Sys.CellQty / 100;
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P) {
				
				if(g_Para.basic.CenterLine)
				{
					if(g_Data.Sys.CoreVoltPos <= (temp>>1))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P = 0;	
					}
				}else{
					if(g_Data.Sys.CoreVoltPos <= temp)
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P = 0;	
					}
				}			
			} else {
				if(g_Para.basic.CenterLine)
				{
					if(g_Data.Sys.CoreVoltPos > (temp2>>1))
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P = 1;	
					}
				}else{
					if(g_Data.Sys.CoreVoltPos > temp2)
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P = 1;	
					}
				}			
			}
			
			//总过压保护-Neg
		//双边
		  if(g_Para.basic.CenterLine)
			{
				if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P_NEG) {
					if(g_Data.Sys.CoreVoltNeg <= (temp>>1))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P_NEG = 0;	
					}
				}else {
					if(g_Data.Sys.CoreVoltNeg > (temp2>>1))
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_OV_P_NEG = 1;	
					}
				}
			}
			
			//总电压高压保护
			temp = ((long)g_Para.basic.battOV_H - 50) * g_Data.Sys.CellQty/ 100;
			temp2 = (long)g_Para.basic.battOV_H * g_Data.Sys.CellQty / 100;
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P) {
				//双边
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CoreVoltPos <= (temp>>1)) || (g_Data.Sys.CoreVoltNeg <= (temp>>1)) )
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P = 0;	
					}
				}else{//单边	
					if(g_Data.Sys.CoreVoltPos <= temp)
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P = 0;	
					}
				}			
			} else {
				//双边
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CoreVoltPos > (temp2>>1)) || (g_Data.Sys.CoreVoltNeg > (temp2>>1)) )
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P = 1;	
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos > temp2)
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_HV_P = 1;	
					}
				}			
			}  

			//总欠压禁放
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis)		
			{
			   //双边
				if(g_Para.basic.CenterLine)
				{
					if (Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) >= (((long)g_Para.basic.battUV_F + 50) * (g_Data.Sys.CellQty>>1) / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis = 0;		
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos >= (((long)g_Para.basic.battUV_F + 50) * g_Data.Sys.CellQty / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis = 0;		
					}					
				}
			}else
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
				if(Max2(g_Data.Sys.CoreVoltPos, g_Data.Sys.CoreVoltNeg) < ((long)g_Para.basic.battUV_F * (g_Data.Sys.CellQty>>1) / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis = 1;		
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos < ((long)g_Para.basic.battUV_F * g_Data.Sys.CellQty / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_F_Dis = 1;		
					}					
				}
			}
			
			//总欠压预警
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A)		
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if (Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) >= (((long)g_Para.basic.battUV_A + 50) * (g_Data.Sys.CellQty>>1) / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A = 0;		
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos >= (((long)g_Para.basic.battUV_A + 50) * g_Data.Sys.CellQty / 100))
					{											
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A = 0;		
					}
				}			
			}else
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if(Max2(g_Data.Sys.CoreVoltPos, g_Data.Sys.CoreVoltNeg) < ((long)g_Para.basic.battUV_A * (g_Data.Sys.CellQty>>1) / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A = 1;	
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos < ((long)g_Para.basic.battUV_A * g_Data.Sys.CellQty / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_A = 1;	
					}
				}
			}
		
			//总欠压保护
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P)		
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if (Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) >= (((long)g_Para.basic.battUV_P + 50) * (g_Data.Sys.CellQty>>1) / 100))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P = 0;		
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos >= (((long)g_Para.basic.battUV_P + 50) * g_Data.Sys.CellQty / 100))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P = 0;		
					}
				}	
			}else
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if(Max2(g_Data.Sys.CoreVoltPos, g_Data.Sys.CoreVoltNeg) < ((long)g_Para.basic.battUV_P * (g_Data.Sys.CellQty>>1) / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P = 1;	
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos < ((long)g_Para.basic.battUV_P * g_Data.Sys.CellQty / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_UV_P = 1;
					}
				}
			}
			
			//总低压保护
			
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P)		
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if (Max2(g_Data.Sys.CoreVoltPos,g_Data.Sys.CoreVoltNeg) >= (((long)g_Para.basic.battUV_H + 50) * (g_Data.Sys.CellQty>>1) / 100))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P = 0;		
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos >= (((long)g_Para.basic.battUV_H + 50) * g_Data.Sys.CellQty / 100))
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P = 0;		
					}
				}
			}else
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if(Max2(g_Data.Sys.CoreVoltPos, g_Data.Sys.CoreVoltNeg) < ((long)g_Para.basic.battUV_H * (g_Data.Sys.CellQty>>1) / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P = 1;	
					}
				}else{//单边
					if(g_Data.Sys.CoreVoltPos < ((long)g_Para.basic.battUV_H * g_Data.Sys.CellQty / 100))	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Bat_LV_P = 1;	
					}
				}
			}
		}
		//SOC过低	
		if(!g_Data.Sys.BattCheckSta.OtherSta.Bit.SOCTooLowAlm)
		{
			if(g_Data.Sys.SocPos < g_Para.basic.SOC_TOO_LOW)
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.SOCTooLowAlm = 1;
			}
		}else
		{
			if(g_Data.Sys.SocPos > (g_Para.basic.SOC_TOO_LOW + 10))
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.SOCTooLowAlm = 0;
			}		
		}		
				
		//充电过流预警	
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) <= ((g_Para.basic.OVER_CURR_C * 9 * g_Para.basic.BAT_AH)/10))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A = 0;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos <= ((g_Para.basic.OVER_CURR_C * 9 * g_Para.basic.BAT_AH)/10))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) > (g_Para.basic.OVER_CURR_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A = 1;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos > (g_Para.basic.OVER_CURR_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_A = 1;		
				}
			}
		}
		//充电过流保护1级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) <= (g_Para.basic.OVER_CURR_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1 = 0;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos <= (g_Para.basic.OVER_CURR_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1 = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if (Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) > (g_Para.basic.OVER_CURR_P1_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1 = 1;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos > (g_Para.basic.OVER_CURR_P1_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P1 = 1;		
				}
			}
		}
		//充电过流保护2级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) <= (g_Para.basic.OVER_CURR_P1_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2 = 0;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos <= (g_Para.basic.OVER_CURR_P1_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2 = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) > (g_Para.basic.OVER_CURR_P2_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2 = 1;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos > (g_Para.basic.OVER_CURR_P2_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P2 = 1;		
				}
			}
		}
		
		//充电过流保护3级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if (Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) <= (g_Para.basic.OVER_CURR_P2_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3 = 0;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos <= (g_Para.basic.OVER_CURR_P2_C * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3 = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) > (g_Para.basic.OVER_CURR_P3_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3 = 1;		
				}
			}else{//单边
				if(g_Data.Sys.ChgCurrPos > (g_Para.basic.OVER_CURR_P3_C * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Chg_OC_P3 = 1;		
				}
			}
		}
		//放电过流预警
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) <= ((g_Para.basic.OVER_CURR_DC * 9 * g_Para.basic.BAT_AH)/10))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A = 0;		
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos <= ((g_Para.basic.OVER_CURR_DC * 9 * g_Para.basic.BAT_AH)/10))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A = 1;	
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_A = 1;	
				}
			}
		}
		//放电过流保护1级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1)		
		{
    //双边
	  if(g_Para.basic.CenterLine)
		{
			if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) <= (g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))		
			{																	
				g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1 = 0;		
			}
		}else{//单边
			if(g_Data.Sys.DisChgCurrPos <= (g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))		
			{																	
				g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1 = 0;		
			}
		}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.OVER_CURR_P1_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1 = 1;	
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.OVER_CURR_P1_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P1 = 1;	
				}
			}
		}
		//放电过流保护2级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) <= (g_Para.basic.OVER_CURR_P1_DC * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2 = 0;		
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos <= (g_Para.basic.OVER_CURR_P1_DC * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2 = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.OVER_CURR_P2_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2 = 1;
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.OVER_CURR_P2_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P2 = 1;
				}
			}
		}
		
		//放电过流保护3级
		if(g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3)		
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) <= (g_Para.basic.OVER_CURR_P2_DC * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3 = 0;		
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos <= (g_Para.basic.OVER_CURR_P2_DC * g_Para.basic.BAT_AH))		
				{																	
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3 = 0;		
				}
			}
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.OVER_CURR_P3_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3 = 1;
				}
			}else{//单边
				if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.OVER_CURR_P3_DC * g_Para.basic.BAT_AH))	
				{
					g_Data.Sys.BattCheckSta.CurrSta.Bit.Dis_OC_P3 = 1;
				}
			}
		}
//=============================================================================================================================================================================================
		for(byI = 0; byI < g_Para.basic.packNum; byI ++)
		{
			if(!(g_Data.Sys.PackCommErrAlm & (((u32)0x0001) << byI)))		//通信正常
			{
				BmuOnlineNum ++; //BMU正常通讯个数
				if(g_Data.Pack[byI].EnvTempInvalid == 0)
				{
					//环境温度累加和
					EnvTempSum += g_Data.Pack[byI].EnvTemp;
					EnvTempValidCnt++;
				}
				for(byX = 0; byX < g_Data.Flags.BatTempSensorNum; byX ++)
				{
					if(g_Data.Pack[byI].TempInvalid[byX] == 0)
					{
						BatTempSum += g_Data.Pack[byI].Temp[byX];
						TempValidCnt++; //系统中正常温度采样个数
					}
				}
			}
		}
		if(TempValidCnt > 0)
		{
			g_Data.Sys.BatTempAvg = BatTempSum / TempValidCnt; //电池温度平均值计算
		}else{
			g_Data.Sys.BatTempAvg = 0;
		}
		if(EnvTempValidCnt > 0)
		{
			g_Data.Sys.EnvTempAvg = EnvTempSum / EnvTempValidCnt;//环境温度平均值计算							
		}else{
			g_Data.Sys.EnvTempAvg = 250; //25℃
		}
		
		if((BmuOnlineNum * g_Data.Flags.BatTempSensorNum - TempValidCnt) >= 6) //温度无效个数超过6个
		{
			g_Data.Sys.BattCheckSta.OtherSta.Bit.TampSampFault = 1;
		}else{
			g_Data.Sys.BattCheckSta.OtherSta.Bit.TampSampFault = 0;
		}

		byV	= 1;
		byT = 1;		
		for(byI = 0; byI < g_Para.basic.packNum; byI ++)
		{
			g_Data.Sys.PackVolt[byI] = 0;
			#if (BAT_CELL_NUM_S1 != 0)
				if(byI == 15) {
					CellNum = BAT_CELL_NUM_S1;
				} else {
					CellNum = g_Para.basic.CellNum;
				}
			#else
				CellNum = g_Para.basic.CellNum;
			#endif
				
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(byI == (g_Para.basic.packNum>>1))//正边单体最高计算已经完毕
				{
					//正边单体最高 赋值
					g_Data.Sys.CellMaxPos 			= CellMaxTmp;//单边 单体最高电压
					g_Data.Sys.CellMaxPackPos 		= CellMaxPackTmp;//最高单体所在PACK
					g_Data.Sys.CellMaxPackNumPos 	= CellMaxPackNumTmp;//最高单体编号
					
					g_Data.Sys.CellMinPos 			= CellMinTmp;//单边 单体最低电压
					g_Data.Sys.CellMinPackPos 		= CellMinPackTmp;//最低单体所在PACK
					g_Data.Sys.CellMinPackNumPos 	= CellMinPackNumTmp;//最低单体编号
					
					CellMaxTmp			= g_Data.Pack[byI].CellVoltR[16-CellNum];//
					CellMaxPackTmp		= byI + 1;//
					CellMaxPackNumTmp	= 1;//
					
					CellMinTmp			= CellMaxTmp;//
					CellMinPackTmp		= CellMaxPackTmp;//
					CellMinPackNumTmp	= CellMaxPackNumTmp;//
				}			
			}
			
			if(!(g_Data.Sys.PackCommErrAlm & (((u32)0x0001) << byI)))		//每个包通信正常
			{
				//环境温度值有效性判断
				if(IS_OUT_OF_RANGE(g_Data.Pack[byI].EnvTemp, g_Data.Sys.EnvTempAvg, 150, 150)
					||(g_Data.Pack[byI].EnvTemp <= -400) //-40度
					||(g_Data.Pack[byI].EnvTemp >= 1500)) //150度
				{
					g_Data.Pack[byI].EnvTempInvalid = TRUE;

				}else{
					g_Data.Pack[byI].EnvTempInvalid = FALSE;
				}
				
				//=============== 单体电压 ===============
				for(byX = (16-CellNum); byX < 16; byX ++)
				{
					
					//取第一个在线电池包的第一个温度电压
					if(byV == 1)
					{
						byV = 0;

						g_Data.Sys.CellMax = g_Data.Pack[byI].CellVolt[byX];
						g_Data.Sys.CellMin = g_Data.Pack[byI].CellVolt[byX];

						g_Data.Sys.CellMaxPack 		= byI + 1;
						g_Data.Sys.CellMaxPackNum 	= byX + 1+ CellNum - 16;
						
						g_Data.Sys.CellMinPack 		= g_Data.Sys.CellMaxPack;
						g_Data.Sys.CellMinPackNum 	= g_Data.Sys.CellMaxPackNum;
						
						//双边
						if(g_Para.basic.CenterLine)
						{
							CellMaxTmp			= g_Data.Pack[byI].CellVolt[byX];//单边 单体最高电压
							CellMaxPackTmp		= g_Data.Sys.CellMaxPack;		//最高单体所在PACK
							CellMaxPackNumTmp	= g_Data.Sys.CellMaxPackNum;	//最高单体编号
						
							CellMinTmp			= CellMaxTmp;		//单边 单体最低电压
							CellMinPackTmp		= CellMaxPackTmp;	//最低单体所在PACK
							CellMinPackNumTmp	= CellMaxPackNumTmp;//最低单体编号
						}
					}else
					{
						/*****  查询所有电池包最大最小单体电压  ******/
						//所有电池包最大单体电压	
						if(g_Data.Sys.CellMax < g_Data.Pack[byI].CellVolt[byX])
						{
							g_Data.Sys.CellMax = g_Data.Pack[byI].CellVolt[byX];
							g_Data.Sys.CellMaxPack = byI + 1;
							g_Data.Sys.CellMaxPackNum = byX + 1+ CellNum - 16;
						}
						//所有电池包最小单体电压
						if(g_Data.Sys.CellMin > g_Data.Pack[byI].CellVolt[byX])
						{
							g_Data.Sys.CellMin = g_Data.Pack[byI].CellVolt[byX];
							g_Data.Sys.CellMinPack = byI + 1;
							g_Data.Sys.CellMinPackNum = byX + 1 + CellNum - 16;
						}
						
						//双边
						if(g_Para.basic.CenterLine)
						{
							if(CellMaxTmp < g_Data.Pack[byI].CellVolt[byX])
							{
								CellMaxTmp 			= g_Data.Pack[byI].CellVolt[byX];
								CellMaxPackTmp 		= byI + 1;
								CellMaxPackNumTmp	= byX + 1+ CellNum - 16;
							}
							
							if(CellMinTmp > g_Data.Pack[byI].CellVolt[byX])
							{
								CellMinTmp 			= g_Data.Pack[byI].CellVolt[byX];
								CellMinPackTmp 		= byI + 1;
								CellMinPackNumTmp 	= byX + 1 + CellNum - 16;
							}
						}
					}

					//电池包总电压
					g_Data.Sys.PackVolt[byI] += g_Data.Pack[byI].CellVolt[byX];
				}
				
				if(g_Data.Sys.PackVolt[byI] > PackVoltMaxTmp)
				{
					PackVoltMaxTmp = g_Data.Sys.PackVolt[byI];
					PackVoltMaxNumTmp = byI + 1;					
				}

				if(g_Data.Sys.PackVolt[byI] < PackVoltMinTmp)
				{
					PackVoltMinTmp = g_Data.Sys.PackVolt[byI];
					PackVoltMinNumTmp = byI + 1;
				}				
				
				//=============== 温度 =============================================================================
				//计算电芯温度最值（每个电池包中6个）
				for(byX = 0; byX < BAT_TEMP_SENSOR_NUM; byX ++)
				{
					if(g_Data.Pack[byI].Temp[byX] < (g_Data.Sys.BatTempAvg - 150)) //比平均温度低15度的温度点不参与最值计算。
					{
						g_Data.Pack[byI].TempInvalid[byX] = TRUE;

					}else{
						g_Data.Pack[byI].TempInvalid[byX] = FALSE;
					}
					
					if(g_Data.Pack[byI].TempInvalid[byX] == 0)
					{
						if(byT == 1)
						{
							byT = 0;
								
							g_Data.Sys.BatMaxTemp = g_Data.Pack[byI].Temp[byX];
							g_Data.Sys.BatMinTemp = g_Data.Pack[byI].Temp[byX];
							g_Data.Sys.MaxTempInPack = byI + 1;
							g_Data.Sys.MaxTempInPackNum = byX+ 1;
							g_Data.Sys.MinTempInPack = byI + 1;
							g_Data.Sys.MinTempInPackNum = byX+ 1;
						}else
						{
							if(g_Data.Sys.BatMaxTemp < g_Data.Pack[byI].Temp[byX])
							{
								g_Data.Sys.BatMaxTemp = g_Data.Pack[byI].Temp[byX];
								g_Data.Sys.MaxTempInPack = byI + 1;
								g_Data.Sys.MaxTempInPackNum = byX + 1;
							}
							if(g_Data.Sys.BatMinTemp > g_Data.Pack[byI].Temp[byX])
							{
								g_Data.Sys.BatMinTemp = g_Data.Pack[byI].Temp[byX];
								g_Data.Sys.MinTempInPack = byI + 1;
								g_Data.Sys.MinTempInPackNum = byX + 1;
							}
						}
					}
				}
				if(g_Data.Pack[byI].TempInvalid[2] == 0)
				{
					//电池包中温度探头3最值计算
					if(Temp3MaxTmp < g_Data.Pack[byI].Temp[2])
					{
						Temp3MaxTmp = g_Data.Pack[byI].Temp[2];
					}
					if(Temp3MinTmp > g_Data.Pack[byI].Temp[2])
					{
						Temp3MinTmp = g_Data.Pack[byI].Temp[2];
					}
				}
							
				//=============== 电池包保险温度 ===============
				//取最大值比較   //lynn20240527
				
				if (Max2(g_Data.Pack[byI].FuseTemp[0],g_Data.Pack[byI].FuseTemp[1]) > g_Para.basic.FuseTempHAlm * 10)				
				{
					g_Data.Sys.PackFuseTempHChk |= ((u32)1 << byI);
				}else if(Max2(g_Data.Pack[byI].FuseTemp[0],g_Data.Pack[byI].FuseTemp[1]) < (g_Para.basic.FuseTempHAlm - 10) * 10)
				{
					g_Data.Sys.PackFuseTempHChk &= ~((u32)1 << byI);
				}
				
				//=============== 故障风机状态 ===============
				if(g_Data.Pack[byI].OtherSta.Bits.FanFault == 1)
				{
					g_Data.Sys.PackFanFaultChk |= ((u32)1 << byI);
				}else{
					g_Data.Sys.PackFanFaultChk &= ~((u32)1 << byI);
				}
				
				if(g_Data.Flags.SysModel == SYS_II)
				{
					for(byX = BAT_TEMP_SENSOR_NUM; byX < SYS_II_TEMP_SENSOR_NUM; byX ++)
					{
						if(g_Data.Pack[byI].Temp[byX] > PowConnTempMaxTmp)
						{
							PowConnTempMaxTmp = g_Data.Pack[byI].Temp[byX];
							PowConnTempMaxPackNumTmp = byI + 1;
							PowConnTempMaxCellNumTmp = byX + 1;
						}
					}
				}

			}
		}
		g_Data.Sys.PowConnTempMax = PowConnTempMaxTmp;
		g_Data.Sys.PowConnTempMaxPackNum = PowConnTempMaxPackNumTmp;
		g_Data.Sys.PowConnTempMaxCellNum = PowConnTempMaxCellNumTmp;

		g_Data.Sys.Temp3Max = Temp3MaxTmp;
		g_Data.Sys.Temp3Min = Temp3MinTmp;
		g_Data.Sys.PackMaxVolt = PackVoltMaxTmp;
		g_Data.Sys.PackMaxVoltNum = PackVoltMaxNumTmp;
		g_Data.Sys.PackMinVolt = PackVoltMinTmp;
		g_Data.Sys.PackMinVoltNum = PackVoltMinNumTmp;
//=================================================================================================================================================================================

		//双边
	  if(g_Para.basic.CenterLine)
		{
			//负边单体最高 赋值
			g_Data.Sys.CellMaxNeg 			= CellMaxTmp;//单边 单体最高电压
			g_Data.Sys.CellMaxPackNeg 		= CellMaxPackTmp;//最高单体所在PACK
			g_Data.Sys.CellMaxPackNumNeg 	= CellMaxPackNumTmp;//最高单体编号
		
			g_Data.Sys.CellMinNeg 			= CellMinTmp;//单边 单体最低电压
			g_Data.Sys.CellMinPackNeg 		= CellMinPackTmp;//最低单体所在PACK
			g_Data.Sys.CellMinPackNumNeg 	= CellMinPackNumTmp;//最低单体编号
		}else{//单边
			//正边单体最高 赋值
			g_Data.Sys.CellMaxPos 			= g_Data.Sys.CellMax;//单边 单体最高电压
			g_Data.Sys.CellMaxPackPos 		= g_Data.Sys.CellMaxPack;//最高单体所在PACK
			g_Data.Sys.CellMaxPackNumPos 	= g_Data.Sys.CellMaxPackNum;//最高单体编号
		
//			g_Data.Sys.CellMinPos 			= g_Data.Sys.CellMin;//单边 单体最低电压
//			g_Data.Sys.CellMinPackPos 		= g_Data.Sys.CellMinPack;//最低单体所在PACK
//			g_Data.Sys.CellMinPackNumPos 	= g_Data.Sys.CellMinPackNum;//最低单体编号
		}
		if(!g_Data.Sys.PackCommErrAlm)
		{
			//单体过压禁充
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg)		
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CellMax <= (g_Para.basic.cellOV_F-100)) && (g_Data.Sys.CellMaxNeg <= (g_Para.basic.cellOV_F-100)) )
					{					
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg = 0;
					}
				}else{//单边
					if(g_Data.Sys.CellMax <= (g_Para.basic.cellOV_F - 100))
					{					
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg = 0;
					}
				}
			}else
			{
				//双边
				if(g_Para.basic.CenterLine)
				{
					if((g_Data.Sys.CellMax > g_Para.basic.cellOV_F) && (g_Data.Sys.CellMaxNeg > g_Para.basic.cellOV_F) )
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg = 1;		
					}
				}else{//单边
					if(g_Data.Sys.CellMax > g_Para.basic.cellOV_F)
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_F_Chg = 1;		
					}
				}
			}
			
			//单体过压预警
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_A)		
			{
				if(g_Data.Sys.CellMax <= (g_Para.basic.cellOV_F - 100))
				{												
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_A = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMax > g_Para.basic.cellOV_F)
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_A = 1;		
				}
			}
			
			//单体高压保护
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_HV_P)		
			{
				if(g_Data.Sys.CellMax <= (g_Para.basic.cellOV_H - 50))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_HV_P = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMax > g_Para.basic.cellOV_H)
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_HV_P = 1;		
				}
			}
			
			//单体过压保护
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P)		
			{
				if(g_Data.Sys.CellMaxPos <= (g_Para.basic.cellOV_P - 100))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMaxPos > g_Para.basic.cellOV_P)	
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P = 1;	
				}
			}
		//双边
		  if(g_Para.basic.CenterLine)
			{
				if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P_NEG)		
				{
					if(g_Data.Sys.CellMaxNeg <= (g_Para.basic.cellOV_P - 100))		
					{																	
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P_NEG = 0;
					}
				}else
				{
					if(g_Data.Sys.CellMaxNeg > g_Para.basic.cellOV_P)	
					{
						g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_OV_P_NEG = 1;	
					}
				}
			}

			//单体欠压禁放
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_F_Dis)		
			{
				if(g_Data.Sys.CellMin >= (g_Para.basic.cellUV_F + 100))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_F_Dis = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMin < g_Para.basic.cellUV_F)	
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_F_Dis = 1;		
				}
			}
			
			//单体欠压预警
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_A)		
			{
				if(g_Data.Sys.CellMin >= (g_Para.basic.cellUV_A + 100))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_A = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMin < g_Para.basic.cellUV_A)	
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_A = 1;		
				}
			}
			
			//单体低压保护
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_LV_P)		
			{
				if(g_Data.Sys.CellMin >= (g_Para.basic.cellUV_H + 100))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_LV_P = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMin < g_Para.basic.cellUV_H)	
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_LV_P = 1;		
				}
			}
			
			//单体欠压保护
			if(g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_P)		
			{
				if(g_Data.Sys.CellMin >= (g_Para.basic.cellUV_P + 100))		
				{																	
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_P = 0;
				}
			}else
			{
				if(g_Data.Sys.CellMin < g_Para.basic.cellUV_P)	
				{
					g_Data.Sys.BattCheckSta.VoltSta.Bit.Cell_UV_P = 1;
				}
			}

			//充电过温启动风机
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempStartFan)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_START_FUN_C - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempStartFan = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_START_FUN_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempStartFan = 1;		
				}
			}
			
			//充电过温告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempAlarm)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_C - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempAlarm = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempAlarm = 1;		
				}
			}
				
			//充电过温保护
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempP)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_P_C - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempP = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_P_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgOverTempP = 1;		
				}
			}
			
			//放电过温启动风机
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempStartFan)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_START_FUN_C - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempStartFan = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_START_FUN_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempStartFan = 1;		
				}
			}
			
			//放电过温预警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempEarlyWarn)		
			{
				if(g_Data.Sys.BatMaxTemp <= ((g_Para.basic.OVER_TEMP_DC - 1) - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempEarlyWarn = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > (g_Para.basic.OVER_TEMP_DC - 1) * 10)  //比告警值低 1 度	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempEarlyWarn = 1;		
				}
			}

			//放电过温告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempAlarm)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_DC - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempAlarm = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_DC * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempAlarm = 1;		
				}
			}

			//放电过温保护
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempP)		
			{
				if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_P_DC - 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempP = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMaxTemp > g_Para.basic.OVER_TEMP_P_DC * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisOverTempP = 1;		
				}
			}

			//充电低温启动加热
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempHeat)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_START_HEAD_C + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempHeat = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_START_HEAD_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempHeat = 1;		
				}
			}
			
			//充电低温告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempAlarm)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_C + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempAlarm = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempAlarm = 1;		
				}
			}

			//充电低温保护
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempP)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_P_C + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempP = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_P_C * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.ChgUnderTempP = 1;		
				}
			}

			//放电低温启动加热
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempHeat)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_START_HEAT_DC + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempHeat = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_START_HEAT_DC * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempHeat = 1;		
				}
			}

			//放电低温预警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempEarlyWarn)		
			{
				if(g_Data.Sys.BatMinTemp >= ((g_Para.basic.UNDER_TEMP_DC + 1) + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempEarlyWarn = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < (g_Para.basic.UNDER_TEMP_DC + 1) * 10)	//比告警值高 1 度
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempEarlyWarn = 1;		
				}
			}

			
			//放电低温告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempAlarm)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_DC + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempAlarm = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_DC * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempAlarm = 1;		
				}
			}
			
			//放电低温保护
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempP)		
			{
				if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_P_DC + 5) * 10)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempP = 0;
				}
			}else
			{
				if(g_Data.Sys.BatMinTemp < g_Para.basic.UNDER_TEMP_P_DC * 10)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.DisUnderTempP = 1;		
				}
			}
			
			//风道温度差告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.WindPassT_DiffAlarm)		
			{
				if((g_Data.Sys.Temp3Max - g_Data.Sys.Temp3Min) <= 50)		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.WindPassT_DiffAlarm = 0;
				}
			}else
			{
				if((g_Data.Sys.Temp3Max - g_Data.Sys.Temp3Min) > 50)	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.WindPassT_DiffAlarm = 1;		
				}
			}

			//所有位置温度差告警
			if(g_Data.Sys.BattCheckSta.TempSta.Bit.TempDiffAlarm)		
			{
				if((g_Data.Sys.BatMaxTemp - g_Data.Sys.BatMinTemp) < ((g_Para.basic.OVER_TEMP_START_FUN_DC) * 10))		
				{																	
					g_Data.Sys.BattCheckSta.TempSta.Bit.TempDiffAlarm = 0;
				}
			}else
			{
				if((g_Data.Sys.BatMaxTemp - g_Data.Sys.BatMinTemp) > (g_Para.basic.OVER_TEMP_START_FUN_DC * 10))	
				{
					g_Data.Sys.BattCheckSta.TempSta.Bit.TempDiffAlarm = 1;		
				}
			}		
			
			if(g_Data.Flags.SysModel == SYS_II)
			{			
				//动力插件过温告警
				if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverAlm)		
				{
					if(g_Data.Sys.PowConnTempMax <= (g_Para.basic.POW_CONN_TEMP_A - 5) * 10)		
					{																	
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverAlm = 0;
					}
				}else
				{
					if(g_Data.Sys.PowConnTempMax > g_Para.basic.POW_CONN_TEMP_A * 10)	
					{
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverAlm = 1;		
					}
				}
				//动力插件过温禁充禁放
				if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverF)		
				{
					if(g_Data.Sys.PowConnTempMax <= (g_Para.basic.POW_CONN_TEMP_F - 5) * 10)		
					{																	
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverF = 0;
					}
				}else
				{
					if(g_Data.Sys.PowConnTempMax > g_Para.basic.POW_CONN_TEMP_F * 10)	
					{
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverF = 1;		
					}
				}
				//动力插件过温保护
				if(g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverP)		
				{
					if(g_Data.Sys.PowConnTempMax <= (g_Para.basic.POW_CONN_TEMP_P - 5) * 10)		
					{																	
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverP = 0;
					}
				}else
				{
					if(g_Data.Sys.PowConnTempMax > g_Para.basic.POW_CONN_TEMP_P * 10)	
					{
						g_Data.Sys.BattCheckSta.TempSta.Bit.PowConnTempOverP = 1;		
					}
				}
			}
		}
		
		
		
		
		#ifdef BAT_FIRE_PTC_EN
		{
			uint8_t byU=0,byJ=0;
			//消防异常告警
			if(g_Data.Sys.RelaySta & IN_FIRE) { // BCU的消防信号检测
				byJ ++;//控制板检测到消防信号
			} else {
				for(byU=0; byU<g_Para.basic.packNum; byU++)
				{
					if(g_Data.Pack[byU].OtherSta.Bits.Fire_Abnormal == 1) {
						byJ ++;//BMU检测到消防信号
					}
				}
			}

			if(!byJ)
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.Fire_Abnormal = 0; //采集的原始信号 
////				GPIO_SetOutRelay(1, 1);
			}else
			{
				g_Data.Sys.BattCheckSta.OtherSta.Bit.Fire_Abnormal = 1;
			}
		}
		#else
			g_Data.Sys.BattCheckSta.OtherSta.Bit.Fire_Abnormal = 0;
		#endif
		
    //双边
		if(g_Para.basic.CenterLine)
		{
			g_CheckCtx.glBattPackVoltSum = 0;
			for(byX = 0; byX < (g_Para.basic.packNum>>1); byX ++)
			{
				g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
			}
			
			g_Data.Sys.CoreVoltPos =	g_CheckCtx.glBattPackVoltSum / 100;		

			g_CheckCtx.glBattPackVoltSum = 0;	
			for(byX = (g_Para.basic.packNum>>1); byX < g_Para.basic.packNum; byX ++)
			{
				g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
			}
			
			g_Data.Sys.CoreVoltNeg =	g_CheckCtx.glBattPackVoltSum / 100;
		}else{//单边
			g_CheckCtx.glBattPackVoltSum = 0;
			for(byX = 0; byX < g_Para.basic.packNum; byX ++)
			{
				g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
			}
			g_Data.Sys.CoreVoltPos = g_CheckCtx.glBattPackVoltSum / 100;
		}

		//计算在线模块数
		for(byI=0, byX=0; byI < g_Para.basic.packNum; byI++)
		{
			if(!(g_Data.Sys.PackCommErrAlm & ((u32)1 << byI)))  //通信正常
			{
				byX++;		
			}
		}
		
		if(byX == 0)
		{
			g_Data.Sys.CellAvgVolt = 0;	
			g_Data.Sys.CellAvgVoltPos = 0;	
			g_Data.Sys.CellAvgVoltNeg = 0;	
			g_Data.Sys.BatMaxTemp = 0;
			g_Data.Sys.BatMaxTemp = 0;
			g_Data.Sys.BatMinTemp = 0;
			
			g_Data.Sys.CellMax = 0;
			g_Data.Sys.CellMin = 0;
			g_Data.Sys.CellMaxPack = 0;
			g_Data.Sys.CellMaxPackNum = 0;
			g_Data.Sys.CellMinPack = 0;
			g_Data.Sys.CellMinPackNum = 0;
			g_Data.Sys.MaxTempInPack = 0;
			g_Data.Sys.MaxTempInPackNum = 0;
			g_Data.Sys.MinTempInPack = 0;
			g_Data.Sys.MinTempInPackNum = 0;
			
			g_Data.Sys.Temp3Max = 0;//电池包中温度探头3的最大值 
			g_Data.Sys.Temp3Min = 0;//电池包中温度探头3的最小值 
		}else
		{
			//计算单体平均电压
			//双边
			if(g_Para.basic.CenterLine)
			{
					g_Data.Sys.CellAvgVoltPos = (u32)(g_Data.Sys.CoreVoltPos) * 200 / (g_Para.basic.CellNum * byX);
					g_Data.Sys.CellAvgVoltNeg = (u32)(g_Data.Sys.CoreVoltNeg) * 200 / (g_Para.basic.CellNum * byX);
					g_Data.Sys.CellAvgVolt = (g_Data.Sys.CellAvgVoltPos + g_Data.Sys.CellAvgVoltNeg)>>1;
			}else{//单边
					g_Data.Sys.CellAvgVolt = (u32)g_Data.Sys.CoreVoltPos * 100 / (g_Para.basic.CellNum * byX);
			}		
		}	
	}	
}

/**
 * @brief  find number of balance Cell
 * @param  None
 * @return number of balance Cell, 1-16.
 */
u8 CHECK_findBalNum(u16 balCtrl)
{
	u8 i, j;
	
	j = 0;
	for(i=0; i<16; i++)
	{
		if(0x0001 == ((balCtrl>>i) & 0x0001) ) 
		{
			j = i+1;
			break;
		}
	}
	
	return j;
}

/**
 * @brief  Cell balance judge
 * @param  None
 * @return None
 */
void CHECK_CellBalJudge(void)
{
	u8 byI;
	u8 byX;
	u8 byV;
	u8 i;
	u16 u16tmp;
	u16 CellMax			= 0;//单体最高电压
	u16 CellMaxPack		= 0;//最高单体所在PACK
	u16 CellMaxPackNum	= 0;//最高单体编号
	u16 CellMin			= 0;//单体最低电压	
	u16 CellMinPack		= 0;//最低单体所在PACK
	u16 CellMinPackNum	= 0;//最低单体编号
	u16 CellNum;  //当前电池包里 电芯个数
		
	u16 CellMaxHalf		;//单边 单体最高电压
	u16 CellMaxPackHalf	;//最高单体所在PACK
	u16 CellMaxPackNumHalf;//最高单体编号

	u16 CellMinHalf		;//单边 单体最低电压
	u16 CellMinPackHalf	;//最低单体所在PACK
	u16 CellMinPackNumHalf;//最低单体编号
	
	
	
	for(i=0; i<2; i++)
	{
		byV	= 1;
		for(byI = 0; byI < g_Para.basic.packNum; byI ++)
		{
			#if (BAT_CELL_NUM_S1 != 0)
				if(byI == 15) {
					CellNum = BAT_CELL_NUM_S1;
				} else {
					CellNum = g_Para.basic.CellNum;
				}
			#else
				CellNum = g_Para.basic.CellNum;
			#endif
				
			if(0 == i) {//1
				g_Data.Sys.PackVolt[byI] = 0;
				//双边
				if(g_Para.basic.CenterLine)
				{
					if(byI == (g_Para.basic.packNum>>1))//正边单体最高计算已经完毕
					{
						//正边单体最高 最低赋值
						g_Data.Sys.CellMaxPos 			= CellMaxHalf;//单边 单体最高电压
						g_Data.Sys.CellMaxPackPos 		= CellMaxPackHalf;//最高单体所在PACK
						g_Data.Sys.CellMaxPackNumPos 	= CellMaxPackNumHalf;//最高单体编号
						
						g_Data.Sys.CellMinPos 			= CellMinHalf;//单边 单体最低电压
						g_Data.Sys.CellMinPackPos 		= CellMinPackHalf;//最低单体所在PACK
						g_Data.Sys.CellMinPackNumPos 	= CellMinPackNumHalf;//最低单体编号
						
						CellMaxHalf			= g_Data.Pack[byI].CellVoltR[16-CellNum];//
						CellMaxPackHalf		= byI + 1;//
						CellMaxPackNumHalf	= 1;//
						
						CellMinHalf			= CellMaxHalf;//
						CellMinPackHalf		= CellMaxPackHalf;//
						CellMinPackNumHalf	= CellMaxPackNumHalf;//
					}
				}
			}
			else if(1 == i) {//2
				//双边
				if(g_Para.basic.CenterLine)
				{
					if(byI == (g_Para.basic.packNum>>1))//正边单体最高计算已经完毕
					{
						//正边单体次高 次低赋值
						g_Data.Sys.CellMaxPos2 			= CellMaxHalf;//单边 单体最高电压
						g_Data.Sys.CellMaxPackPos2 		= CellMaxPackHalf;//最高单体所在PACK
						g_Data.Sys.CellMaxPackNumPos2 	= CellMaxPackNumHalf;//最高单体编号
						
						g_Data.Sys.CellMinPos2 			= CellMinHalf;//单边 单体最低电压
						g_Data.Sys.CellMinPackPos2 		= CellMinPackHalf;//最低单体所在PACK
						g_Data.Sys.CellMinPackNumPos2 	= CellMinPackNumHalf;//最低单体编号
						
						//如果负边最高、最低包号 != 负边第1个包号
						if(  (g_Data.Sys.CellMaxPackNeg != (byI + 1)) 
							 ||(g_Data.Sys.CellMinPackNeg != (byI + 1)) )
						{
							u16tmp = byI;
						} else {
							u16tmp = byI + 1;//负边最高、最低包号有一个 == 负边第1个包号
					
							if(  (g_Data.Sys.CellMaxPackNeg == (byI + 2)) 
								 ||(g_Data.Sys.CellMinPackNeg == (byI + 2)) )
							{
								u16tmp += 1;//负边最高、最低包号有一个 == 负边第2个包号
							}
						}
						//负边次高 次低临时变量赋初值
						CellMaxHalf			= g_Data.Pack[u16tmp].CellVoltR[16-CellNum];//
						CellMaxPackHalf		= u16tmp + 1;//
						CellMaxPackNumHalf	= 1;//
						
						CellMinHalf			= CellMaxHalf;//
						CellMinPackHalf		= CellMaxPackHalf;//
						CellMinPackNumHalf	= CellMaxPackNumHalf;//
					}
					
					if(  (g_Data.Sys.CellMaxPackPos == (byI + 1))
						 ||(g_Data.Sys.CellMinPackPos == (byI + 1)) 
						 ||(g_Data.Sys.CellMaxPackNeg == (byI + 1)) 
						 ||(g_Data.Sys.CellMinPackNeg == (byI + 1)) )
					{
						continue;
					}
				}else{//单边
					if(  (g_Data.Sys.CellMaxPack == (byI + 1))
						 ||(g_Data.Sys.CellMinPack == (byI + 1)) )
					{
						continue;
					}
				}

			}
			else {
				if(  (g_Data.Sys.CellMaxPack == (byI + 1))
				   ||(g_Data.Sys.CellMinPack == (byI + 1))
				   ||(g_Data.Sys.CellMaxPackPos2 == (byI + 1))
				   ||(g_Data.Sys.CellMinPackPos2 == (byI + 1)) )
				{
					continue;
				}
			}
			
			if(!(g_Data.Sys.PackCommErrAlm & (((u32)0x0001) << byI)))//每个包通信正常
			{
				for(byX = (16-CellNum); byX < 16; byX ++)
				{
					if(byV == 1)//取第一个在线电池包的第一个温度电压
					{
						byV = 0;

						CellMax			= g_Data.Pack[byI].CellVoltR[byX];//单体最高电压
						CellMaxPack		= byI + 1;//最高单体所在PACK
						CellMaxPackNum	= byX + 1+ CellNum - 16;//最高单体编号
						
						CellMin			= CellMax;		//单体最低电压	
						CellMinPack		= CellMaxPack;	//最低单体所在PACK
						CellMinPackNum	= CellMaxPackNum;//最低单体编号
						
						if((0 == i)||(1 == i)) {
							//双边
							if(g_Para.basic.CenterLine)
							{
								CellMaxHalf			= CellMax;		//单边 单体最高电压
								CellMaxPackHalf		= CellMaxPack;	//最高单体所在PACK
								CellMaxPackNumHalf	= CellMaxPackNum;//最高单体编号
							
								CellMinHalf			= CellMax;		//单边 单体最高电压
								CellMinPackHalf		= CellMaxPack;	//最高单体所在PACK
								CellMinPackNumHalf	= CellMaxPackNum;//最高单体编号
							}
						}
					}else
					{
						//所有电池包最大单体电压	
						if(CellMax < g_Data.Pack[byI].CellVoltR[byX])
						{
							CellMax			= g_Data.Pack[byI].CellVoltR[byX];
							CellMaxPack		= byI + 1;
							CellMaxPackNum	= byX + 1+ CellNum - 16;
						}
						//所有电池包最小单体电压
						if(CellMin > g_Data.Pack[byI].CellVoltR[byX])
						{
							CellMin 		= g_Data.Pack[byI].CellVoltR[byX];
							CellMinPack 	= byI + 1;
							CellMinPackNum 	= byX + 1 + CellNum - 16;
						}
						
						if((0 == i)||(1 == i)) {
							//双边
							if(g_Para.basic.CenterLine)
							{
								if(CellMaxHalf < g_Data.Pack[byI].CellVoltR[byX])
								{
									CellMaxHalf 		= g_Data.Pack[byI].CellVoltR[byX];
									CellMaxPackHalf 	= byI + 1;
									CellMaxPackNumHalf	= byX + 1+ CellNum - 16;
								}
								
								if(CellMinHalf > g_Data.Pack[byI].CellVoltR[byX])
								{
									CellMinHalf 		= g_Data.Pack[byI].CellVoltR[byX];
									CellMinPackHalf 	= byI + 1;
									CellMinPackNumHalf 	= byX + 1 + CellNum - 16;
								}
							}
						}
					}

					if(0 == i) {//1//电池包总电压
						g_Data.Sys.PackVolt[byI] += g_Data.Pack[byI].CellVoltR[byX];
					}
				}
			}
		}
		
		if(0 == i){
			g_Data.Sys.CellMax 			= CellMax;//单体最高电压
			g_Data.Sys.CellMaxPack 		= CellMaxPack;//最高单体所在PACK
			g_Data.Sys.CellMaxPackNum 	= CellMaxPackNum;//最高单体编号
			
			g_Data.Sys.CellMin 			= CellMin;//单体最低电压
			g_Data.Sys.CellMinPack 		= CellMinPack;//最低单体所在PACK
			g_Data.Sys.CellMinPackNum 	= CellMinPackNum;//最低单体编号
			//双边
			if(g_Para.basic.CenterLine)
			{
					//负边单体最高 赋值
					g_Data.Sys.CellMaxNeg 			= CellMaxHalf;//单边 单体最高电压
					g_Data.Sys.CellMaxPackNeg 		= CellMaxPackHalf;//最高单体所在PACK
					g_Data.Sys.CellMaxPackNumNeg 	= CellMaxPackNumHalf;//最高单体编号
					
					g_Data.Sys.CellMinNeg 			= CellMinHalf;//单边 单体最低电压
					g_Data.Sys.CellMinPackNeg 		= CellMinPackHalf;//最低单体所在PACK
					g_Data.Sys.CellMinPackNumNeg 	= CellMinPackNumHalf;//最低单体编号
			}else{//单边
					//正边单体最高 赋值
					g_Data.Sys.CellMaxPos 			= g_Data.Sys.CellMax;//单边 单体最高电压
					g_Data.Sys.CellMaxPackPos 		= g_Data.Sys.CellMaxPack;//最高单体所在PACK
					g_Data.Sys.CellMaxPackNumPos 	= g_Data.Sys.CellMaxPackNum;//最高单体编号
				
	//				g_Data.Sys.CellMinPos 			= g_Data.Sys.CellMin;//单边 单体最低电压
	//				g_Data.Sys.CellMinPackPos 		= g_Data.Sys.CellMinPack;//最低单体所在PACK
	//				g_Data.Sys.CellMinPackNumPos 	= g_Data.Sys.CellMinPackNum;//最低单体编号
			}
		} else if(1 == i){
			//双边
			if(g_Para.basic.CenterLine)
			{
					//负边 次高 次低
					g_Data.Sys.CellMaxNeg2			= CellMaxHalf;//单体最高电压 次高
					g_Data.Sys.CellMaxPackNeg2		= CellMaxPackHalf;//最高单体所在PACK
					g_Data.Sys.CellMaxPackNumNeg2	= CellMaxPackNumHalf;//最高单体编号
					
					g_Data.Sys.CellMinNeg2			= CellMinHalf;//单体最低电压	
					g_Data.Sys.CellMinPackNeg2		= CellMinPackHalf;//最低单体所在PACK
					g_Data.Sys.CellMinPackNumNeg2	= CellMinPackNumHalf;//最低单体编号
			}else{//单边
					g_Data.Sys.CellMaxPos2			= CellMax;//单体最高电压 次高
					g_Data.Sys.CellMaxPackPos2		= CellMaxPack;//最高单体所在PACK
					g_Data.Sys.CellMaxPackNumPos2	= CellMaxPackNum;//最高单体编号
					
					g_Data.Sys.CellMinPos2			= CellMin;//单体最低电压	
					g_Data.Sys.CellMinPackPos2		= CellMinPack;//最低单体所在PACK
					g_Data.Sys.CellMinPackNumPos2	= CellMinPackNum;//最低单体编号
			}
		} else {
			g_Data.Sys.CellMax3			= CellMax;//单体最高电压 次次高
			g_Data.Sys.CellMaxPack3		= CellMaxPack;//最高单体所在PACK
			g_Data.Sys.CellMaxPackNum3	= CellMaxPackNum;//最高单体编号
			
			g_Data.Sys.CellMin3			= CellMin;//单体最低电压
			g_Data.Sys.CellMinPack3		= CellMinPack;//最低单体所在PACK
			g_Data.Sys.CellMinPackNum3	= CellMinPackNum;//最低单体编号
		}
	}
	
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		g_CheckCtx.glBattPackVoltSum = 0;
		for(byX = 0; byX < (g_Para.basic.packNum>>1); byX ++)
		{
			g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
		}
		
		g_Data.Sys.CoreVoltPos =	g_CheckCtx.glBattPackVoltSum / 100;		

		g_CheckCtx.glBattPackVoltSum = 0;	
	for(byX = (g_Para.basic.packNum>>1); byX < g_Para.basic.packNum; byX ++)
	{
		g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
	}
	
	g_Data.Sys.CoreVoltNeg =	g_CheckCtx.glBattPackVoltSum / 100;
	}else{//单边
		g_CheckCtx.glBattPackVoltSum = 0;
		for(byX = 0; byX < g_Para.basic.packNum; byX ++)
		{
			g_CheckCtx.glBattPackVoltSum += g_Data.Sys.PackVolt[byX];
		}
		g_Data.Sys.CoreVoltPos =	g_CheckCtx.glBattPackVoltSum / 100;
	}

	//计算在线模块数
	for(byI=0, byX=0; byI < g_Para.basic.packNum; byI++)
	{
		if(!(g_Data.Sys.PackCommErrAlm & ((u32)1 << byI)))  //通信正常
		{
			byX++;		
		}
	}
	
	if(byX == 0)
	{
		g_Data.Sys.CellAvgVolt = 0;	
		g_Data.Sys.CellAvgVoltPos = 0;	
		g_Data.Sys.CellAvgVoltNeg = 0;	
		g_Data.Sys.BatMaxTemp = 0;
		g_Data.Sys.BatMaxTemp = 0;
		g_Data.Sys.BatMinTemp = 0;
		
		g_Data.Sys.CellMax = 0;
		g_Data.Sys.CellMin = 0;
		g_Data.Sys.CellMaxPack = 0;
		g_Data.Sys.CellMaxPackNum = 0;
		g_Data.Sys.CellMinPack = 0;
		g_Data.Sys.CellMinPackNum = 0;
		
		g_Data.Sys.MaxTempInPack = 0;
		g_Data.Sys.MaxTempInPackNum = 0;
		g_Data.Sys.MinTempInPack = 0;
		g_Data.Sys.MinTempInPackNum = 0;
		
		g_Data.Sys.Temp3Max = 0;//电池包中温度探头3的最大值 
		g_Data.Sys.Temp3Min = 0;//电池包中温度探头3的最小值 
	}else
	{
		//计算单体平均电压
    //双边
	  if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.CellAvgVoltPos = (u32)(g_Data.Sys.CoreVoltPos) * 200 / (g_Data.Sys.CellQty);
			g_Data.Sys.CellAvgVoltNeg = (u32)(g_Data.Sys.CoreVoltNeg) * 200 / (g_Data.Sys.CellQty);
			g_Data.Sys.CellAvgVolt = (g_Data.Sys.CellAvgVoltPos + g_Data.Sys.CellAvgVoltNeg)>>1;
		}else{//单边
			g_Data.Sys.CellAvgVolt = (u32)g_Data.Sys.CoreVoltPos * 100 / (g_Data.Sys.CellQty);
		}
		
		if(g_Data.Sys.CellAvgVolt < 3320)
		{
			for(byI = 0; byI < g_Para.basic.packNum; byI++)
			{
				g_Data.Pack[byI].BalPauseCnt = 0;//均衡暂停计数器 清零
			}
		}
	}
}






