
#include "Third.h"
#include <string.h>
#include "BmsCtrl.h"
#include "Global.h"
#include "gpio.h"
#include "timer.h"
#include "DataSave.h"
#include "Alarm.h"
#include "delay.h"
#include "BattCalc.h"
#include "Pack.h"
#include "Sample.h"
#include "Global.h"
#include "Parallel.h"

extern uint16_t ADC_ConvertedValue[4];
BMSCTRL_CTX g_BmsCtrlCtx; //应用上下文
uint8_t PreDisToDisDly = 0;
u16 m_CanntDisSoc = 0;//禁止放电时soc的值
extern u8 m_CurrHighTH; 
extern u8 m_CurrLowTH;




void InitBmsCtrl(void)
{	
	g_Data.Sys.ChgLimitVoltPos = 0;
	g_Data.Sys.ChgLimitCurrPos = 0;
	g_Data.Sys.ChgLimitVoltNeg = 0;
	g_Data.Sys.ChgLimitCurrNeg = 0;
	g_Data.Flags.ManualStartFlag	= 0;
	g_Data.Flags.ManualStopFlag		= 0;
	g_Data.Flags.BrkTripDis			= 0;
	g_Data.Sys.BmsLockReason = 0;
	g_BmsCtrlCtx.OnceVerErr = 0;
	
	memset(&g_BmsCtrlCtx, 0, sizeof(g_BmsCtrlCtx));
	
	g_BmsCtrlCtx.StandbyModeFirstFlag = 1;		//用于上电启动通信异常判断
	
	g_Data.Sys.ModeSwichCnt = 0;
	fnTurnToPowerOnMode();
}

void fnBmsCtrlProc(void)
{
	if(g_Data.Flags.InitAlarmDly)  return;
	
	BMS_TripCtrl();//脱扣动作控制
	////万转关机时，提前进入锁定模式并重新计算限流值
	if(g_ParallelLimitEvt.ForceCalcLimit){
		g_ParallelLimitEvt.ForceCalcLimit = 0;
		fnBmsModeSwitch();
		fnCalcLimitChgValue();
	}
	
	
	if((Timer_GetMsDif(g_BmsCtrlCtx.BmsCtrlTim, Timer_GetMs()) > 250)
		||(g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal))////????优化掉 气凝胶使能
	{
		g_BmsCtrlCtx.BmsCtrlTim = Timer_GetMs();
		
		fnBmsModeSwitch();
		fnModFanAndHeatCtrl();   		//电池包自己控制,BCU也会整体下发
		fnSysFanAndHeatCtrl();	        //电池系统风机和加热控制		//ds1202
		fnCalcLimitChgValue();		

		if((g_Para.basic.CenterLine == 0) && (g_Para.basic.Current_Device ==  0))
		{
			fnGRES_Led_Ctrl();
			
		}

		
	}
	
}

void fnBmsModeSwitch(void)
{	
	if(g_Data.Sys.gbBattSta != TEST_MODE)
	{

		BMS_EnterLock();//万转开关、EPO等进入锁定的判断
	}
	
	// 万转关机请求已锁存：持续执行锁定下电流程   lsy20261114
	if(g_Data.Flags.ManualOffLatched)
	{
		if(g_Data.Sys.gbBattSta != LOCK_MODE)
		{
				fnTurnToLockMode(MANUAL_OFF);
				fnModeSwitchRecord(1);
		}

		BMS_ModeLock();
		BMS_updateWorkSta();   
		return;
	}
	
	
	if((g_Para.basic.TestModeEn == 0xA55A)&&(g_Data.Sys.gbBattSta != TEST_MODE)&&(g_Data.Sys.PackCommErrAlm)){
		g_BmsCtrlCtx.testDly++;
		if(g_BmsCtrlCtx.testDly >= POWERON_DLY_TIME_3S)
		{
			fnTurnToTestMode();		
		}
	}	
	switch(g_Data.Sys.gbBattSta)
	{
		case POWERON_MODE:	//上电模式处理
			BMS_ModePoweon();
			break;
		case STANDBY_MODE:	//启动步骤
			BMS_ModeStandby();
			break;
		case ALONE_MODE:	//静置			
			BMS_ModeAlone();
			break;
		case CHARGE_MODE:	//充电
			BMS_ModeCharge();
			break;
		case DISCHG_MODE:	//放电
			BMS_ModeDischarge();
			break;
		case WAIT_CHG_MODE:	//充电等待
			BMS_ModeWaitChg();
			break;
		case WAIT_DIS_MODE:	//放电等待
			BMS_ModeWaitDischge();
			break;
		case LOCK_MODE:		//锁定
			BMS_ModeLock();
			break;
		case TEST_MODE:
			BMS_ModeTest();
			break;
		default:
			break;
	}
	
	BMS_updateWorkSta();//更新开关机、工作状态
}

void fnTurnToTestMode(void)
{
	GPIO_ChgRlyOn();
	GPIO_DisRlyOn();
	BEEP_CTRL(OFF);	
	g_Data.Sys.gbBattSta = TEST_MODE;
}
void BMS_ModeTest(void)
{		
	if(g_Para.basic.TestModeEn == 0)
	{
		fnTurnToStandbyMode();
	}
	
	if(g_Data.Sys.RelaySta & BMS_MANUAL_SWITCH_OFF)//万转关机
	{
		fnTurnToLockMode(MANUAL_OFF);
		g_Para.basic.TestModeEn = 0;
		fnModeSwitchRecord(1);
	}
}

//万转开关、EPO等进入锁定的判断
void BMS_EnterLock(void)
{
	u8 i;
	u8 VerCellNum1,VerCellNum2,VerCellNum;
	u8 BmuV6_Cnt = 0;
	
	
	if(g_Data.Sys.gbBattSta != LOCK_MODE)//EPO关机（旋钮/干接点）
	{
		if(g_Data.Sys.RelaySta & BMS_MANUAL_SWITCH_OFF)//万转关机
		{
			fnTurnToLockMode(MANUAL_OFF);
			fnModeSwitchRecord(1);
		}
		
		if(g_Data.Flags.InRelayEpoStop == 1)//EPO关机
		{
			fnTurnToLockMode(EOP_OFF);
			fnModeSwitchRecord(55);			
		}
		
		if(g_Data.Flags.RemoteSysOff == 1)//远程关机(485)
		{
			fnWarnRecStore(EPO_OFF, EPO_REMOTE_OFF);//报警//1：远程关机
			fnTurnToLockMode(REMOTE_OFF);
			fnModeSwitchRecord(56);
		}
		
		//Can Hall通信异常转锁定
		if((g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallCommFault)
			||(g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallDataInvalid))
		{
			fnTurnToLockMode(CAN_HALL_COMM_ERR_OFF);
			fnModeSwitchRecord(47);	
		}
	}
	
	if((g_Data.Sys.gbBattSta != LOCK_MODE) && (g_Data.Sys.gbBattSta != POWERON_MODE)) // 上电
	{
		//手动屏幕关机
		if(g_Data.Flags.ManualStopFlag)
		{
			fnTurnToLockMode(COMMAND_OFF);
			g_Data.Flags.ManualStopFlag = 0;
			fnModeSwitchRecord(2);
		}
		//放电过温
		if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP)
		{
			//延时5S用于并机通信判断
			if(g_BmsCtrlCtx.DisTempOverStopDly < POWERON_DLY_TIME_5S)
			{
				g_BmsCtrlCtx.DisTempOverStopDly ++;
			}else
			{
				fnTurnToLockMode(DISC_TEMP_OVER_OFF);
				fnModeSwitchRecord(3);
			}
		}else
		{
			g_BmsCtrlCtx.DisTempOverStopDly = 0;
		}
		//放电低温
		if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempP)
		{
			//延时5S用于并机通信判断
			if(g_BmsCtrlCtx.DisTempUnderStopDly < POWERON_DLY_TIME_5S)
			{
				g_BmsCtrlCtx.DisTempUnderStopDly ++;
			}else
			{
				fnTurnToLockMode(DISC_TEMP_UNDER_OFF);
				fnModeSwitchRecord(4);
			}
		}else
		{
			g_BmsCtrlCtx.DisTempUnderStopDly = 0;
		}
		
		#ifdef BAT_FIRE_PTC_EN
		//消防保护
		if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal) // 对外输出的信号
		{
			fnTurnToLockMode(FIRE_PCT_OFF);
			fnModeSwitchRecord(5);
		}
		#endif
		if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.H2Protect) //氢气保护
		{
			fnTurnToLockMode(H2_PROTECT);
			fnModeSwitchRecord(84);
		}
		
		if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.TampSampFault)//温度采样告警
		{
			fnTurnToLockMode(TAMP_SAMP_FAULT_OFF);
			fnModeSwitchRecord(82);
		}

		if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverP) //动力插件过温保护
		{
			fnTurnToLockMode(POWCONN_TEMP_OVER_PROTECT);
			fnModeSwitchRecord(83);
		}
	}
	
	if(g_Data.Sys.gbBattSta != LOCK_MODE) 
	{
		//正负边放电接触器故障（吸合/断开故障）
		if(g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOn)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(DISC_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = POS_CONTACTOR_ON_FAULT;
			fnModeSwitchRecord(6);
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOff)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(DISC_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = POS_CONTACTOR_OFF_FAULT;
			fnModeSwitchRecord(50);	
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOn)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(DISC_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = NEG_CONTACTOR_ON_FAULT;
			fnModeSwitchRecord(53);
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayNegOff)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(DISC_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = NEG_CONTACTOR_OFF_FAULT;
			fnModeSwitchRecord(54);
		}
		
		//正负边充电接触器故障（吸合/断开故障）
		if(g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOn)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = POS_CONTACTOR_ON_FAULT;
			fnModeSwitchRecord(7);	
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOff)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = POS_CONTACTOR_OFF_FAULT;
			fnModeSwitchRecord(58);	
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOn)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = NEG_CONTACTOR_ON_FAULT;
			fnModeSwitchRecord(60);	
		}else if(g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOff)
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
			fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
			g_Data.Sys.BmsTripReason = NEG_CONTACTOR_OFF_FAULT;
			fnModeSwitchRecord(61);	
		}
		
		//电芯变化率比平均单体变化率差异大于（10%），认为电芯出现异常，不再充放电
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.CellRatePct) {
			fnTurnToLockMode(CELL_CHANGE_RATE_OFF);
			fnModeSwitchRecord(79);
		}
		
		//单体高压保护,认为系统异常,脱扣
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P)
		{
			fnTurnToLockMode(CELL_HIGH_PROTECT);
			fnModeSwitchRecord(80);
		}
		

	}		
	
	if(g_Data.Flags.Reset == 1)//复位
	{
		g_Data.Flags.Reset = 0;//
		fnWarnRecStore(EPO_OFF, EPO_RESET);//
		fnTurnToLockMode(RESET_OFF);
		fnModeSwitchRecord(57);
	}
	
	VerCellNum1 = g_Data.Pack[0].SoftVersion >> 12;
	//BMU电芯数版本不一致转锁定状态	
	if((g_Pack.AskPackAddr == 21)&&(g_BmsCtrlCtx.OnceVerErr == 0)){
		g_BmsCtrlCtx.OnceVerErr = 1;
		
		for(i = 1;i < g_Para.basic.packNum; i++)
		{
			VerCellNum2 = g_Data.Pack[i].SoftVersion >> 12;
			if(VerCellNum1 == VerCellNum2){					
			}else{			
				fnTurnToLockMode(BMU_CELL_NUM_ERR_OFF);
				fnWarnRecStore(EPO_OFF, VER_ERR);//报警
				break;
			}
		}
		
		for(i = 0;i < g_Para.basic.packNum; i++)
		{
			if(((g_Data.Pack[i].SoftVersion >> 8)&0x000F) == 6)
			{
				BmuV6_Cnt++;
			}
		}
		
		if(BmuV6_Cnt == g_Para.basic.packNum)
		{
			g_Data.Flags.SysModel = SYS_II;
			g_Data.Flags.BatTempSensorNum = SYS_II_TEMP_SENSOR_NUM;		
		}else if(BmuV6_Cnt == 0)
		{
			g_Data.Flags.SysModel = SYS_I;
			g_Data.Flags.BatTempSensorNum = BAT_TEMP_SENSOR_NUM;
		}else{
			fnTurnToLockMode(BMU_MAJOR_VER_ERR_OFF);
		}
	}
	
	
	
	if(VerCellNum1 == 0)
	{
		VerCellNum = 16;
	}else{
	  VerCellNum = VerCellNum1;
	}
	
	//电芯数参数设置错误转锁定
	if(g_Pack.AskPackAddr == 21){
		if(VerCellNum == g_Para.basic.CellNum)
		{
			g_Data.Sys.BattAlarmSta.VoltSta.Bit.CellNumErr = 0;
		}else
		{
			fnTurnToLockMode(CELL_NUM_SET_ERR_OFF);
			g_Data.Sys.BattAlarmSta.VoltSta.Bit.CellNumErr = 1;
		}
	}
	
	//充电频繁过流转锁定
	g_BmsCtrlCtx.ChgToLockDly_OverCurr++;
	if(g_BmsCtrlCtx.ChgToLockDly_OverCurr <= POWERON_DLY_TIME_15M)
	{
		if(g_Data.Flags.ChgOverCurrCnt >= 5)
		{
			g_Data.Flags.ChgOverCurrCnt = 0;
			g_BmsCtrlCtx.ChgToLockDly_OverCurr = 0;
			fnTurnToLockMode(FREQUENT_CHG_OVERCURR_OFF);
			return;
		}				
	}else{
		g_Data.Flags.ChgOverCurrCnt = 0;
		g_BmsCtrlCtx.ChgToLockDly_OverCurr = 0;
	}
	
	//放电频繁过流转锁定
	g_BmsCtrlCtx.DisToLockDly_OverCurr++;
	if(g_BmsCtrlCtx.DisToLockDly_OverCurr <= POWERON_DLY_TIME_15M)
	{
		if(g_Data.Flags.DisOverCurrCnt >= 5)
		{
			g_Data.Flags.DisOverCurrCnt = 0;
			g_BmsCtrlCtx.DisToLockDly_OverCurr = 0;
			fnTurnToLockMode(FREQUENT_DIS_OVERCURR_OFF);
		}				
	}else{
		g_Data.Flags.DisOverCurrCnt = 0;
		g_BmsCtrlCtx.DisToLockDly_OverCurr = 0;
	}
	
}


//上电模式处理
void BMS_ModePoweon(void)
{
	if(g_BmsCtrlCtx.BmsPowerOnDly)//500ms延时
	{
		g_BmsCtrlCtx.BmsPowerOnDly --;
		return;
	}
	if(g_Para.basic.InsMonitorEn == 1)
	{
		g_Data.Flags.InsFlg = 1; //开始绝缘监测
	}
	//自启动使			
	fnTurnToStandbyMode();				
	fnModeSwitchRecord(8);
}

//启动状态 处理
void BMS_ModeStandby(void)
{
	static u8 PowerOnCalSocFlg = 1;
	
	if(g_BmsCtrlCtx.BmsStandbyDly)//5s延时
	{
		g_BmsCtrlCtx.BmsStandbyDly --;
		return;
	}
	
	if(g_Para.basic.InsMonitorEn == 1)
	{
		if(g_Data.Flags.InsFlg != 2)  //绝缘监测未结束
		{ 
			return;
		}else{
			if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.InsPct == 1)
			{
				fnTurnToLockMode(INS_PCT_OFF);
			}
		}
	}
	
	if(g_Para.basic.CanHallEn == 0)
	{
		if(g_Para.basic.CenterLine)
		{
			if((Between(g_Data.Sys.CurrZeroPos, 3072, 1024) == 0)||(Between(g_Data.Sys.CurrZeroNeg, 3072, 1024) == 0))
			{
				fnTurnToLockMode(CURR_ZERO_SAMP_ERR);
				return;
			}
		}else{
			if((Between(g_Data.Sys.CurrZeroPos, 3072, 1024) == 0))
			{
				fnTurnToLockMode(CURR_ZERO_SAMP_ERR);
				return;
			}
		}
	}
	// 功能二代GRES 在负边添加了一个接触器 ，闭合接触器条件是 设备是GRES-II 并且（不是能绝缘监测 或者 绝缘检测完成 ）
	if((g_Para.basic.Current_Device ==  1 ) &&((g_Data.Flags.InsFlg == 2) ||(g_Para.basic.InsMonitorEn == 0) )){ 
			DIS_RELAY_NEG(ON);
			
	}
	
	
	
	
	//通信异常转放电等待/锁定(第一次上电通信异常转锁定，需断电重启)
	if(g_Data.Sys.PackCommErrAlm)
	{
		if(g_BmsCtrlCtx.StandbyModeFirstFlag)
		{
			g_BmsCtrlCtx.StandbyModeFirstFlag = 0;
			g_Data.Sys.glExiAlmList |= (uint64_t)1 << BSU_COMM_FAIL;
			fnTurnToLockMode(COMM_ERR_OFF);
			fnModeSwitchRecord(10);
		}else
		{
			fnTurnToWaitDisMode(END_COMM_ERR);
			fnModeSwitchRecord(11);
		}
		return;	
	}	

	
	//开机后，通过OCV，计算SOC值，
	if(PowerOnCalSocFlg)
	{
		PowerOnCalSocFlg = 0;
		fnPowerOnCalSOC();
	}
	
	
	switch(g_BmsCtrlCtx.StandbyStep)
	{
		case ADJ_CHG_VOLT:

			g_BmsCtrlCtx.StandbyStep = CHECK_CHG_VOLT;					
			break;
		case CHECK_CHG_VOLT:
		
			//外电压大于内电压
			//双边
			if(g_Para.basic.CenterLine)
			{
				if((g_Data.Sys.VoltPos > g_Data.Sys.CoreVoltPos) 
				&& (g_Data.Sys.VoltNeg > g_Data.Sys.CoreVoltNeg))
				{
					//合放电接触器
					GPIO_DisRlyOn();
					g_BmsCtrlCtx.StandbyStep = CONNECT_CHG_CONTACT;						
					fnModeSwitchRecord(12);
				}else
				{
					//开充电
					GPIO_ChgRlyOn();
					g_BmsCtrlCtx.StandbyStep = CONNECT_PRE_CONTACT;
					PreDisToDisDly = 0;
					fnModeSwitchRecord(13);						
				}
			}else{//单边
				if(g_Data.Sys.VoltPos > g_Data.Sys.CoreVoltPos)
				{
					//合放电接触器
					GPIO_DisRlyOn();
					g_BmsCtrlCtx.StandbyStep = CONNECT_CHG_CONTACT;						
					fnModeSwitchRecord(12);
				}else
				{
					//开充电
					GPIO_ChgRlyOn();
					g_BmsCtrlCtx.StandbyStep = CONNECT_PRE_CONTACT;
					PreDisToDisDly = 0;
					fnModeSwitchRecord(13);						
				}
			}
			break;
		case CONNECT_CHG_CONTACT:
			
			//合充电接触器
			GPIO_ChgRlyOn();
			fnTurnToAloneMode();
			fnModeSwitchRecord(14);
			break;
		case CONNECT_PRE_CONTACT:
			GPIO_PreDisRlyOn();	
			PreDisToDisDly ++;
			if(PreDisToDisDly >= POWERON_DLY_TIME_5S)
			{
				//内外压差 <= 20V再转静置
				//双边
				if(g_Para.basic.CenterLine)
				{
						if((g_Data.Sys.VoltPos > CHG_LOSS_VOLT) 
						&& (g_Data.Sys.VoltNeg > CHG_LOSS_VOLT))
						{
							g_BmsCtrlCtx.StandbyStep = CONNECT_DISC_CONTACT;
							fnModeSwitchRecord(15);	
						}else
						{
							//条件不满足,断开预放电,转锁定
							GPIO_PreDisRlyOff();
							fnTurnToLockMode(PER_DISCHG_ERR_OFF);
							fnModeSwitchRecord(16);
						}
				}else{//单边
						if(g_Data.Sys.VoltPos > CHG_LOSS_VOLT)
						{
							g_BmsCtrlCtx.StandbyStep = CONNECT_DISC_CONTACT;
							fnModeSwitchRecord(15);	
						}else
						{
							//条件不满足,断开预放电,转锁定
							GPIO_PreDisRlyOff();
							fnTurnToLockMode(PER_DISCHG_ERR_OFF);
							fnModeSwitchRecord(16);
						}
				}
			}

			break;	
		case CONNECT_DISC_CONTACT:
			GPIO_DisRlyOn(); 
			GPIO_PreDisRlyOff();
			fnTurnToAloneMode();					
			fnModeSwitchRecord(17);
			break;					
	}
}

// 根据电流值确定所需持续时间（单位：毫秒）
u16 getRequiredDuration(u16 current) {
    if (current > 20) return POWERON_DLY_TIME_1S;   // >2.0A 需持续1秒
    if (current > 10) return POWERON_DLY_TIME_2S;   // >1.0A 需持续2秒
    if (current > 5) return POWERON_DLY_TIME_5S;    // >0.5A 需持续5秒
    return POWERON_DLY_TIME_10S;                    // >0.2A 需持续10秒
}

//静置状态 处理
void BMS_ModeAlone(void)
{
	u8 AloneToWaitChgFlg = 0;
	u16 UV_P_DlyTim = 0;
		
	//通信异常转放电等待/锁定
	if(g_Data.Sys.PackCommErrAlm)
	{
		fnTurnToWaitDisMode(END_COMM_ERR);
		fnModeSwitchRecord(18);
		return;	
	}	
	
	//单体过压保护/总过压保护
    //双边
	  if(g_Para.basic.CenterLine)
		{
			if(  (  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
					&&(0 == g_Data.Flags.ChgRlyCtrlNeg) )
				 ||(  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG)
					&&(0 == g_Data.Flags.ChgRlyCtrlPos) )
				 ||(  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
					&&(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG) )
				)
			{   //pos 单体禁充或总电压充电停止条件 且 负边继电器已断开；
					//neg 单体禁充或总电压充电停止条件 且 正边继电器已断开；
				//pos 或者 neg都达到 充电停止条件
				if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P) || (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG))
				{
					fnTurnToWaitDisMode(END_CELL_VOLT);
					fnModeSwitchRecord(30);
					return;
				}else// if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)||(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG))
				{
					fnTurnToWaitDisMode(END_BATT_VOLT);
					fnModeSwitchRecord(30);
					return;
				}
			} else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
			{
				GPIO_PosChgRlyOff();//正边单体过压保护/总正边电压保护，断开 pos relay
			} else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG)
			{
				GPIO_NegChgRlyOff();//负边单体过压保护/总负边电压保护，断开 neg relay
			}
		}else{//单边
			if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P)
			{
				fnTurnToWaitDisMode(END_CELL_VOLT);
				fnModeSwitchRecord(19);
				return;
			}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
			{
				fnTurnToWaitDisMode(END_BATT_VOLT);
				fnModeSwitchRecord(19);
				return;
			}
		}	
	
	//单体最高电压大于3.55V
	if(g_Data.Sys.CellMax > CELL_MAX_OVER_VOLT_TO_LEAVE)
	{
		if(g_BmsCtrlCtx.AloneToWaitDisDly_CellMaxVO < POWERON_DLY_TIME_5S)
		{
			g_BmsCtrlCtx.AloneToWaitDisDly_CellMaxVO ++;				
		}else
		{
			fnTurnToWaitDisMode(END_CELL_VOLT);
			fnModeSwitchRecord(20);
		}
	}else
	{
		g_BmsCtrlCtx.AloneToWaitDisDly_CellMaxVO = 0;
	}
	
	//单体欠压保护/总欠压保护
	if((g_Data.Sys.CellMin < 2400)&& (!g_Data.Sys.PackCommErrAlm))
	{
		AloneToWaitChgFlg = END_CELL_VOLT;
		UV_P_DlyTim = POWERON_DLY_TIME_5M;
	}else if((g_Data.Sys.CellAvgVolt < 2500)&& (!g_Data.Sys.PackCommErrAlm))
	{
		AloneToWaitChgFlg = END_BATT_VOLT;
		UV_P_DlyTim = POWERON_DLY_TIME_5M;
	}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P)
	{
		AloneToWaitChgFlg = END_CELL_VOLT;
		UV_P_DlyTim = POWERON_DLY_TIME_10M;
		
	}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P)
	{
		AloneToWaitChgFlg = END_BATT_VOLT;
		UV_P_DlyTim = POWERON_DLY_TIME_10M;
	}else {
		AloneToWaitChgFlg = 0;
		UV_P_DlyTim = 0;
	}

	if(AloneToWaitChgFlg)
	{
	    if(g_Para.basic.CenterLine)    //双边
		{
			if(g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP < POWERON_DLY_TIME_5M)
			{
				g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP ++;
			}else
			{
				fnTurnToWaitChgMode(AloneToWaitChgFlg);
				fnModeSwitchRecord(21);
			}
		}else{//单边
			if(g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP < UV_P_DlyTim)
			{
				g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP ++;
			}else
			{
				fnTurnToWaitChgMode(AloneToWaitChgFlg);
				fnModeSwitchRecord(21);
			}
		}
	}else{
		g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP = 0;
	}

//	//均充时间到
//	if(g_BmsCtrlCtx.AloneToWaitDisDly_EquChgTime < BATT_EQU_CHG_TIME)
//	{
//		g_BmsCtrlCtx.AloneToWaitDisDly_EquChgTime ++;
//	}else
//	{
//		//均充时间到
//		fnTurnToWaitDisMode();
//		fnModeSwitchRecord(22);
//		return;
//	}

	//充电过温/充电低温
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP)
	{
		fnTurnToWaitDisMode(END_OT);
		fnModeSwitchRecord(23);
	} else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP)
	{
		fnTurnToWaitDisMode(END_UT);
		fnModeSwitchRecord(23);
	} 
	
	//放电电流大于
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg) > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.AloneToDisDly_DisCurr < getRequiredDuration(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg)))
			{
				g_BmsCtrlCtx.AloneToDisDly_DisCurr ++;
			}else
			{	
				if(  (g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
				   &&(g_Data.Sys.DisChgCurrNeg > m_CurrHighTH)
				)
				{
					fnTurnToDisChgMode(START_FROM_ALONE);//正负继电器都吸合
					fnModeSwitchRecord(24);	
					return;
				} else if(g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
				{
					fnTurnToDisChgMode(START_FROM_ALONE_POS);//正继电器都吸合
					fnModeSwitchRecord(24);	
					return;
				} else 
				{
					fnTurnToDisChgMode(START_FROM_ALONE_NEG);//负继电器都吸合
					fnModeSwitchRecord(24);	
					return;
				}
			}				
		}else
		{
			g_BmsCtrlCtx.AloneToDisDly_DisCurr = 0;
		}
	}else{//单边
	  if(g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.AloneToDisDly_DisCurr < getRequiredDuration(g_Data.Sys.DisChgCurrPos))
			{
				g_BmsCtrlCtx.AloneToDisDly_DisCurr ++;
			}else{
				fnTurnToDisChgMode(START_FROM_ALONE);
				fnModeSwitchRecord(24);
				return;
			}
		}else
		{
			g_BmsCtrlCtx.AloneToDisDly_DisCurr = 0;
		}
	}
	
	//充电电流大于
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.AloneToChgDly_ChgCurr < getRequiredDuration(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg)))
			{
				g_BmsCtrlCtx.AloneToChgDly_ChgCurr ++;
			}else
			{	
				fnTurnToChargeMode(START_FROM_ALONE);	
				fnModeSwitchRecord(25);
				return;
			}
		}else 
		{
			g_BmsCtrlCtx.AloneToChgDly_ChgCurr = 0;
		}
	}else{//单边
		if(g_Data.Sys.ChgCurrPos > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.AloneToChgDly_ChgCurr < getRequiredDuration(g_Data.Sys.ChgCurrPos))
			{
				g_BmsCtrlCtx.AloneToChgDly_ChgCurr ++;
			}else
			{	
				fnTurnToChargeMode(START_FROM_ALONE);	
				fnModeSwitchRecord(25);
				return;
			}
		}else 
		{
			g_BmsCtrlCtx.AloneToChgDly_ChgCurr = 0;
		}
	}
	
	#ifdef BMS_SOC_LOW_TO_WAITCHG_EN	//静置时，SOC低进充电等待 使能
	//静置，SOC< %，5分钟内没有充电，进入充电等待。
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm)
	{
		if(g_BmsCtrlCtx.Alone2WaitChgDly_SocLow <  POWERON_DLY_TIME_5M)	{
			g_BmsCtrlCtx.Alone2WaitChgDly_SocLow++;
		}else{
			fnTurnToWaitChgMode(END_SOC_LOW);
			fnModeSwitchRecord(21);
			return;	
		}
	}else {
		g_BmsCtrlCtx.Alone2WaitChgDly_SocLow = 0;
	}
	#endif
	if(g_BmsCtrlCtx.setBmsTurnOffOutput == 1)
	{
		g_BmsCtrlCtx.setBmsTurnOffOutput = 0;
		fnTurnToWaitChgMode(END_REMOTE_FORCE_OFF);
		fnModeSwitchRecord(81);
	}
}

//充电状态 处理
void BMS_ModeCharge(void)
{
	//充电通信异常转放电等待
	if(g_Data.Sys.PackCommErrAlm)
	{
		g_BmsCtrlCtx.ChgToWaitDisDly_CommErr++;
		if(g_BmsCtrlCtx.ChgToWaitDisDly_CommErr >= POWERON_DLY_TIME_5S)
		{
			g_BmsCtrlCtx.ChgToWaitDisDly_CommErr = 0;
			fnTurnToWaitDisMode(END_COMM_ERR);
			fnModeSwitchRecord(26);
			return;	
		}
	}
	
	//充电过温保护
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempP)
	{
		g_BmsCtrlCtx.ChgTempPFlag	= 1;//充电过温、欠温标志
		fnTurnToWaitDisMode(END_OT);
		fnModeSwitchRecord(29);
		return;		
	}
	
	//充电低温保护
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempP)
	{
		g_BmsCtrlCtx.ChgTempPFlag	= 1;//充电过温、欠温标志
		fnTurnToWaitDisMode(END_UT);
		fnModeSwitchRecord(52);
		return;		
	}
	
	//单体过压保护
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(  (  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
			  &&(0 == g_Data.Flags.ChgRlyCtrlNeg) )
		   ||(  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG)
			  &&(0 == g_Data.Flags.ChgRlyCtrlPos) )
		   ||(  (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
			  &&(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG) )
		  )
		{   //pos 单体禁充或总电压充电停止条件 且 负边继电器已断开；
		    //neg 单体禁充或总电压充电停止条件 且 正边继电器已断开；
			//pos 或者 neg都达到 充电停止条件
			if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P) || (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG))
			{
				fnTurnToWaitDisMode(END_CELL_VOLT);
				fnModeSwitchRecord(30);
				return;
			}else
			{
				fnTurnToWaitDisMode(END_BATT_VOLT);
				fnModeSwitchRecord(30);
				return;
			}
		} else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
		{
			GPIO_PosChgRlyOff();//正边单体过压保护/总正边电压保护，断开 pos relay
		} else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P_NEG || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P_NEG)
		{
			GPIO_NegChgRlyOff();//负边单体过压保护/总负边电压保护，断开 neg relay
		}
	}else{//单边
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P)
		{
			fnTurnToWaitDisMode(END_CELL_VOLT);
			fnModeSwitchRecord(30);
			return;
		}
		
		//总过压保护
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P)
		{
			fnTurnToWaitDisMode(END_BATT_VOLT);
			fnModeSwitchRecord(51);
			return;
		}
	}
	
	//过流保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2 
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3)
	{
		//双边
	  if(g_Para.basic.CenterLine)
		{
			fnTurnToWaitDisMode(END_OC);
			//充电过流标志位,防止充电过流计数存在时,因其他原因进入放电等待后走1min退出放电等待路径
			g_BmsCtrlCtx.ChgCurrOverPFlag = 1;	
			fnModeSwitchRecord(31);
		}else{//单边
			//因为电池会控制PCS的放电电流,如果放电电流过大,认为PCS出现异常,脱扣
			//延时2S,保证并机状态上传
			if(g_BmsCtrlCtx.ChgToWaitDisDly_CurrOverP <= POWERON_DLY_TIME_2S)
			{
				g_BmsCtrlCtx.ChgToWaitDisDly_CurrOverP ++;
			}else
			{			
				fnTurnToWaitDisMode(END_OC);
				//充电过流标志位,防止充电过流计数存在时,因其他原因进入放电等待后走1min退出放电等待路径
				g_BmsCtrlCtx.ChgCurrOverPFlag = 1;	
				fnModeSwitchRecord(31);
			}
		}
		return;	
	}else
	{
		g_BmsCtrlCtx.ChgToWaitDisDly_CurrOverP = 0;
	}

	
	//充电电流小于xxxxC转静置
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) < m_CurrLowTH)
		{
			if(g_BmsCtrlCtx.ChgToAloneDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.ChgToAloneDly_Curr ++;
			}else
			{
				fnTurnToAloneMode();					
				fnModeSwitchRecord(32);
				
				g_Data.Sys.BmsChgEndReason = END_CURR_ZERO;//充电结束原因
				fnWarnRecStore(CHARGE_STOP, g_Data.Sys.BmsChgEndReason);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_START);
			}
		}else
		{
			g_BmsCtrlCtx.ChgToAloneDly_Curr = 0;
		}
	}else{//单边
		if(g_Data.Sys.ChgCurrPos < m_CurrLowTH)
		{
			if(g_BmsCtrlCtx.ChgToAloneDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.ChgToAloneDly_Curr ++;
			}else
			{
				fnTurnToAloneMode();					
				fnModeSwitchRecord(32);
				
				g_Data.Sys.BmsChgEndReason = END_CURR_ZERO;//充电结束原因
				fnWarnRecStore(CHARGE_STOP, g_Data.Sys.BmsChgEndReason);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_START);
			}
		}else
		{
			g_BmsCtrlCtx.ChgToAloneDly_Curr = 0;
		}
	}
}

//放电状态 处理
void BMS_ModeDischarge(void)
{
	u8 DisChgRate = 0;	
	u16 CellMinDlyMax = POWERON_DLY_TIME_3S;
	
	if(g_Para.basic.CenterLine)
	{
		if((g_Data.Sys.DisChgCurrPos <= 20)&&(g_Data.Sys.DisChgCurrNeg <= 20))
		{
			CellMinDlyMax = POWERON_DLY_TIME_5M;
		}
	}else
	{
		if(g_Data.Sys.DisChgCurrPos <= 20)
		{
			CellMinDlyMax = POWERON_DLY_TIME_5M;
		}
	}
	//最低电压
	if(((g_Data.Sys.CellMin < 2500)||(g_Data.Sys.CellAvgVolt < 2700)) 
	&& (!g_Data.Sys.PackCommErrAlm))
	{
		if(g_BmsCtrlCtx.DisToWaitChg_CellMinDly < CellMinDlyMax)
		{
			g_BmsCtrlCtx.DisToWaitChg_CellMinDly ++;
		}else
		{
			if(g_Data.Sys.CellMin < 2500)
			{
				fnTurnToWaitChgMode(END_CELL_VOLT);	
			}else if(g_Data.Sys.CellAvgVolt < 2700)
			{
				fnTurnToWaitChgMode(END_BATT_VOLT);	
			}
			fnModeSwitchRecord(33);
			return;
		}
	}else
	{
		g_BmsCtrlCtx.DisToWaitChg_CellMinDly = 0;
	}
	
	//单体欠压保护/总欠压保护
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P
	|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P)
	{
		if(g_BmsCtrlCtx.DisToWaitChg_CellAvgDly < CellMinDlyMax)
		{
			g_BmsCtrlCtx.DisToWaitChg_CellAvgDly ++;
		}else
		{
			if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P) {
				fnTurnToWaitChgMode(END_CELL_VOLT);
			}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P) {
				fnTurnToWaitChgMode(END_BATT_VOLT);
			}
			fnModeSwitchRecord(34);
			return;
		}
	}else
	{
		g_BmsCtrlCtx.DisToWaitChg_CellAvgDly = 0;
	}
	
	//放电过流保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
	{
    //双边
	  if(g_Para.basic.CenterLine)
		{
			g_BmsCtrlCtx.DishgCurrOverPFlag = 1;	//放电过流标志位
			fnTurnToWaitChgMode(END_OC);
			fnModeSwitchRecord(35);
		}else{//单边
			if(g_BmsCtrlCtx.DisToWaitChg_DisCurrOverDly < POWERON_DLY_TIME_2S)
			{
				g_BmsCtrlCtx.DisToWaitChg_DisCurrOverDly ++;
			}else
			{
				g_BmsCtrlCtx.DishgCurrOverPFlag = 1;	//放电过流标志位
				fnTurnToWaitChgMode(END_OC);
				fnModeSwitchRecord(35);
			}
		}
		return;
	}else
	{
		g_BmsCtrlCtx.DisToWaitChg_DisCurrOverDly = 0;
	}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		//正 充放电继电器没有吸合
		if( (0==g_Data.Flags.DischgRlyCtrlPos)
		  ||(0==g_Data.Flags.ChgRlyCtrlPos)) 
		{
			if(g_Data.Sys.DisChgCurrPos > m_CurrHighTH) {
				GPIO_ChgRlyOn();
				GPIO_DisRlyOn();
			}
		}
		//负 充放电继电器没有吸合
		if( (0==g_Data.Flags.DischgRlyCtrlNeg)
		  ||(0==g_Data.Flags.ChgRlyCtrlNeg)) 
		{
			if(g_Data.Sys.DisChgCurrNeg > m_CurrHighTH) {
				GPIO_ChgRlyOn();
				GPIO_DisRlyOn();
			}
		}
	}
	
	//电流小转静置
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(  (g_Data.Sys.DisChgCurrPos < m_CurrLowTH)
			 &&(g_Data.Sys.DisChgCurrNeg < m_CurrLowTH)
		)
		{
			if(g_BmsCtrlCtx.DisChgToAloneDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.DisChgToAloneDly_Curr ++;
			}else
			{
				fnTurnToAloneMode();
				fnModeSwitchRecord(36);
					
				g_Data.Sys.BmsDisEndReason = END_CURR_ZERO;//放电结束原因
				fnWarnRecStore(DISCHG_STOP, g_Data.Sys.BmsDisEndReason);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHG_START);
			}
		}else 
		{
			g_BmsCtrlCtx.DisChgToAloneDly_Curr = 0;
		}
	}else{//单边
		if(g_Data.Sys.DisChgCurrPos < m_CurrLowTH)
		{
			if(g_BmsCtrlCtx.DisChgToAloneDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.DisChgToAloneDly_Curr ++;
			}else
			{
				fnTurnToAloneMode();
				fnModeSwitchRecord(36);
					
				g_Data.Sys.BmsDisEndReason = END_CURR_ZERO;//放电结束原因
				fnWarnRecStore(DISCHG_STOP, g_Data.Sys.BmsDisEndReason);
				g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHG_START);
			}
		}else 
		{
			g_BmsCtrlCtx.DisChgToAloneDly_Curr = 0;
		}
	}
	if(g_BmsCtrlCtx.setBmsTurnOffOutput == 1)
	{
		g_BmsCtrlCtx.setBmsTurnOffOutput = 0;
		fnTurnToWaitChgMode(END_REMOTE_FORCE_OFF);
		fnModeSwitchRecord(82);
	}
	
	DisChgRate = g_Data.Sys.DisChgCurrPos / g_Para.basic.BAT_AH;
	if(g_Para.basic.PackVoltDiffCheckEn)
	{
		if((DisChgRate >= 3)&&(g_Data.Sys.CellAvgVolt <= 3150))
		{
			g_BmsCtrlCtx.DisToLockDly_PackUnbal++;
			if(g_BmsCtrlCtx.DisToLockDly_PackUnbal >= POWERON_DLY_TIME_5S)
			{
				g_BmsCtrlCtx.DisToLockDly_PackUnbal = 0;
				if(g_Data.Sys.PackMaxVolt - g_Data.Sys.PackMinVolt > 350)
				{
					fnTurnToLockMode(PACK_UNBAL_OFF);
					g_Para.basic.PackVoltDiffCheckEn = 0;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.PackVoltDiffCheckEn, sizeof(g_Para.basic.PackVoltDiffCheckEn));
				}else{
					g_Para.basic.PackVoltDiffCheckEn = 0;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.PackVoltDiffCheckEn, sizeof(g_Para.basic.PackVoltDiffCheckEn));
				}
			}			
		}
	}
}

//充电等待状态 处理
void BMS_ModeWaitChg(void)
{
	//单体二级欠压锁定自杀
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P
	|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P
	||((g_Data.Sys.CellMin < 2400)&& (!g_Data.Sys.PackCommErrAlm))	
	||((g_Data.Sys.CellAvgVolt < 2500)&& (!g_Data.Sys.PackCommErrAlm)))
	{
		if(g_BmsCtrlCtx.WaitDistoLockDly_CellKill < POWERON_DLY_TIME_5M)
		{
			g_BmsCtrlCtx.WaitDistoLockDly_CellKill ++;
		}else
		{
			if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P)||(g_Data.Sys.CellAvgVolt < 2500))
			{
				fnTurnToLockMode(BATT_VOLT_UNDER_OFF);
			}else if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)||(g_Data.Sys.CellMin < 2400))
			{
				fnTurnToLockMode(CELL_VOLT_UNDER_OFF);
			}
			fnModeSwitchRecord(37);
			return;
		}
	}else
	{
		g_BmsCtrlCtx.WaitDistoLockDly_CellKill = 0;
	}
	
	//外侧比内侧电池电压高说明充电器开起来了+单体电压正常转静置
	//双边
	if(g_Para.basic.CenterLine)
	{
		if((g_Data.Sys.VoltPos > g_Data.Sys.CoreVoltPos) 
		&& (g_Data.Sys.VoltNeg > g_Data.Sys.CoreVoltNeg))
		{
			if(!g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
			{
				if(g_BmsCtrlCtx.WaitChgToAloneDly_CVNormal < POWERON_DLY_TIME_1M)
				{
					g_BmsCtrlCtx.WaitChgToAloneDly_CVNormal ++;
				}else
				{
					fnTurnToAloneMode();	
					fnModeSwitchRecord(38);
					return;
				}
			}
		}
	}else{//单边
		if(g_Data.Sys.VoltPos > g_Data.Sys.CoreVoltPos)
		{
			if(!g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
			{
				if(g_BmsCtrlCtx.WaitChgToAloneDly_CVNormal < POWERON_DLY_TIME_1M)
				{
					g_BmsCtrlCtx.WaitChgToAloneDly_CVNormal ++;
				}else
				{
					fnTurnToAloneMode();	
					fnModeSwitchRecord(38);
					return;
				}
			}
		}
	}
	
	//如果是 放电过流 转 充电等待，那么1分钟恢复静置
	if((g_BmsCtrlCtx.WaitChgToAloneDly_CurrP < POWERON_DLY_TIME_1M) && (g_BmsCtrlCtx.DishgCurrOverPFlag == 1))
	{
		g_BmsCtrlCtx.WaitChgToAloneDly_CurrP ++;				
	}
	
	//如果是 放电过流 转 充电等待，那么1分钟恢复静置
	if( (g_BmsCtrlCtx.WaitChgToAloneDly_CurrP >= POWERON_DLY_TIME_1M)
//	   || (g_BmsCtrlCtx.WaitDisToAloneDly_TempP >= POWERON_DLY_TIME_5M)
	  )
	{
		g_BmsCtrlCtx.DishgCurrOverPFlag = 0;
		
		//没有异常告警
		if( !g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm 
			&& !g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm
			&& !g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis 
			&& !g_Data.Sys.PackCommErrAlm
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2 
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3
		  )
		{
			fnTurnToAloneMode();
			fnModeSwitchRecord(38);
			return;
		}				
	}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.WaitChgToChgDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.WaitChgToChgDly_Curr ++;
			}else
			{
				fnTurnToChargeMode(START_FROM_WAIT_CHG);
				fnModeSwitchRecord(39);
			}	
		}else
		{
			g_BmsCtrlCtx.WaitChgToChgDly_Curr = 0;			
		}
	}else{//单边
		if(g_Data.Sys.ChgCurrPos > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.WaitChgToChgDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.WaitChgToChgDly_Curr ++;
			}else
			{
				fnTurnToChargeMode(START_FROM_WAIT_CHG);
				fnModeSwitchRecord(39);
			}	
		}else
		{
			g_BmsCtrlCtx.WaitChgToChgDly_Curr = 0;			
		}

		if(g_BmsCtrlCtx.setBMSForceOutput)
		{
			g_BmsCtrlCtx.setBMSForceOutput = 0;
			
			fnTurnToStandbyMode();
			fnModeSwitchRecord(59);
		}
	}
	
#ifdef BMS_COMM_HEART_EN	//通讯心跳功能 使能
	//接收到逆变器心跳信号,打开电池输出
	if(g_PN_Data.InvCommOk)
	{
		if(g_BmsCtrlCtx.WaitChgToAloneDly_Comm < POWERON_DLY_TIME_1M) {
			g_BmsCtrlCtx.WaitChgToAloneDly_Comm ++;
		}else {
			fnTurnToAloneMode();	
			fnModeSwitchRecord(40);
			return;
		}
	}else {//没有心跳，且总电压< V, 进入锁定，. 再次有心跳时，，重新启动。
		g_BmsCtrlCtx.WaitChgToAloneDly_Comm = 0;
		
		if(g_Data.Sys.CoreVoltPos < ((long)2875 * g_Data.Sys.CellQty / 100)) {
			if(g_BmsCtrlCtx.WaitChgToLockDly_Comm < POWERON_DLY_TIME_1M) {
				g_BmsCtrlCtx.WaitChgToLockDly_Comm ++;
			}else {
				fnTurnToLockMode(CHG_ABLE_NO_COMM_OFF);
				fnModeSwitchRecord(28);
				return;
			}
		}else {
			g_BmsCtrlCtx.WaitChgToLockDly_Comm = 0;
		}
	}
#endif

}

//放电等待状态 处理
void BMS_ModeWaitDischge(void)
{
	//关机、EPO操作
	if(!g_Data.Flags.ChgRlyCtrlPos)
	{
		//双边
		if(g_Para.basic.CenterLine)
		{
			if(((g_Data.Sys.RelaySta & CHG_CONTACT1_STA)) 
			|| ((g_Data.Sys.RelaySta & CHG_CONTACT2_STA))
			|| (Max2(g_Data.Sys.ChgCurrPos,g_Data.Sys.ChgCurrNeg) > (g_Para.basic.BAT_AH >> 1)))
			{
				if(g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
					g_Data.Sys.BmsTripReason = B_WAIT_DIS_CHG_CONNECT_ERR;
					fnModeSwitchRecord(40);
					return;
				}else
				{
					g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr ++;
				}		
			}else
			{
				g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr = 0;
			}
		}else{//单边
			if(((g_Data.Sys.RelaySta & CHG_CONTACT1_STA)) 
			|| (g_Data.Sys.ChgCurrPos > (g_Para.basic.BAT_AH >> 1)))
			{
				if(g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					fnTurnToLockMode(CHG_CONNECT_ERR_OFF);
					g_Data.Sys.BmsTripReason = B_WAIT_DIS_CHG_CONNECT_ERR;
					fnModeSwitchRecord(40);
					return;
				}else
				{
					g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr ++;
				}		
			}else
			{
				g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr = 0;
			}
		}
	}else
	{
		GPIO_ChgRlyOff();
	}
	
	//放电电流大于xxxC转放电
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.DisChgCurrPos,g_Data.Sys.DisChgCurrNeg) > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.WaitDisToDisDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.WaitDisToDisDly_Curr ++;
			}else
			{
			  if(  (g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
				   &&(g_Data.Sys.DisChgCurrNeg > m_CurrHighTH)
				)
				{
					fnTurnToDisChgMode(START_FROM_WAIT_DISCHG);//正负继电器都吸合
					fnModeSwitchRecord(41);	
					return;
				} else if(g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
				{
					fnTurnToDisChgMode(START_FROM_WAIT_DISCHG_POS);//正继电器都吸合
					fnModeSwitchRecord(41);	
					return;
				} else 
				{
					fnTurnToDisChgMode(START_FROM_WAIT_DISCHG_NEG);//负继电器都吸合
					fnModeSwitchRecord(41);	
					return;
				}

			}
		}else
		{
			g_BmsCtrlCtx.WaitDisToDisDly_Curr = 0;
		}
	}else{//单边
		if(g_Data.Sys.DisChgCurrPos > m_CurrHighTH)
		{
			if(g_BmsCtrlCtx.WaitDisToDisDly_Curr < POWERON_DLY_TIME_1S)
			{
				g_BmsCtrlCtx.WaitDisToDisDly_Curr ++;
			}else{
				fnTurnToDisChgMode(START_FROM_WAIT_DISCHG);//正负继电器都吸合
				fnModeSwitchRecord(41);	
				return;
			 }
		}else
		{
			g_BmsCtrlCtx.WaitDisToDisDly_Curr = 0;
		}
	}
	
	//静置计时
	if(g_BmsCtrlCtx.WaitDis7DayDly < BATT_7DAY_CHG_TIME)
	{
		g_BmsCtrlCtx.WaitDis7DayDly ++;
	}
	
	//如果是充电过流转放电等待，那么1分钟恢复静置
	if((g_BmsCtrlCtx.WaitDisToAloneDly_CurrP < POWERON_DLY_TIME_1M) && (g_BmsCtrlCtx.ChgCurrOverPFlag == 1))
	{
		g_BmsCtrlCtx.WaitDisToAloneDly_CurrP ++;				
	}	
	
	//如果是充电过温、欠温转放电等待，那么5分钟恢复静置
	if((g_BmsCtrlCtx.WaitDisToAloneDly_TempP < POWERON_DLY_TIME_5M) && (g_BmsCtrlCtx.ChgTempPFlag == 1))
	{
		g_BmsCtrlCtx.WaitDisToAloneDly_TempP ++;				
	}
	
	//12小时时间到 且 平均电压小于3.33V 转静置
	//静置时间大于7天
	//如果是充电过流转放电等待，那么1分钟恢复静置重新转充电
	//如果是充电过温、欠温转放电等待，那么5分钟恢复静置
	if(   ((g_Data.Sys.CellAvgVolt < CELL_VOLT_UNDER_TO_EQU) && (g_BmsCtrlCtx.WaitDis7DayDly >= BATT_TIME_12H)) 
	   || (g_BmsCtrlCtx.WaitDis7DayDly >= BATT_7DAY_CHG_TIME)
	   || (g_BmsCtrlCtx.WaitDisToAloneDly_CurrP >= POWERON_DLY_TIME_1M)
	   || (g_BmsCtrlCtx.WaitDisToAloneDly_TempP >= POWERON_DLY_TIME_5M)
	  )
	{
		g_BmsCtrlCtx.ChgCurrOverPFlag = 0;
		g_BmsCtrlCtx.ChgTempPFlag	  = 0;//充电过温、欠温标志
		
		//没有异常告警
		if( !g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm 
			&& !g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm
			&& !g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P 
			&& !g_Data.Sys.PackCommErrAlm
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2 
			&& !g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3
		  )
		{
			fnTurnToAloneMode();
			fnModeSwitchRecord(42);
			return;
		}				
	}

	//单体欠压2级锁定
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P
	|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)
	{
		if(g_BmsCtrlCtx.WaitDisToLockDly_CellUV < POWERON_DLY_TIME_30S)
		{
			g_BmsCtrlCtx.WaitDisToLockDly_CellUV ++;
		}else
		{
			if(!g_Data.Sys.PackCommErrAlm)
			{
				if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P)
				{
					fnTurnToLockMode(BATT_VOLT_UNDER_OFF);
				}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)
				{
					fnTurnToLockMode(CELL_VOLT_UNDER_OFF);
				}
			}else
			{
				fnTurnToLockMode(COMM_ERR_OFF);
			}			
			fnModeSwitchRecord(43);
			return;
		}
	}else
	{
		g_BmsCtrlCtx.WaitDisToLockDly_CellUV = 0;
	}
	
	if(g_Data.Sys.BmsChgEndReason == END_COMM_ERR)
	{
		if(!g_Data.Sys.PackCommErrAlm)
		{
			fnTurnToAloneMode();
		}
	}
}

//锁定状态处理
void BMS_ModeLock(void)
{
	static u32 s_TmOut = 0;
	static u8 s_ManualOffStarted = 0;   //lsy20261114    0：尚未开始；1：已发起万转下电流程

	//放电过温保护脱扣
	//火灾检测脱扣
	//单体高压保护脱扣
	//放电过流保护脱扣
	if((g_Data.Sys.BmsLockReason == FIRE_PCT_OFF)
	|| (g_Data.Sys.BmsLockReason == CELL_HIGH_PROTECT)
//	|| (g_Data.Sys.BmsLockReason == DIS_CURR_OVER_OFF)
//	|| (g_Data.Sys.BmsLockReason == CHG_CURR_OVER_OFF)
	)
	{
		if((!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))&&(g_Para.basic.breakerPointEn))
		{					
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 0;
		}else
		{
			g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;   //断断路器
			if(g_Data.Sys.BmsLockReason == FIRE_PCT_OFF)
			{
				g_Data.Sys.BmsTripReason = B_FIRE_PCT_OFF;
			}else if(g_Data.Sys.BmsLockReason == CELL_HIGH_PROTECT)
			{
				g_Data.Sys.BmsTripReason = B_CELL_HIGH_PROTECT;
			}
			
		}
	}

	//EPO关机时，脱扣。
	if(g_Data.Flags.InRelayEpoStop == 1) 
	{
		g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;   //断断路器
		g_Data.Sys.BmsTripReason = B_EPO;
	}		
	
	//万转关机 :锁存请求后持续处理，初始化和保存各执行一次
	//lsy20261114
if(g_Data.Flags.ManualOffLatched)
{
    if(g_Data.Flags.SystemOff == 0)
    {
        // 首次处理：请求发送 BMU 休眠命令，并记录等待起点
        if(s_ManualOffStarted == 0)
        {
            s_ManualOffStarted = 1;
            g_Data.Flags.PowerDown = 2;   //请求can通信发送BMU休眠
            s_TmOut = Timer_GetMs();
        }

        // 本地发送流程置位，或者等待达到 1300ms
        if((g_Data.Flags.PowerDown == 1) ||   //发送休眠帧函数返回值不是-1(发送失败),就PowerDown =1
           (Timer_GetMsDif(s_TmOut, Timer_GetMs()) >= 1300))
        {
            g_Data.Flags.PowerDown = 0;

            // 保存关机数据
            g_Data.Flags.EnergyDataChg = 1;
            fnDataSave();

            // 标记已执行保存及下电处理
            g_Data.Flags.SystemOff = 1;

            delay_ms(100);
            SYS_POWER(OFF);
            delay_ms(200);
        }
    }
    else
    {
        // 如果 CPU 仍在运行，继续保持电源关闭输出
        SYS_POWER(OFF);
    }
}
	
//	if(g_Data.Flags.ManualOffLatched)
//	{		
//		if(!g_Data.Flags.PowerDown)  
//		{					
//			g_Data.Flags.PowerDown = 2;       //PACK下发休眠
//			s_TmOut = Timer_GetMs();
//		}
//		
//		
//		if((g_Data.Flags.PowerDown == 1)
//		|| (Timer_GetMsDif(s_TmOut, Timer_GetMs()) >= 1300)
//		  )
//		{
//			g_Data.Flags.PowerDown = 0;
//			
//			if(g_Data.Flags.SystemOff == 0) 
//			{
//				g_Data.Flags.EnergyDataChg = 1;
//				fnDataSave();		//data save
//			}
//			g_Data.Flags.SystemOff = 1;//系统下电标志
//			
//			//系统下电
//			delay_ms(100);
//			SYS_POWER(OFF);//AUX_PWR
//			delay_ms(200);
//		}
//	}

	if(!g_Data.Flags.ManualOffLatched){   //lsy20261114
	
	//锁定时欠压关机
	if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)
	&& (g_Data.Sys.BmsLockReason != COMM_ERR_OFF))
	{
		if(g_BmsCtrlCtx.LockModeCellUVPowerOff < POWERON_DLY_TIME_5M)
		{
			g_BmsCtrlCtx.LockModeCellUVPowerOff ++;
		}else
		{
			if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P)
			{
				fnTurnToLockMode(BATT_VOLT_UNDER_OFF);
			}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P)
			{
				fnTurnToLockMode(CELL_VOLT_UNDER_OFF);
			}
			fnModeSwitchRecord(44);
			return;
		}
	}else
	{
		g_BmsCtrlCtx.LockModeCellUVPowerOff = 0;
	}
	
	//欠压锁定关机自杀
	if((g_Data.Sys.BmsLockReason == CELL_VOLT_UNDER_OFF)
	|| (g_Data.Sys.BmsLockReason == BATT_VOLT_UNDER_OFF))
	{		
		if(!g_Data.Flags.PowerDown)
		{
			g_Data.Flags.PowerDown = 2;       //PACK下发休眠
			s_TmOut = Timer_GetMs();
		}
		
		if((g_Data.Flags.PowerDown == 1)
		 ||(Timer_GetMsDif(s_TmOut, Timer_GetMs()) >= 1300)
		  )
		{	
			g_Data.Flags.PowerDown = 0;
			
			if(g_Data.Flags.SystemOff == 0) 
			{
				g_Data.Flags.EnergyDataChg = 1;
				fnDataSave();		//data save
			}
			g_Data.Flags.SystemOff = 1;//系统下电标志
			
			//系统下电
			delay_ms(100);
			SYS_POWER(OFF);//AUX_PWR
			delay_ms(200);
		}
	}
	
	//手动开机			
	if((g_Data.Sys.RelaySta & BMS_MANUAL_SWITCH_ON) || (g_Data.Flags.ManualStartFlag == 1))	//手动操作
	{	
		if(g_Data.Sys.BmsLockReason != COMM_ERR_OFF)
		{
			fnTurnToStandbyMode();	   //启动模式
			fnModeSwitchRecord(45);
			return;
		}			

	}

	//远程模式关机后,需要远程模式开机
	if(g_Data.Sys.BmsLockReason == REMOTE_OFF)
	{
		if(g_Data.Flags.RemoteSysOn == 1)//远程开机(485)
		{
			g_Data.Flags.RemoteSysOn = 0;
			fnTurnToStandbyMode();	   //启动模式
			fnModeSwitchRecord(65);
			return;
		}
	}
	
	//远程复位
	if(g_Data.Sys.BmsLockReason == RESET_OFF)
	{
		if(g_Data.Flags.SystemOff == 0) 
		{
			g_Data.Flags.EnergyDataChg = 1;
			fnDataSave();		//data save
		}
		g_Data.Flags.SystemOff = 1;//系统下电标志
		
		delay_ms(1000);
		__set_FAULTMASK(1);
		NVIC_SystemReset();
		while(1);
	}
	
	//可恢复开机			
	if((g_Data.Sys.BmsLockReason == DISC_TEMP_OVER_OFF)
	|| (g_Data.Sys.BmsLockReason == DISC_TEMP_UNDER_OFF)
	|| (g_Data.Sys.BmsLockReason == COMM_ERR_OFF)
	|| (g_Data.Sys.BmsLockReason == CAN_HALL_COMM_ERR_OFF)
	|| (g_Data.Sys.BmsLockReason == POWCONN_TEMP_OVER_PROTECT))
	{
		if((!g_Data.Sys.PackCommErrAlm)
		&& (!g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallCommFault)
		&& (!g_Data.Sys.BattAlarmSta.OtherSta.Bit.CallHallDataInvalid)		
		&& (!g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_P) 
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm) 
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm) 
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm)
		&& (!g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_P) 
		&& (!g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)
		&& (!g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverP))
		{
			//外侧比内测电池电压高时才会恢复,否则UPS可能会损坏			
			//双边
			if(g_Para.basic.CenterLine)
			{
				if((g_Data.Sys.VoltPos > g_Data.Sys.CoreVoltPos) 
				&& (g_Data.Sys.VoltNeg > g_Data.Sys.CoreVoltNeg))
				{
					if(g_BmsCtrlCtx.LockToStandbyDly_SelfReset < POWERON_DLY_TIME_1M)
					{
						g_BmsCtrlCtx.LockToStandbyDly_SelfReset ++;
					}else
					{
						fnTurnToStandbyMode();
						fnModeSwitchRecord(46);
						return;						
					}
				}
			}else{//单边
				if(g_BmsCtrlCtx.LockToStandbyDly_SelfReset < POWERON_DLY_TIME_1M)
				{
					g_BmsCtrlCtx.LockToStandbyDly_SelfReset ++;
				}else
				{
					fnTurnToStandbyMode();
					fnModeSwitchRecord(46);
					return;						
				}
			}
		}	
	}
	if(g_Data.Sys.BmsLockReason == CELL_NUM_SET_ERR_OFF)
	{
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.CellNumErr == 0)
		{
			fnTurnToStandbyMode();
		}
	}
	
}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.BAT_AH >> 1))   //0.05C
		{
			if(!g_Data.Flags.DischgRlyCtrlPos)  //有断放电接触器的动作
			{
				if(g_BmsCtrlCtx.LockModeDisRlyErrDly > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					g_Data.Sys.BmsTripReason = B_LOCK_DISC_CONNECT_ERR;
				}else
				{
					g_BmsCtrlCtx.LockModeDisRlyErrDly ++;
				}
			}else
			{
				GPIO_DisRlyOff();
				g_BmsCtrlCtx.LockModeDisRlyErrDly = 0;
			}
		}
	}else{//单边
		if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.BAT_AH >> 1))   //0.05C
		{
			if(!g_Data.Flags.DischgRlyCtrlPos)  //有断放电接触器的动作
			{
				if(g_BmsCtrlCtx.LockModeDisRlyErrDly > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					g_Data.Sys.BmsTripReason = B_LOCK_DISC_CONNECT_ERR;
				}else
				{
					g_BmsCtrlCtx.LockModeDisRlyErrDly ++;
				}
			}else
			{
				GPIO_DisRlyOff();
				g_BmsCtrlCtx.LockModeDisRlyErrDly = 0;
			}
		}
	}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) > (g_Para.basic.BAT_AH >> 1))
		{
			if(!g_Data.Flags.ChgRlyCtrlPos)  //有断充电接触器的动作
			{
				if(g_BmsCtrlCtx.LockModeChgRlyErrDly > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					g_Data.Sys.BmsTripReason = B_LOCK_CHG_CONNECT_ERR;
				}else
				{
					g_BmsCtrlCtx.LockModeChgRlyErrDly ++;
				}		
			}else
			{
				GPIO_ChgRlyOff();
				g_BmsCtrlCtx.LockModeChgRlyErrDly = 0;
			}
		}
	}else{//单边
		if(g_Data.Sys.ChgCurrPos > (g_Para.basic.BAT_AH >> 1))
		{
			if(!g_Data.Flags.ChgRlyCtrlPos)  //有断充电接触器的动作
			{
				if(g_BmsCtrlCtx.LockModeChgRlyErrDly > POWERON_DLY_TIME_10S)
				{
					g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip = 1;
					g_Data.Sys.BmsTripReason = B_LOCK_CHG_CONNECT_ERR;
				}else
				{
					g_BmsCtrlCtx.LockModeChgRlyErrDly ++;
				}		
			}else
			{
				GPIO_ChgRlyOff();
				g_BmsCtrlCtx.LockModeChgRlyErrDly = 0;
			}
		}
	}
	
	//放电电流小了再断充电接触器
	//双边
	if(g_Para.basic.CenterLine)
	{
		if(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg) < (g_Para.basic.BAT_AH >> 2)) 
		{
			GPIO_ChgRlyOff();
		}
		
		//充电电流小了再断放电接触器
		if(Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) < (g_Para.basic.BAT_AH >> 2))
		{
			GPIO_DisRlyOff();
		}
	}else{//单边
		if(g_Data.Sys.DisChgCurrPos < (g_Para.basic.BAT_AH >> 2)) 
		{
			GPIO_ChgRlyOff();
		}
		
		//充电电流小了再断放电接触器
		if(g_Data.Sys.ChgCurrPos < (g_Para.basic.BAT_AH >> 2))
		{
			GPIO_DisRlyOff();
		}
	}
		
#ifdef BMS_COMM_HEART_EN	//通讯心跳功能 使能
	//没有心跳，且总电压< V, 进入锁定，. 再次有心跳时，重新启动。
	//但现在加入了“万转关机必须完成”的要求，就需要处理这样的场景：
	//1. 系统原本因为没有通信心跳而处于锁定。
	//2. 此时你右转万转，关机请求被锁存。
	//3. 第一处代码发现“当前已经锁定”，所以不会重新改写原来的锁定原因。
	//4. 等待下电期间，通信心跳恢复。
	//5. 如果仍按原条件执行，就可能走进通信恢复后的启动逻辑，打断关机。
	if((!g_Data.Flags.ManualOffLatched) && g_Data.Sys.BmsLockReason == CHG_ABLE_NO_COMM_OFF)   //lsy20261114
	{	
		if(g_PN_Data.InvCommOk) {
			if(g_BmsCtrlCtx.LockToChgDly_Comm < POWERON_DLY_TIME_30S) {
				g_BmsCtrlCtx.LockToChgDly_Comm ++;
			}else {
				fnTurnToStandbyMode();
				fnModeSwitchRecord(49);	
				return;
			}
		}else {
			g_BmsCtrlCtx.LockToChgDly_Comm = 0;
		}
	}
#endif
	
}

//更新开关机、工作状态
void BMS_updateWorkSta(void)
{
	//显示处理
	switch(g_Data.Sys.gbBattSta)
	{
		case POWERON_MODE:
		case STANDBY_MODE:
			g_Data.Sys.DisAndChgSta = 7;
			g_Data.Sys.WorkSta = 2; 	    //关闭
			break;
		case LOCK_MODE:
			g_Data.Sys.DisAndChgSta = 4;	//锁定
			g_Data.Sys.WorkSta = 2; 	    //关闭
			break;
		case ALONE_MODE:
			g_Data.Sys.DisAndChgSta = 1;	//静置
			g_Data.Sys.WorkSta = 1;			//开启
			break;
		case WAIT_CHG_MODE:
			g_Data.Sys.DisAndChgSta = 5;	//
			g_Data.Sys.WorkSta = 1;			//开启
			break;
		case WAIT_DIS_MODE:
			g_Data.Sys.DisAndChgSta = 6;	//
			g_Data.Sys.WorkSta = 1;			//开启
			break;		
		case CHARGE_MODE:
			g_Data.Sys.DisAndChgSta = 2;	//充电
			g_Data.Sys.WorkSta = 1;			//开启
			break;
		case DISCHG_MODE:
			g_Data.Sys.DisAndChgSta = 3;	//放电
			g_Data.Sys.WorkSta = 1;			//开启
			break;
		case TEST_MODE:
			g_Data.Sys.DisAndChgSta = 8;	//放电
			g_Data.Sys.WorkSta = 1;			//开启
			break;
	}
}



void fnTurnToPowerOnMode(void)
{
	g_Data.Sys.gbBattSta = POWERON_MODE;
	g_BmsCtrlCtx.PowerOnToShutDly = 0;
	g_BmsCtrlCtx.BmsPowerOnDly = POWERON_DLY_TIME_500mS;
}

void fnTurnToStandbyMode(void)
{
	g_Data.Sys.gbBattSta = STANDBY_MODE;
	g_BmsCtrlCtx.BmsStandbyDly = POWERON_DLY_TIME_5S;
	g_BmsCtrlCtx.StandbyStep = ADJ_CHG_VOLT;
	
	g_Data.Sys.BattCheckSta.OtherSta.Bit.WorkOnOff = 1;      //开机
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
	g_BmsCtrlCtx.OnceVerErr = 0; //上电检验BMU版本标志
}

//进入静置模式
void fnTurnToAloneMode(void)
{
	g_Data.Sys.gbBattSta = ALONE_MODE;	
	
	GPIO_ChgRlyOn();
	GPIO_DisRlyOn();
	g_Ctrl.BalPowEn = 1;//使能均衡电源
	g_BmsCtrlCtx.AloneToWaitDisDly_CellMaxVO = 0;
	g_BmsCtrlCtx.AloneToWaitDisDly_CellMinVO = 0;
	g_BmsCtrlCtx.AloneToWaitDisDly_EquChgTime = 0;	
	g_BmsCtrlCtx.AloneToWaitChgDly_CellUVP = 0;	
	g_BmsCtrlCtx.AloneToDisDly_DisCurr = 0;
	g_BmsCtrlCtx.AloneToChgDly_ChgCurr = 0;	
	g_BmsCtrlCtx.Alone2WaitChgDly_SocLow = 0;////静置转充电等待延时
	
	g_BmsCtrlCtx.StandbyModeFirstFlag = 0;		//转为静置后取消该标志	
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
}

//进入充电模式
void fnTurnToChargeMode(u8 Reason)
{
	
	g_Data.Sys.gbBattSta = CHARGE_MODE;
	
	GPIO_ChgRlyOn();
	GPIO_DisRlyOn();
	g_Ctrl.BalPowEn = 1;//使能均衡电源
	g_Data.Sys.BmsChgReason = Reason;//充电开始原因
	fnWarnRecStore(CHARGE_START, g_Data.Sys.BmsChgReason);
	g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_STOP);
	
	g_BmsCtrlCtx.ChgToAloneDly_Curr = 0;	
	g_BmsCtrlCtx.ChgToWaitDisDly_CurrOverP = 0;
	//充电过流标志位,防止充电过流计数存在时,因其他原因进入放电等待后走1min退出放电等待路径
	g_BmsCtrlCtx.ChgCurrOverPFlag = 0;
	g_BmsCtrlCtx.ChgTempPFlag	= 0;//充电过温、欠温标志
	
  g_Data.Flags.NotChg = 0;
//		g_Data.Sys.ChgCntToday ++;
//		g_Data.Sys.ChgCntTotal ++;

}

//进入放电模式
void fnTurnToDisChgMode(u8 Reason)
{
	g_Data.Sys.gbBattSta = DISCHG_MODE;

	if((Reason == START_FROM_WAIT_DISCHG_POS)||(Reason == START_FROM_ALONE_POS))//正继电器都吸合
	{
		GPIO_PosChgRlyOn();
		GPIO_PosDisRlyOn();
	}else if((Reason == START_FROM_WAIT_DISCHG_NEG)||(Reason == START_FROM_ALONE_NEG))//负继电器都吸合	
	{
		GPIO_NegChgRlyOn();
		GPIO_NegDisRlyOn();
	}else {
		GPIO_ChgRlyOn();
		GPIO_DisRlyOn();
	}
	g_Ctrl.BalPowEn = 1;//使能均衡电源
	g_Data.Sys.BmsDisReason = Reason;//放电开始原因
	fnWarnRecStore(DISCHG_START, g_Data.Sys.BmsDisReason);
	g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHG_STOP);
	
	g_BmsCtrlCtx.DisToWaitChg_CellMinDly = 0;	
	g_BmsCtrlCtx.DisToWaitChg_CellAvgDly = 0;	
	g_BmsCtrlCtx.DisChgToAloneDly_Curr = 0;
	g_BmsCtrlCtx.DisChgToAloneDly_Curr = 0;
	g_BmsCtrlCtx.DishgCurrOverPFlag = 0;//放电过流标志
	
//	g_Data.Sys.DisCntToday ++;
//	g_Data.Sys.DisCntTotal ++;
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
}

//进入充电等待
void fnTurnToWaitChgMode(u8 Reason)
{
	g_BmsCtrlCtx.WaitDistoLockDly_CellKill = 0;	
	
	g_Data.Sys.BmsDisEndReason = Reason;//放电结束原因
	fnWarnRecStore(DISCHG_STOP, g_Data.Sys.BmsDisEndReason);
	g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << DISCHG_START);
	
	GPIO_DisRlyOff();
	g_Ctrl.BalPowEn = 1;                       //充电等待状态使能均衡电源 lsy20261130
	g_Data.Sys.gbBattSta = WAIT_CHG_MODE;
	g_BmsCtrlCtx.WaitChgToAloneDly_CVNormal = 0;
	g_BmsCtrlCtx.WaitChgToChgDly_Curr = 0;
	g_BmsCtrlCtx.WaitChgToAloneDly_Comm = 0;//恢复心跳 充电等待转 静置
	g_BmsCtrlCtx.WaitChgToLockDly_Comm = 0;////无心跳 充电等待转 锁定
	g_BmsCtrlCtx.WaitChgToAloneDly_CurrP = 0;//如果是 放电过流 转 充电等待，那么5分钟恢复静置
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
	
	g_BmsCtrlCtx.setBMSForceOutput = 0;
}

//进入放电等待
void fnTurnToWaitDisMode(u8 Reason)
{
	g_Data.Sys.gbBattSta = WAIT_DIS_MODE;
	
	g_Data.Sys.BmsChgEndReason = Reason;//充电结束原因
	fnWarnRecStore(CHARGE_STOP, g_Data.Sys.BmsChgEndReason);
	g_Data.Sys.glExiAlmList &= ~((uint64_t)1 << CHARGE_START);
	
	GPIO_ChgRlyOff();
	g_Ctrl.BalPowEn = 1;//使能均衡电源
	g_BmsCtrlCtx.WaitDis7DayDly = 0;	
	g_BmsCtrlCtx.WaitDisToLockDly_ChgRlyErr = 0;		
	g_BmsCtrlCtx.WaitDisToDisDly_Curr = 0;
	g_BmsCtrlCtx.WaitDisToAloneDly_CurrP = 0;	
	g_BmsCtrlCtx.WaitDisToLockDly_CellUV = 0;
	g_BmsCtrlCtx.WaitDisToAloneDly_TempP = 0;//如果是 充电过温、欠温 转 放电等待，那么5分钟恢复静置
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
}

//进入锁定
void fnTurnToLockMode(unsigned char byLockReason)
{
	g_Data.Sys.gbBattSta = LOCK_MODE;
	
	GPIO_ChgRlyOff();
	GPIO_DisRlyOff();
	//断开预放电
	//如果在预放电过程中，进入锁定，在这里turn off Pre Dis relay
	GPIO_PreDisRlyOff();
	g_Ctrl.BalPowEn = 0;//禁能均衡电源
	g_BmsCtrlCtx.LockModeDisRlyErrDly = 0;
	g_BmsCtrlCtx.LockModeChgRlyErrDly = 0;	
	g_BmsCtrlCtx.LockToStandbyDly_SelfReset = 0;	
	g_BmsCtrlCtx.LockModeCellUVPowerOff = 0;
	g_BmsCtrlCtx.LockToChgDly_Comm = 0;////锁定时，有心跳，转 充电等待


	g_Data.Sys.BmsLockReason = byLockReason;
	g_Data.Flags.ManualStartFlag = 0;
	
	g_Data.Sys.BattCheckSta.OtherSta.Bit.WorkOnOff = 0;   //系统关机
	g_Data.Flags.NotChg = 1;//非充电状态标志，用于充电需求计算
}

void fnModeSwitchRecord(unsigned char bySwitchReason)
{
	g_Data.Sys.ModeSwichChk[g_Data.Sys.ModeSwichCnt] = bySwitchReason;
	g_Data.Sys.ModeSwichCnt ++;
	if(g_Data.Sys.ModeSwichCnt >= 8)
	{
		g_Data.Sys.ModeSwichCnt = 0;
	}
}

void fnModFanAndHeatCtrl(void)
{
	u16 i;
	u32 PackNumBit = 0;//每一位代表一个电池包。
	u16 u16TmpChg;
	u16 u16TmpDis;

	//出现消防异常时,直接关闭风机和加热
	if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal)
	{
		g_Data.Flags.FanEn = 0;
		g_Data.Flags.HeatEn = 0;
	}else if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis
			||g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
			&&(g_Data.Sys.gbBattSta != CHARGE_MODE))
	{
		if(!g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm)
		{
			g_Data.Flags.FanEn = 0;
			g_Data.Flags.HeatEn = 0;
		}		
	}else{
		
		u16TmpChg = (g_Para.basic.BAT_AH * g_Para.basic.OVER_CURR_C)>>1;
		u16TmpDis = (g_Para.basic.BAT_AH * g_Para.basic.OVER_CURR_DC)>>1;
		//风机控制
		if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempStartFan 
		|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempStartFan
		|| g_Data.Sys.BattAlarmSta.TempSta.Bit.TempDiffAlarm)
		{
			for(i=0; i<g_Para.basic.packNum; i++) {
				PackNumBit |= ((u32)1<<i);
			}
			g_Data.Flags.FanEn = PackNumBit;
			g_BmsCtrlCtx.FanStopDly = POWERON_DLY_TIME_1M;
			
		}else if( (  (Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg) > u16TmpChg)
				   ||(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg) > u16TmpDis) )
		        //&&(g_Data.Sys.BatMaxTemp > 300)
		)
		{
			//充电或放电电流大于预警值的一半，且 温度大于30℃。
			for(i=0; i<g_Para.basic.packNum; i++) {
				PackNumBit |= ((u32)1<<i);
			}
			g_Data.Flags.FanEn = PackNumBit;
			g_BmsCtrlCtx.FanStopDly = POWERON_DLY_TIME_1M;
		}else
		{
			if(g_BmsCtrlCtx.FanStopDly)
			{
				g_BmsCtrlCtx.FanStopDly --;
			}else
			{
				g_Data.Flags.FanEn = 0;
			}
		}

		//加热控制(如果因为有过温条件启动,则不启动加热,优先散热)
		if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempStartFan 
		|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempStartFan)
		{
			g_Data.Flags.HeatEn = 0;
		}else
		{
			if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempHeat 
			|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempHeat)
			{
				for(i=0; i<g_Para.basic.packNum; i++) {
					PackNumBit |= ((u32)1<<i);
				}
				g_Data.Flags.HeatEn = PackNumBit;
				g_BmsCtrlCtx.HeatStopDly = POWERON_DLY_TIME_1M;
			}else
			{			
				if(g_BmsCtrlCtx.HeatStopDly)
				{
					g_BmsCtrlCtx.HeatStopDly --;
				}else
				{
					g_Data.Flags.HeatEn = 0;
				}
			}
		}
#ifdef HEAT_AS_FAN		
		g_Data.Flags.HeatEn = g_Data.Flags.FanEn;//一个电池包上两个风机，第二个风机用的加热口，这里给第二个风机使能。
#endif
	}
}

//电池系统风机和加热控制
//GRES模式时,输出干接点用于加热和外部风机控制
//分为两级,L1为之开启柜子风机,L2为模块风机和柜子风机同时开启
void fnSysFanAndHeatCtrl(void)
{
	#ifdef AIR_CONDITIONER
	//如果检测到低温制热也会开启风机
	g_Data.Flags.FanEn |= g_Data.Flags.HeatEn;
	#endif
	
	//系统降温
	if(  g_Data.Flags.FanEn
	   ||(g_Data.Sys.BattAlarmSta.TempSta.Bit.WindPassT_DiffAlarm) )
	{
		//模块风机启动后柜子风机同时启动		
		g_Data.Flags.SysFanStartup = 1;
		g_BmsCtrlCtx.SysFanStopDly = POWERON_DLY_TIME_1M;
	}
		
	if((g_Data.Flags.FanEn == 0) 
	&& (g_Data.Flags.HeatEn == 0)
	&& (g_Data.Sys.BattAlarmSta.TempSta.Bit.WindPassT_DiffAlarm == 0))
	{
		if(g_BmsCtrlCtx.SysFanStopDly)
		{
			g_BmsCtrlCtx.SysFanStopDly --;
		}else
		{
			g_Data.Flags.SysFanStartup = 0;
		}
	}
}

void fnCalcLimitChgValue(void)
{
	static u8 s_LimitlevelPos = 0;	
	static u8 s_LimitlevelNeg = 0;	
	static u8 s_PosLimitSoc = 0;
	
	u32 u32Tmp;
	uint16_t CalcTemp[2] = {0};
	uint16_t CalcTemp2[2] = {0};  //计算降额预警限流值
	static u16 s_ChgLimitCurrPosHis;//  （3位整数，1位小数）//正充电电流限制 上一次的值
	static u16 s_ChgLimitCurrNegHis;//  （3位整数，1位小数）
	
	static u16 s_DisLimitCurrPosHis;//  （3位整数，1位小数）//正放电电流限制 上一次的值
	static u16 s_DisLimitCurrNegHis;//  （3位整数，1位小数）
	
	static u8  s_CellMax_KeepCnt[4] = {0};//最高单体电压保持计数器，
	static u8  s_CellMax_KeepCntNeg[4] = {0};//最高单体电压保持计数器 负边，
	static u8 s_CanntChgSoc = 0;
	u16 ChgLimitCurrPosTmp;

	static u8 s_CannotChg = 0;
	static u8 s_CannotDischg = 0;
	u16 EodVolt1 = 0, EodVolt2 = 0;
/***************************放电降额预警***********************************/
	if(g_Para.basic.CenterLine == 0)
	{
		if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_A)
		||(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A)
		||(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempEarlyWarn)
		||(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempEarlyWarn)
		||(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A))
		{
			g_Data.Sys.EarlyWarnDisLimitCurr = 0;
		}else{
			g_Data.Sys.EarlyWarnDisLimitCurr = (long)g_Para.basic.BAT_AH * g_Para.basic.CURR_LIMIT_DC;
		}
		
		/****   放电状态过温低温预警降额    ****/
		//过温电流预警降额
		if((g_Para.basic.OVER_TEMP_F_DC < g_Para.basic.OVER_TEMP_P_DC)
		&& (g_Data.Sys.BatMaxTemp > ((g_Para.basic.OVER_TEMP_F_DC - 1) * 10)))
		{
			//比例计算的分数
			CalcTemp2[0] = g_Para.basic.OVER_TEMP_P_DC - g_Para.basic.OVER_TEMP_F_DC;
			
			//比例计算的除数
			if(g_Data.Sys.BatMaxTemp <= ((g_Para.basic.OVER_TEMP_P_DC - 1) * 10))
			{
				CalcTemp2[1] = (((g_Para.basic.OVER_TEMP_P_DC - 1) * 10) - g_Data.Sys.BatMaxTemp);//反比例计算
			}else
			{
				CalcTemp2[1] = 0;
			}
			
			g_Data.Sys.EarlyWarnDisLimitCurr = g_Data.Sys.EarlyWarnDisLimitCurr * (CalcTemp2[1] * 10 / CalcTemp2[0]) / 100;
		}
		
		//低温电流预警降额
		if((g_Para.basic.UNDER_TEMP_F_DC > g_Para.basic.UNDER_TEMP_P_DC)
		&& (g_Data.Sys.BatMinTemp < ((g_Para.basic.UNDER_TEMP_F_DC + 1) * 10)))
		{
			//比例计算的分数
			CalcTemp2[0] = g_Para.basic.UNDER_TEMP_F_DC - g_Para.basic.UNDER_TEMP_P_DC;
			
			//比例计算的除数
			if(g_Data.Sys.BatMinTemp >= ((g_Para.basic.UNDER_TEMP_P_DC + 1) * 10))
			{
				CalcTemp2[1] = (g_Data.Sys.BatMinTemp - ((g_Para.basic.UNDER_TEMP_P_DC + 1) * 10));
			}else
			{
				CalcTemp2[1] = 0;
			}

			g_Data.Sys.EarlyWarnDisLimitCurr = g_Data.Sys.EarlyWarnDisLimitCurr * (CalcTemp2[1] * 10 / CalcTemp2[0]) / 100;
			
		}
	}	
/****         禁充禁放          ****/	
	//禁充标志位-处于不能充电的模式时,禁充标志置位
	if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg)
	|| (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg))
	{
		s_CannotChg |= 0x01;
		s_CanntChgSoc = g_Data.Sys.SocPos;
	}else{
		if(g_Data.Sys.SocPos + 3 <= s_CanntChgSoc)
		{		
			s_CannotChg &= ~0x01;
		}
	}
	
	if((g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm)
	|| (g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm)
	|| (g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)
	|| (g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A)
	|| (g_Data.Sys.PackCommErrAlm)
	|| (g_Data.Sys.gbBattSta == WAIT_DIS_MODE)
	|| (g_Data.Sys.gbBattSta == LOCK_MODE))
	{

		s_CannotChg |= 0x02;
	}else{
		s_CannotChg &= ~0x02;
	}
	
	if(s_CannotChg)
	{		
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg = 1;
		
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg)
		{
			g_Data.Sys.CannotChgReason = 1;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg)
		{
			g_Data.Sys.CannotChgReason = 2;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm)
		{
			g_Data.Sys.CannotChgReason = 3;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm)
		{
			g_Data.Sys.CannotChgReason = 4;
		}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_A)
		{
			g_Data.Sys.CannotChgReason = 5;
		}else if(g_Data.Sys.PackCommErrAlm)
		{
			g_Data.Sys.CannotChgReason = 6;
		}else if(g_Data.Sys.gbBattSta == WAIT_DIS_MODE)
		{
			g_Data.Sys.CannotChgReason = 7;
		}else if(g_Data.Sys.gbBattSta == LOCK_MODE)
		{
			g_Data.Sys.CannotChgReason = 8;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)
		{
			g_Data.Sys.CannotChgReason = 9;
		}
	} else {
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg = 0;	
		g_Data.Sys.CannotChgReason = 0;		
	}

	if(g_Para.basic.WORK_MODE == 1)
	{
		if(fnParallelCanChgBatNum() > 0) {
			g_Data.Sys.CanntChgEn = 0x00;
		} else {
			g_Data.Sys.CanntChgEn = 0x55;
		}
	} else 
	{
		if(!g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg)
		{
			g_Data.Sys.CanntChgEn = 0x00;
		}else{
			g_Data.Sys.CanntChgEn = 0x55;
		}
		
	}
/////////禁放
	//处于不能放电状态时,禁放标志置位
	if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm
	  || g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm
	  || g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)	
	{
		s_CannotDischg |= 0x01;
	} else {
		s_CannotDischg &= ~0x01;
	}
	
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A)
	{
		s_CannotDischg |= 0x02;
	}else{		
		s_CannotDischg &= ~0x02;
	}

	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis
	|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis
	|| g_Data.Flags.CanntDisKeep)
	{
		s_CannotDischg |= 0x04;
		if(g_Data.Flags.CanntDisKeep == 0){
			g_Data.Flags.CanntDisKeep = 1;
			m_CanntDisSoc = g_Data.Sys.SocPos;
		}		
	}else {
		s_CannotDischg &= ~0x04;
	}
		
	if(s_CannotDischg)
	{
		//问题1
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg = s_CannotDischg;
		
		if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
		{
			g_Data.Sys.CannotDisReason = 1;
		}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis)
		{
			g_Data.Sys.CannotDisReason = 2;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm)
		{
			g_Data.Sys.CannotDisReason = 3;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)
		{
			g_Data.Sys.CannotDisReason = 4;
		}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A)
		{
			g_Data.Sys.CannotDisReason = 5;
		}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.PowConnTempOverF)
		{
			g_Data.Sys.CannotDisReason = 6;
		}
	}else{
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg = 0;	
		g_Data.Sys.CannotDisReason = 0;
	}
	
	//并机
	if(g_Para.basic.WORK_MODE == 1)
	{
		if(fnParallelCanDisBatNum() > 0)
		{
			g_Data.Sys.CanntDisEn = 0;			
		}else{	
			//处于不能放电状态时,禁放标志置位
			g_Data.Sys.CanntDisEn = g_ParallelData.Alarm.OtherSta.Bit.CannotDisChg;
		}
	}else{  
		//处于不能放电状态时,禁放标志置位
		g_Data.Sys.CanntDisEn = g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg;
	}	
	
//////////////////
	if(g_Data.Sys.gbBattSta == CHARGE_MODE)
	{		
		if(g_Data.Flags.CanntDisKeep == 1)
		{						
			if(g_Data.Sys.SocPos >= m_CanntDisSoc + 3)
			{
				g_Data.Flags.CanntDisKeep = 0;
			}						
		}
	}
//	if(g_Data.Sys.CellAvgVolt > 3200){
//		g_Data.Flags.CanntDisKeep = 0;
//	}

////////
/****   充电电压电流需求计算    ****/
	//不能充电时,降低电压和电流需求
	if((g_Data.Sys.gbBattSta == STANDBY_MODE) 
	|| (g_Data.Sys.gbBattSta == WAIT_DIS_MODE) 
	|| (g_Data.Sys.gbBattSta == LOCK_MODE)
	|| ((!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))&&(g_Para.basic.breakerPointEn == 1))//断路器辅助触点状态为未闭合状态
	|| (g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotChg == 1)
	)
	{
		//启动、待放电模式、锁定时,电压为内电压,电流为10A
		//这样可以防止并机时一台电池停止充电后,UPS或PCS降电压,保证一致性
		//电压		
		if(g_Para.basic.CenterLine)//双边
		{
			g_Data.Sys.ChgLimitVoltPos = g_Data.Sys.CoreVoltPos + 50;
			g_Data.Sys.ChgLimitVoltNeg = g_Data.Sys.CoreVoltNeg + 50;
		}else{//单边
			g_Data.Sys.ChgLimitVoltPos = g_Data.Sys.CoreVoltPos + 50;
		}
		//电流
		g_Data.Sys.ChgLimitCurrPos = 0;	
		g_Data.Sys.ChgLimitCurrNeg = 0;
		
		if( g_Para.basic.WORK_MODE == 1 ){ // 并机标志
				g_ParallelLimitEvt.FastSendFlag = 1;
		}
	}else
	{
		//电压
		//双边
		if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.ChgLimitVoltPos = (long)g_Para.basic.EQUAL_VOLT * (g_Data.Sys.CellQty>>1) / 100;
			g_Data.Sys.ChgLimitVoltNeg = g_Data.Sys.ChgLimitVoltPos;
		}else{//单边
			g_Data.Sys.ChgLimitVoltPos = (long)g_Para.basic.EQUAL_VOLT * (g_Data.Sys.CellQty) / 100;
		}
		

		//电流限制+
		ChgLimitCurrPosTmp = g_Para.basic.BAT_AH * g_Para.basic.CURR_LIMIT_C;
		
		//双边
		if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.ChgLimitCurrNeg = ChgLimitCurrPosTmp;
		}
		
		if(g_Data.Flags.NotChg == 1)//非充电状态标志，用于充电需求计算
		{
			if(g_Data.Sys.SocPos + 3 <= s_PosLimitSoc)
			{
				s_LimitlevelPos = 0;//
				s_LimitlevelNeg = 0;
				s_PosLimitSoc = 0;
			}
			
			//双边
			if(g_Para.basic.CenterLine)
			{
				s_CellMax_KeepCntNeg[0] = 0;//最高单体电压保持计数器 负边，
				s_CellMax_KeepCntNeg[1] = 0;//最高单体电压保持计数器 负边，
				s_CellMax_KeepCntNeg[2] = 0;//最高单体电压保持计数器 负边，
				s_CellMax_KeepCntNeg[3] = 0;//最高单体电压保持计数器 负边，
			}
			s_CellMax_KeepCnt[0] 	= 0;//最高单体电压保持计数器，
			s_CellMax_KeepCnt[1] 	= 0;
			s_CellMax_KeepCnt[2] 	= 0;
			s_CellMax_KeepCnt[3] 	= 0;

			if(g_Data.Sys.gbBattSta == ALONE_MODE)
			{
				if(g_Data.Sys.CellMin <= 2800)
				{
					u32Tmp = g_Para.basic.BAT_AH;
				}else
				{
					u32Tmp = ChgLimitCurrPosTmp;		
				}			
			}
		}else if(g_Data.Flags.NotChg == 0){
			//双边
			if(g_Para.basic.CenterLine)
			{
				if(g_Data.Sys.CellMaxNeg > 3500)  //单体最高达到3.5V后，电流需求降为0.2C。
				{
					s_CellMax_KeepCntNeg[0]++;//
					if(s_CellMax_KeepCntNeg[0] > DLY_250MS_1S) //1s
					{	
						s_CellMax_KeepCntNeg[0] = 0;
						s_LimitlevelNeg	|= 0x01;//
					}
				}else if(g_Data.Sys.CellMaxNeg > 3475){
					s_CellMax_KeepCntNeg[1]++;//
					if(s_CellMax_KeepCntNeg[1] > DLY_250MS_1S) //1s
					{	
						s_CellMax_KeepCntNeg[1] = 0;
						s_LimitlevelNeg	|= 0x02;//
					}
				}else if(g_Data.Sys.CellMaxNeg > 3460){
					s_CellMax_KeepCntNeg[2]++;//
					if(s_CellMax_KeepCntNeg[2] > DLY_250MS_2S) //1s
					{	
						s_CellMax_KeepCntNeg[2] = 0;
						s_LimitlevelNeg	|= 0x04;//
					}
				}else if(g_Data.Sys.CellMaxNeg > 3450){
					s_CellMax_KeepCntNeg[3]++;//			
					if(s_CellMax_KeepCntNeg[3] > DLY_250MS_3S) //5s
					{	
						s_CellMax_KeepCntNeg[3] = 0;
						s_LimitlevelNeg	|= 0x08;//
					}	
				}else{
					s_CellMax_KeepCntNeg[0] = 0;
					s_CellMax_KeepCntNeg[1] = 0;
					s_CellMax_KeepCntNeg[2] = 0;
					s_CellMax_KeepCntNeg[3] = 0;
				}
				
			}
			
			if(g_Data.Sys.CellMaxPos > 3500)  //单体最高达到3.5V后，电流需求降为0.2C。
			{
				s_CellMax_KeepCnt[0]++;
				if(s_CellMax_KeepCnt[0] > DLY_250MS_1S) //1s
				{	
					s_CellMax_KeepCnt[0] = 0;
					s_LimitlevelPos	|= 0x01;
					s_PosLimitSoc = g_Data.Sys.SocPos; 
				}
			}else if(g_Data.Sys.CellMaxPos > 3475){
				s_CellMax_KeepCnt[1]++;
				if(s_CellMax_KeepCnt[1] > DLY_250MS_1S) //1s
				{	
					s_CellMax_KeepCnt[1] = 0;
					s_LimitlevelPos	|= 0x02;
					s_PosLimitSoc = g_Data.Sys.SocPos; 
				}
			}else if(g_Data.Sys.CellMaxPos > 3460){
				s_CellMax_KeepCnt[2]++;
				if(s_CellMax_KeepCnt[2] > DLY_250MS_2S) //1s
				{	
					s_CellMax_KeepCnt[2] = 0;
					s_LimitlevelPos	|= 0x04;
					s_PosLimitSoc = g_Data.Sys.SocPos; 
				}
			}else if(g_Data.Sys.CellMaxPos > 3450){
				s_CellMax_KeepCnt[3]++;			
				if(s_CellMax_KeepCnt[3] > DLY_250MS_3S) //5s
				{	
					s_CellMax_KeepCnt[3] = 0;
					s_LimitlevelPos	|= 0x08;
					s_PosLimitSoc = g_Data.Sys.SocPos;
				}	
			}else{
				s_CellMax_KeepCnt[0] 	= 0;//最高单体电压保持计数器，
				s_CellMax_KeepCnt[1] 	= 0;
				s_CellMax_KeepCnt[2] 	= 0;
				s_CellMax_KeepCnt[3] 	= 0;
			}
		}		
		if(g_Para.basic.CenterLine)
		{
			if(s_LimitlevelNeg & 0x01)
			{
				u32Tmp = g_Para.basic.BAT_AH * 2;
			}else if(s_LimitlevelNeg & 0x02)
			{
				u32Tmp = g_Para.basic.BAT_AH * 3;
			}else if(s_LimitlevelNeg & 0x04)
			{
				u32Tmp = g_Para.basic.BAT_AH * 4;
			}else if(s_LimitlevelNeg & 0x08)
			{
				u32Tmp = g_Para.basic.BAT_AH * 5;
			}else if(g_Data.Sys.CellMinNeg <= 2800)
			{
				u32Tmp = g_Para.basic.BAT_AH;
			}else{
				u32Tmp = g_Data.Sys.ChgLimitCurrNeg;		
			}
			if(g_Data.Sys.ChgLimitCurrNeg > u32Tmp) 
			{
				g_Data.Sys.ChgLimitCurrNeg = u32Tmp;
			}
		}
		if(s_LimitlevelPos & 0x01)
		{
			u32Tmp = g_Para.basic.BAT_AH * 1;  // 原为 * 2 (0.2C)，测试临时改为0.5C  test_0.5C
		}else if(s_LimitlevelPos & 0x02)
		{
			u32Tmp = g_Para.basic.BAT_AH * 1; // 原为 * 3 (0.3C)，测试临时改为0.5C
		}else if(s_LimitlevelPos & 0x04)
		{
			u32Tmp = g_Para.basic.BAT_AH * 1; // 原为 * 4 (0.4C)，测试临时改为0.5C
		}else if(s_LimitlevelPos & 0x08)
		{
			u32Tmp = g_Para.basic.BAT_AH * 1;
		}else if(g_Data.Sys.CellMin <= 2800)
		{
			u32Tmp = g_Para.basic.BAT_AH * 1; // 原为 BAT_AH (0.1C)，测试临时改为0.5C;
		}else
		{
			u32Tmp = ChgLimitCurrPosTmp;		
		}

		if(ChgLimitCurrPosTmp > u32Tmp) {
			g_Data.Sys.ChgLimitCurrPos = u32Tmp;
		}else{
			g_Data.Sys.ChgLimitCurrPos = ChgLimitCurrPosTmp;
		}
	}
	
	//双边
	if(g_Para.basic.CenterLine)
	{
		g_Data.Sys.DisLimitVoltPos = (long)g_Para.basic.battUV_F * (g_Data.Sys.CellQty>>1) / 100;
		g_Data.Sys.DisLimitVoltNeg = (long)g_Para.basic.battUV_F * (g_Data.Sys.CellQty>>1) / 100;
		g_Data.Sys.DisLimitCurrPos = (long)g_Para.basic.BAT_AH * g_Para.basic.CURR_LIMIT_DC;
		g_Data.Sys.DisLimitCurrNeg = (long)g_Para.basic.BAT_AH * g_Para.basic.CURR_LIMIT_DC;
	}else{//单边
		EodVolt1 = g_Para.basic.cellUV_F * (g_Data.Sys.CellQty) / 100;
		EodVolt2 = g_Para.basic.battUV_F * (g_Data.Sys.CellQty) / 100;
		if(EodVolt1 > EodVolt2)
		{
			g_Data.Sys.DisLimitVoltPos = EodVolt1;
		}else
		{
			g_Data.Sys.DisLimitVoltPos = EodVolt2;
		}
		
		if((g_Data.Sys.gbBattSta == STANDBY_MODE) 
		|| (g_Data.Sys.gbBattSta == WAIT_CHG_MODE) 
		|| (g_Data.Sys.gbBattSta == LOCK_MODE)
		|| ((!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))&&(g_Para.basic.breakerPointEn == 1))//断路器辅助触点状态为未闭合状态
		|| (g_Data.Sys.BattAlarmSta.OtherSta.Bit.CannotDisChg)  
		)    
		{
//			g_Data.Sys.DisLimitVoltPos = (long)g_Para.basic.battUV_F * (g_Data.Sys.CellQty) / 100;
			g_Data.Sys.DisLimitVoltNeg = 0;
			g_Data.Sys.DisLimitCurrPos = 0;
			g_Data.Sys.DisLimitCurrNeg = 0;
			if( g_Para.basic.WORK_MODE == 1 ){ // 并机标志
				g_ParallelLimitEvt.FastSendFlag = 1;
			}
		}else
		{
//			g_Data.Sys.DisLimitVoltPos = (long)g_Para.basic.battUV_F * (g_Data.Sys.CellQty) / 100;
			g_Data.Sys.DisLimitVoltNeg = 0;
			g_Data.Sys.DisLimitCurrPos = (long)g_Para.basic.BAT_AH * g_Para.basic.CURR_LIMIT_DC;
			g_Data.Sys.DisLimitCurrNeg = 0;
		}
	}
	
/****   充电状态过温低温降额    ****/
	//过温情况
	if((g_Para.basic.OVER_TEMP_F_C < g_Para.basic.OVER_TEMP_P_C)
	&& (g_Data.Sys.BatMaxTemp > (g_Para.basic.OVER_TEMP_F_C * 10)))
	{
		//比例计算的除数
		CalcTemp[0] = g_Para.basic.OVER_TEMP_P_C - g_Para.basic.OVER_TEMP_F_C;
		
		//比例计算的被除数
		if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_P_C * 10))
		{
			CalcTemp[1] = ((g_Para.basic.OVER_TEMP_P_C * 10) - g_Data.Sys.BatMaxTemp);//反比例计算
		}else
		{
			CalcTemp[1] = 0;
		}
		
		//双边
		if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.ChgLimitCurrPos = g_Data.Sys.ChgLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
			g_Data.Sys.ChgLimitCurrNeg = g_Data.Sys.ChgLimitCurrNeg * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;	
		}else{//单边
			g_Data.Sys.ChgLimitCurrPos = g_Data.Sys.ChgLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
		}
	}
	
	//低温电流降额
	if((g_Para.basic.UNDER_TEMP_F_C > g_Para.basic.UNDER_TEMP_P_C)
	&& (g_Data.Sys.BatMinTemp < (g_Para.basic.UNDER_TEMP_F_C * 10)))
	{
		//比例计算的分数
		CalcTemp[0] = g_Para.basic.UNDER_TEMP_F_C - g_Para.basic.UNDER_TEMP_P_C;
		
		//比例计算的除数
		if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_P_C * 10))
		{
			CalcTemp[1] = (g_Data.Sys.BatMinTemp - (g_Para.basic.UNDER_TEMP_P_C * 10));
		}else
		{
			CalcTemp[1] = 0;
		}
		
		//双边
		if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.ChgLimitCurrPos = g_Data.Sys.ChgLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
			g_Data.Sys.ChgLimitCurrNeg = g_Data.Sys.ChgLimitCurrNeg * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
		}else{//单边
			g_Data.Sys.ChgLimitCurrPos = g_Data.Sys.ChgLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
		}
	}
	
/****   放电状态过温低温降额    ****/
	//过温电流降额
	if((g_Para.basic.OVER_TEMP_F_DC < g_Para.basic.OVER_TEMP_P_DC)
	&& (g_Data.Sys.BatMaxTemp > (g_Para.basic.OVER_TEMP_F_DC * 10)))
	{
		//比例计算的分数
		CalcTemp[0] = g_Para.basic.OVER_TEMP_P_DC - g_Para.basic.OVER_TEMP_F_DC;
		
		//比例计算的除数
		if(g_Data.Sys.BatMaxTemp <= (g_Para.basic.OVER_TEMP_P_DC * 10))
		{
			CalcTemp[1] = ((g_Para.basic.OVER_TEMP_P_DC * 10) - g_Data.Sys.BatMaxTemp);//反比例计算
		}else
		{
			CalcTemp[1] = 0;
		}
		
		//双边
		if(g_Para.basic.CenterLine)
		{
			g_Data.Sys.DisLimitCurrPos = g_Data.Sys.DisLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
			g_Data.Sys.DisLimitCurrNeg = g_Data.Sys.DisLimitCurrNeg * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
		}else{//单边
			g_Data.Sys.DisLimitCurrPos = g_Data.Sys.DisLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
		}
	}
	
	//低温电流降额
	if((g_Para.basic.UNDER_TEMP_F_DC > g_Para.basic.UNDER_TEMP_P_DC)
	&& (g_Data.Sys.BatMinTemp < (g_Para.basic.UNDER_TEMP_F_DC * 10)))
	{
		//比例计算的分数
		CalcTemp[0] = g_Para.basic.UNDER_TEMP_F_DC - g_Para.basic.UNDER_TEMP_P_DC;
		
		//比例计算的除数
		if(g_Data.Sys.BatMinTemp >= (g_Para.basic.UNDER_TEMP_P_DC * 10))
		{
			CalcTemp[1] = (g_Data.Sys.BatMinTemp - (g_Para.basic.UNDER_TEMP_P_DC * 10));
		}else
		{
			CalcTemp[1] = 0;
		}
		
		if(CalcTemp[0] <= 0)
		{
		
		}else
		{
			//双边
			if(g_Para.basic.CenterLine)
			{
				g_Data.Sys.DisLimitCurrPos = g_Data.Sys.DisLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
				g_Data.Sys.DisLimitCurrNeg = g_Data.Sys.DisLimitCurrNeg * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
			}else{//单边
				g_Data.Sys.DisLimitCurrPos = g_Data.Sys.DisLimitCurrPos * (CalcTemp[1] * 10 / CalcTemp[0]) / 100;
			}
		}
	}
	
	//值改变后，上发一次can数据
	if(  (s_ChgLimitCurrPosHis != g_Data.Sys.ChgLimitCurrPos)
	   ||(s_ChgLimitCurrNegHis != g_Data.Sys.ChgLimitCurrNeg)
	   ||(s_DisLimitCurrPosHis != g_Data.Sys.DisLimitCurrPos)
	   ||(s_DisLimitCurrNegHis != g_Data.Sys.DisLimitCurrNeg)
	  )
	{
		s_ChgLimitCurrPosHis = g_Data.Sys.ChgLimitCurrPos;//  （3位整数，1位小数）//正充电电流限制 上一次的值
		s_ChgLimitCurrNegHis = g_Data.Sys.ChgLimitCurrNeg;//  （3位整数，1位小数）
	
		s_DisLimitCurrPosHis = g_Data.Sys.DisLimitCurrPos;//  （3位整数，1位小数）//正放电电流限制 上一次的值
		s_DisLimitCurrNegHis = g_Data.Sys.DisLimitCurrNeg;//  （3位整数，1位小数）
		if(g_Para.basic.canProtocol == SCU_PCS){		
			THIRD_SendPcs(VOLT_CURR_LIMIT_PCS, 1, g_ThirdCtx.CmdUpsOffUpsAddr, g_Para.basic.SYS_ID, 0, 0);	
		}else if(g_Para.basic.canProtocol == SCU_UPS)
		{
			THIRD_SendUps(VOLT_CURR_LIMIT_UPS, 1, g_ThirdCtx.CmdUpsOffUpsAddr, g_Para.basic.SYS_ID, 0, 0);
		}
	}
}

//GRES指示灯控制
//250ms时基
void fnGRES_Led_Ctrl(void)
{
	
	//运行灯
	switch(g_Data.Sys.gbBattSta)
	{
		case POWERON_MODE:
		case STANDBY_MODE:
			LEDRunDisplay(LED_FLASH_05_05);	//快速闪烁-开机自检
			break;
		case ALONE_MODE:
		case CHARGE_MODE:
		case DISCHG_MODE:
			LEDRunDisplay(LED_ON);
			break;
		case WAIT_DIS_MODE:			
			LEDRunDisplay(LED_FLASH_3_1);	//闪烁			
			break;
		case WAIT_CHG_MODE:
			LEDRunDisplay(LED_FLASH_1_3);	//闪烁
			break;
		case LOCK_MODE:
			LEDRunDisplay(LED_FLASH_1_1);
			break;
		default:
			LEDRunDisplay(LED_FLASH_1_1);
			break;
	}
}
//250ms时基
void LEDRunDisplay(uint8_t Time)
{
	static uint8_t FlhFlag=0;
	uint16_t FlhDly=0;
	
	switch(Time)
	{
		case LED_FLASH_05_05:
			FlhDly = 0xCCCC;
		break;
		case LED_FLASH_1_1:
			FlhDly = 0xF0F0;
		break;			
		case LED_FLASH_1_3:
			FlhDly = 0xF000;
		break;
		case LED_FLASH_2_2:
			FlhDly = 0xFF00;
		break;
		case LED_FLASH_3_1:
			FlhDly = 0xFFF0;
		break;
		case LED_ON:		//常亮
			FlhDly = 0xFFFF;
		break;	
		default:
			FlhDly = 0xFFFF;
		break;		
	}
	
	if(((uint16_t)1 << FlhFlag) & FlhDly)
	{
		GRES_Run_Ctrl(1);
	}else
	{
		GRES_Run_Ctrl(0);
	}
	
	if(FlhFlag < 15)
	{
		FlhFlag ++;					
	}else
	{
		FlhFlag = 0;
	}				
}


/**
 * @brief  断路器脱扣控制，breaker trip ctrl
 * @param  None
 * @return None
 * @retval None
 */
void BMS_TripCtrl(void)
{
	static u32  s_T_Trip = 0;
	static u8   s8_TripStep = TRIP_IDLE;
	static u8   s_TripCnt = 0;
		
	if(Timer_GetMsDif(s_T_Trip, Timer_GetMs()) < 10) { //10ms
		return;
	}
	s_T_Trip = Timer_GetMs();
	
	g_Data.Sys.aaa[1] = s8_TripStep;
	switch(s8_TripStep)
	{
		
		case TRIP_IDLE:	//空闲
			g_Data.Sys.aaa[0] = g_Data.Flags.InRelayEpoStop;
			if( (g_Data.Flags.InRlyBreakerTrip) || (g_BmsCtrlCtx.FlagsBmsCtrl.setDcBreakerTrip) )
			{
				if((g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH)||(g_Para.basic.breakerPointEn == 0)) //断路器闭合或没有断路器反馈
				{
					TRIP_CTRL(ON);//TRG, trip//脱扣   //断开断路
					//脱扣最长时间80ms,防止脱扣不成功后一直脱扣烧坏管子
					g_BmsCtrlCtx.gbDcbreakerTripCnt = DLY_10MS_8;
					s8_TripStep = TRIP_KEEP;
				}
			}
			break;
		case TRIP_KEEP:	//脱扣保持最小时间//实测50ms左右
			if(g_BmsCtrlCtx.gbDcbreakerTripCnt > 1)//脱口信号最小持续时间= DLY_10MS_8 
			{
				g_BmsCtrlCtx.gbDcbreakerTripCnt -- ;
			}else {
				TRIP_CTRL(OFF);//TRG, trip//脱扣 //清断路器断开控制信号
				g_BmsCtrlCtx.gbDcbreakerTripCnt = 0;//延时计数清零
				s8_TripStep = TRIP_FEED_DETECT;
			}
			break;
		case TRIP_FEED_DETECT://脱扣反馈信号检测
			if((!(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))&&(g_Para.basic.breakerPointEn == 1))
			{
				s_TripCnt = 0;
				s8_TripStep = TRIP_IDLE;
			}else{	
				s_TripCnt++;
				if(s_TripCnt <= 5)
				{
					s8_TripStep = TRIP_INTERVAL;
				}else{
					s_TripCnt = 0;
					s8_TripStep = TRIP_END;
				}
			}
			g_Data.Sys.aaa[2] = s_TripCnt;
			break;
		case TRIP_INTERVAL:	//脱扣动作间隔时间
			g_BmsCtrlCtx.BrkTripDisCnt++;		
			if(g_BmsCtrlCtx.BrkTripDisCnt >= DLY_10MS_1000) {
				g_BmsCtrlCtx.BrkTripDisCnt = 0;
				s8_TripStep = TRIP_IDLE;
			}
			break;
		case TRIP_END:
				
			break;
		default:
			break;
	}
}
