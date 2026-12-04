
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
#include "Alarm.h"
//================================
//与第三层通信使用扩展的CAN-->CAN2
//================================

extern CAN2_RX_QUEUE_T Can2RcvMsg;//can2接收BUF

THIRD_CAN_DATA_T		ThirdTxBuf;
Pcs_THIRD_CAN_ID			PcsCanID;
Pcs_THIRD_CAN_ID			PcsCanID_Rcv;
Ups_THIRD_CAN_ID			UpsCanID;
Ups_THIRD_CAN_ID			UpsCanID_Rcv;
THIRD_CTX_T				g_ThirdCtx;
THIRD_PARALLEL_DATA_T	g_ParallelData;

extern s32 Can2Handle;
//初始化
void THIRD_Init(void)
{
	Can2Handle = CAN_InitCan2((uint32_t)g_Para.basic.CAN_RATE * 1000);	//使用系统参数
	
	PARALLEL_init();
	CanComm_Init();
}

//
void THIRD_Process(void)
{
	switch(g_Para.basic.canProtocol)
	{
		case SCU_PCS:
			CheckPcsComm();
			Pcs_THIRD_Analyse();    //解帧
			PARALLEL_CommTask();//并机通信函数
			THIRD_CycleDeal();	//并机数据周期处理计算
			break;
		case SCU_UPS:
			Ups_THIRD_Analyse(); 
			PARALLEL_CommTask();//并机通信函数
			THIRD_CycleDeal();	//并机数据周期处理计算
			break;
		case KOYOE_PCS:
			KOYOE_CycleDealData();
			KOYOE_CycleSendProc();
			CanSendDeal();
			break;
		case MEGAREVO:
			MEGAREVO_CycleDealData();
			MEGAREVO_CycleSendProc();
			CanSendDeal();
			break;
	}
}

void CheckPcsComm(void)
{
	static u32 s_PcsCommTime = 0;
	if(Timer_GetMsDif(s_PcsCommTime, Timer_GetMs()) >= PCS_ONLINE_CMD_CYCLE)
	{
		s_PcsCommTime = Timer_GetMs();

		g_ThirdCtx.SCUPcsOfflineCnt++;
		if(g_ThirdCtx.SCUPcsOfflineCnt >= PCS_OFFLINE_CNT)//30s
		{
			g_ThirdCtx.SCUPcsOfflineCnt = 0;
			g_ThirdCtx.SCUPcsOfflineFlg = 1;
			g_Data.Flags.PcsConcumeP_Auto = 0;
		}
	
	}
}

//发送函数
bool THIRD_SendPcs(uint8_t Cmd, uint8_t Ptp, uint8_t DestAddr, uint8_t SourAddr, uint8_t Cnt, uint8_t DSeg)
{	
	u8 cmdValid = 1;//1:有效命令；其他：非法命令
	
	PcsCanID.Bits.DataSeg = DSeg;
	PcsCanID.Bits.CNT = Cnt;
	PcsCanID.Bits.SourAddr = SourAddr;
	PcsCanID.Bits.DestAddr = DestAddr;
	PcsCanID.Bits.PTP = Ptp;
	PcsCanID.Bits.Cmd = Cmd;
	
	switch(Cmd)
	{
		case VOLT_CURR_LIMIT_PCS:  
			ThirdTxBuf.Words.Word1 = g_ParallelData.ChgLimitVoltPos;
			ThirdTxBuf.Words.Word2 = g_ParallelData.ChgLimitCurrPos;
			ThirdTxBuf.Words.Word3 = g_ParallelData.DisLimitVoltPos;
			ThirdTxBuf.Words.Word4 = g_ParallelData.DisLimitCurrPos;

			break;
		case SOC_SOH_DATA_PCS:  
			ThirdTxBuf.Words.Word1 = g_ParallelData.SysSocAvg;	//电池正SOC
			ThirdTxBuf.Words.Word2 = g_ParallelData.SysSohAvg;	//电池正SOH
			ThirdTxBuf.Words.Word3 = g_Data.Sys.EstimateDisTime;//电池的后备时间,min
			ThirdTxBuf.Words.Word4 = g_Data.Sys.EnvTempAvg;	//环境温度
			break;
		case VOLT_CURR_DATA_PCS:  

			ThirdTxBuf.Words.Word1 = g_Data.Sys.CoreVoltPos;	//显示主系统的内电压
			if(g_ParallelData.SysDisCurrPos > g_ParallelData.SysChgCurrPos)
			{
				ThirdTxBuf.Words.Word2 = g_ParallelData.SysDisCurrPos - g_ParallelData.SysChgCurrPos ;
			}else
			{
				ThirdTxBuf.Words.Word2 = -(g_ParallelData.SysChgCurrPos  -  g_ParallelData.SysDisCurrPos) ;
			}
			ThirdTxBuf.Words.Word3 = 0;
			ThirdTxBuf.Words.Word4 = 0;
			break;
		case VOLT_CELL_MAX_MIN_PCS:    
			//当前分为电池组和组并联数,当组内并联大于1时,由于位置不好表达,上传0
			if(g_Para.basic.BMS_NUM > 1)
			{
				ThirdTxBuf.Words.Word1 = g_ParallelData.CellMaxVolt;//最高单体电压值
				ThirdTxBuf.Bytes.Byte3 = g_ParallelData.CellMaxPack;//最高单体所在PACK
				ThirdTxBuf.Bytes.Byte4 = g_ParallelData.CellMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_ParallelData.CellMinVolt;//最低单体电压值
				ThirdTxBuf.Bytes.Byte7 = g_ParallelData.CellMinPack;//最低单体所在PACK
				ThirdTxBuf.Bytes.Byte8 = g_ParallelData.CellMinPackNum;
			}else
			{
				ThirdTxBuf.Words.Word1 = g_Data.Sys.CellMax;			//最高单体电压值
				ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.CellMaxPack;
				ThirdTxBuf.Bytes.Byte4 = g_Data.Sys.CellMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_Data.Sys.CellMin;			//最低单体电压值
				ThirdTxBuf.Bytes.Byte7 = g_Data.Sys.CellMinPack;
				ThirdTxBuf.Bytes.Byte8 = g_Data.Sys.CellMinPackNum;
			}
			break;
		case TEMP_CELL_MAX_MIN_PCS:  
			//当前分为电池组和组并联数,当组内并联大于1时,由于位置不好表达,上传0
			if(g_Para.basic.BMS_NUM > 1)
			{
				ThirdTxBuf.Words.Word1 = g_ParallelData.CellMaxTemp;//最高温度值/10
				ThirdTxBuf.Bytes.Byte3 = g_ParallelData.TempMaxPack;//最高温度单体所在PACK
				ThirdTxBuf.Bytes.Byte4 = g_ParallelData.TempMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_ParallelData.CellMinTemp;//最低温度值/10
				ThirdTxBuf.Bytes.Byte7 = g_ParallelData.TempMinPack;//最低温度单体所在PACK
				ThirdTxBuf.Bytes.Byte8 = g_ParallelData.TempMinPackNum;
			}else
			{
				ThirdTxBuf.Words.Word1 = g_Data.Sys.BatMaxTemp;
				ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.MaxTempInPack;
				ThirdTxBuf.Bytes.Byte4 = g_Data.Sys.MaxTempInPackNum;
				ThirdTxBuf.Words.Word3 = g_Data.Sys.BatMinTemp;
				ThirdTxBuf.Bytes.Byte7 = g_Data.Sys.MinTempInPack;
				ThirdTxBuf.Bytes.Byte8 = g_Data.Sys.MinTempInPackNum;
			}
			break;
		case SYS_STATU_PCS:  

			//禁充
			if(g_Data.Sys.CanntChgEn == 0x55) {
				g_ThirdCtx.StopChgAndDis |= 0x0002;		//禁充标志置位
			}else {
				g_ThirdCtx.StopChgAndDis &= ~0x0002;	//禁充标志清零
			}
			//禁放
			g_ThirdCtx.StopChgAndDis &= ~0x0005;
			g_ThirdCtx.StopChgAndDis |= g_Data.Sys.CanntDisEn;

			
			ThirdTxBuf.Bytes.Byte1 = g_Data.Sys.gbBattSta;//系统状态-显示主的
			ThirdTxBuf.Bytes.Byte2 = g_Data.Sys.WorkSta;//0：空，1：开机，2关机--显示主的
			ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.AlarmSta;//0：空，1正常，2告警，3故障--显示主的
			ThirdTxBuf.Bytes.Byte4 = g_ThirdCtx.StopChgAndDis;
			ThirdTxBuf.Bytes.Byte5 = g_Data.Sys.CannotChgReason;
			ThirdTxBuf.Bytes.Byte6 = g_Data.Sys.CannotDisReason;
			ThirdTxBuf.Words.Word4 = 0;
			break;
		case SYS_SOFTVER_PCS:	//软件版本
			ThirdTxBuf.Bytes.Byte1 = CtrlSoftVer[0];
			ThirdTxBuf.Bytes.Byte2 = CtrlSoftVer[1];
			ThirdTxBuf.Bytes.Byte3 = CtrlSoftVer[2];
			ThirdTxBuf.Bytes.Byte4 = CtrlSoftVer[3];
			ThirdTxBuf.Bytes.Byte5 = CtrlSoftVer[4];
			ThirdTxBuf.Bytes.Byte6 = CtrlSoftVer[5];
			ThirdTxBuf.Bytes.Byte7 = CtrlSoftVer[6];
			ThirdTxBuf.Bytes.Byte8 = CtrlSoftVer[7];
			break;
		case ALARM_CODE_PCS:	//告警代码
			ThirdTxBuf.Words.Word1 = ((g_Data.Sys.glExiAlmList>>27) & 0xFFFF);
			ThirdTxBuf.Words.Word2 = ((g_Data.Sys.glExiAlmList>>43) & 0xFFFF);
			ThirdTxBuf.Words.Word3 = ((g_Data.Sys.glExiAlmList>>59) & 0x001F) | ((g_Data.Sys.glExiAlmList2<<5) & 0xFFE0);
			ThirdTxBuf.Words.Word4 = 0;
			break;
		case DEBUG_CODE_PCS:	//调试代码
			ThirdTxBuf.Words.Word1 = (g_Data.Sys.glExiAlmList & 0xFFFF);
			ThirdTxBuf.Words.Word2 = ((g_Data.Sys.glExiAlmList>>16) & 0xFFFF);
			ThirdTxBuf.Words.Word3 = ((g_Data.Sys.glExiAlmList>>32) & 0xFFFF);
			ThirdTxBuf.Words.Word4 = ((g_Data.Sys.glExiAlmList>>48) & 0xFFFF);
			break;
		case CMD_OFF_PCS:
			ThirdTxBuf.Bytes.Byte1 = 0xAC;
			if(g_Data.Sys.CanntDisEn & 0x0004)//禁放2
			{
				if(  g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_F_Dis
				  || g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_F_Dis)
				{
					ThirdTxBuf.Bytes.Byte2 = 1;//UV
				}else {
					ThirdTxBuf.Bytes.Byte2 = 0;
				}
			}else if(g_Data.Sys.CanntDisEn & 0x02)
			{
				if(  g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P1
					|| g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P2
					|| g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P3)
				{
					ThirdTxBuf.Bytes.Byte2 = 2;//OC
				}else{
					ThirdTxBuf.Bytes.Byte2 = 0;//OC
				}
			} 
			else if(g_Data.Sys.CanntDisEn & 0x01)//禁放1
			{
				if(g_ParallelData.Alarm.TempSta.Bit.DisOverTempAlarm)
				{
					ThirdTxBuf.Bytes.Byte2 = 3;//OT
				} else if(g_ParallelData.Alarm.TempSta.Bit.DisUnderTempAlarm)
				{
					ThirdTxBuf.Bytes.Byte2 = 4;//UT
				}else {
					ThirdTxBuf.Bytes.Byte2 = 0;
				}
			}else
			{
				ThirdTxBuf.Bytes.Byte2 = 0;
			}
		
			ThirdTxBuf.Bytes.Byte3 = 0;
			ThirdTxBuf.Bytes.Byte4 = 0;
			ThirdTxBuf.Bytes.Byte5 = 0;
			ThirdTxBuf.Bytes.Byte6 = 0;
			ThirdTxBuf.Bytes.Byte7 = 0;
			ThirdTxBuf.Bytes.Byte8 = 0;
			break;
		case CHG_DISCHG_NUM_PCS:	//充放电次数
			ThirdTxBuf.Words.Word1 = g_Data.Sys.ChgCntTotal;
			ThirdTxBuf.Words.Word2 = g_Data.Sys.DisCntTotal;
			ThirdTxBuf.Bytes.Byte5 = g_Data.Flags.NeedAdSocFlg;
			ThirdTxBuf.Bytes.Byte6 = 0;
			ThirdTxBuf.Words.Word4 = 0;
			break;
		case CHG_DISCHG_POWER_PCS:	//累计充放电电量
			ThirdTxBuf.u32Words.u32Word1 = g_Data.Sys.ChgPowerTotal;
			ThirdTxBuf.u32Words.u32Word2 = g_Data.Sys.DisPowerTotal;
			break;
		default :
			cmdValid = 0;//1:有效命令；其他：非法命令
			break;
	}
	
	//发送
	if(1 == cmdValid) {
		CAN_Send(Can2Handle, PcsCanID.All, ThirdTxBuf.Buf, 8, CAN2_FRAME_FORMAT_PCS);
	}
	
	return TRUE;
}

//发送函数
bool THIRD_SendUps(uint8_t Cmd, uint8_t Ptp, uint8_t DestAddr, uint8_t SourAddr, uint8_t Cnt, uint8_t DSeg)
{	
	u8 cmdValid = 1;//1:有效命令；其他：非法命令
	
	UpsCanID.Bits.DataSeg = DSeg;
	UpsCanID.Bits.CNT = Cnt;
	UpsCanID.Bits.SourAddr = SourAddr;
	UpsCanID.Bits.DestAddr = DestAddr;
	UpsCanID.Bits.PTP = Ptp;
	UpsCanID.Bits.Cmd = Cmd;
	
	switch(Cmd)
	{
		case VOLT_CURR_LIMIT_UPS:
			ThirdTxBuf.Words.Word1 = g_ParallelData.ChgLimitVoltPos;
			ThirdTxBuf.Words.Word2 = g_ParallelData.ChgLimitCurrPos;
			ThirdTxBuf.Words.Word3 = g_ParallelData.ChgLimitVoltNeg;
			ThirdTxBuf.Words.Word4 = g_ParallelData.ChgLimitCurrNeg;	
			break;
		case SOC_SOH_DATA_UPS:
			ThirdTxBuf.Words.Word1 = g_ParallelData.SysSocAvg;	//电池正SOC
			ThirdTxBuf.Words.Word2 = g_ParallelData.SysSohAvg;	//电池正SOH
			ThirdTxBuf.Words.Word3 = g_Data.Sys.EstimateDisTime;//电池的后备时间,min
			ThirdTxBuf.Words.Word4 = g_Data.Sys.EnvTempAvg;	//0
			break;
		case VOLT_CURR_DATA_UPS:

			ThirdTxBuf.Words.Word1 = g_Data.Sys.CoreVoltPos;	//正电池组电压
			ThirdTxBuf.Words.Word2 = g_Data.Sys.CoreVoltNeg;	 //负电池组电压
			if(g_ParallelData.SysDisCurrPos > g_ParallelData.SysChgCurrPos)//20230201, scf.
			{
				ThirdTxBuf.Words.Word3 = g_ParallelData.SysDisCurrPos;
			}else
			{
				ThirdTxBuf.Words.Word3 = -g_ParallelData.SysChgCurrPos;
			}
			if(g_ParallelData.SysDisCurrNeg > g_ParallelData.SysChgCurrNeg)
			{
				ThirdTxBuf.Words.Word4 = g_ParallelData.SysDisCurrNeg;
			}else
			{
				ThirdTxBuf.Words.Word4 = -g_ParallelData.SysChgCurrNeg;
			}

			break;
		case VOLT_CELL_MAX_MIN_UPS:
			//当前分为电池组和组并联数,当组内并联大于1时,由于位置不好表达,上传0
			if(g_Para.basic.BMS_NUM > 1)
			{
				ThirdTxBuf.Words.Word1 = g_ParallelData.CellMaxVolt;//最高单体电压值
				ThirdTxBuf.Bytes.Byte3 = g_ParallelData.CellMaxPack;//最高单体所在PACK
				ThirdTxBuf.Bytes.Byte4 = g_ParallelData.CellMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_ParallelData.CellMinVolt;//最低单体电压值
				ThirdTxBuf.Bytes.Byte7 = g_ParallelData.CellMinPack;//最低单体所在PACK
				ThirdTxBuf.Bytes.Byte8 = g_ParallelData.CellMinPackNum;
			}else
			{
				ThirdTxBuf.Words.Word1 = g_Data.Sys.CellMax;			//最高单体电压值
				ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.CellMaxPack;
				ThirdTxBuf.Bytes.Byte4 = g_Data.Sys.CellMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_Data.Sys.CellMin;			//最低单体电压值
				ThirdTxBuf.Bytes.Byte7 = g_Data.Sys.CellMinPack;
				ThirdTxBuf.Bytes.Byte8 = g_Data.Sys.CellMinPackNum;
			}
			break;
		case TEMP_CELL_MAX_MIN_UPS:
			//当前分为电池组和组并联数,当组内并联大于1时,由于位置不好表达,上传0
			if(g_Para.basic.BMS_NUM > 1)
			{
				ThirdTxBuf.Words.Word1 = g_ParallelData.CellMaxTemp;//最高温度值/10
				ThirdTxBuf.Bytes.Byte3 = g_ParallelData.TempMaxPack;//最高温度单体所在PACK
				ThirdTxBuf.Bytes.Byte4 = g_ParallelData.TempMaxPackNum;
				ThirdTxBuf.Words.Word3 = g_ParallelData.CellMinTemp;//最低温度值/10
				ThirdTxBuf.Bytes.Byte7 = g_ParallelData.TempMinPack;//最低温度单体所在PACK
				ThirdTxBuf.Bytes.Byte8 = g_ParallelData.TempMinPackNum;
			}else
			{
				ThirdTxBuf.Words.Word1 = g_Data.Sys.BatMaxTemp;
				ThirdTxBuf.Bytes.Byte3 = g_Data.Sys.MaxTempInPack;
				ThirdTxBuf.Bytes.Byte4 = g_Data.Sys.MaxTempInPackNum;
				ThirdTxBuf.Words.Word3 = g_Data.Sys.BatMinTemp;
				ThirdTxBuf.Bytes.Byte7 = g_Data.Sys.MinTempInPack;
				ThirdTxBuf.Bytes.Byte8 = g_Data.Sys.MinTempInPackNum;
			}
			break;
		case SYS_STATU_UPS:

			ThirdTxBuf.Bytes.Byte1 = g_ThirdCtx.AlarmStatus;//g_Data.Sys.gbBattSta;//系统状态	
			ThirdTxBuf.Bytes.Byte2 = g_ThirdCtx.BmsAlarm.All;//g_Data.Sys.WorkSta;//0：空，1：开机，2关机
			ThirdTxBuf.Bytes.Byte3 = 0;
			ThirdTxBuf.Bytes.Byte4 = 0;
			ThirdTxBuf.Words.Word3 = 0;
			ThirdTxBuf.Words.Word4 = 0;
			break;
		case CMD_UPS_OFF_UPS:
			ThirdTxBuf.Bytes.Byte1 = 0xAC;
			//关机原因
//			if(g_Data.Sys.CanntChgEn == 0x55)//禁充
//			{
//				if((g_ParallelData.Alarm.VoltSta.Bit.Cell_OV_F_Chg)
//				|| (g_ParallelData.Alarm.VoltSta.Bit.Bat_OV_F_Chg) )
//				{
//					ThirdTxBuf.Bytes.Byte2 = 5;//OV
//				}else if(g_ParallelData.Alarm.TempSta.Bit.ChgOverTempAlarm)
//				{
//					ThirdTxBuf.Bytes.Byte2 = 3;//OT
//				}else if(g_ParallelData.Alarm.TempSta.Bit.ChgUnderTempAlarm)
//				{
//					ThirdTxBuf.Bytes.Byte2 = 4;//UT
//				}else if(  (g_ParallelData.Alarm.CurrSta.Bit.Chg_OC_P1)
//						|| (g_ParallelData.Alarm.CurrSta.Bit.Chg_OC_P2)
//						|| (g_ParallelData.Alarm.CurrSta.Bit.Chg_OC_P3) )
//				{
//					ThirdTxBuf.Bytes.Byte2 = 2;//OC
//				}else if(g_Data.Sys.PackCommErrAlm)
//				{
//					ThirdTxBuf.Bytes.Byte2 = 6;//Comm error
//				} else {
//					ThirdTxBuf.Bytes.Byte2 = 0;
//				}
//			} else 
			if(g_Data.Sys.CanntDisEn & 0x0004)//禁放2
			{
				if(  g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_F_Dis
				  || g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_F_Dis)
				{
					ThirdTxBuf.Bytes.Byte2 = 1;//UV
				}else if(  g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P1
						|| g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P2
						|| g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P3)
				{
					ThirdTxBuf.Bytes.Byte2 = 2;//OC
				}else {
					ThirdTxBuf.Bytes.Byte2 = 0;
				}
			} else if(g_Data.Sys.CanntDisEn & 0x0001)//禁放1
			{
				if(g_ParallelData.Alarm.TempSta.Bit.DisOverTempAlarm)
				{
					ThirdTxBuf.Bytes.Byte2 = 3;//OT
				} else if(g_ParallelData.Alarm.TempSta.Bit.DisUnderTempAlarm)
				{
					ThirdTxBuf.Bytes.Byte2 = 4;//UT
				}else {
					ThirdTxBuf.Bytes.Byte2 = 0;
				}
			} else {
				ThirdTxBuf.Bytes.Byte2 = 0;
			}
		
			ThirdTxBuf.Bytes.Byte3 = 0;
			ThirdTxBuf.Bytes.Byte4 = 0;
			ThirdTxBuf.Bytes.Byte5 = 0;
			ThirdTxBuf.Bytes.Byte6 = 0;
			ThirdTxBuf.Bytes.Byte7 = 0;
			ThirdTxBuf.Bytes.Byte8 = 0;
			break;
		default :
			cmdValid = 0;//1:有效命令；其他：非法命令
			break;
	}
	
	//发送
	if(1 == cmdValid) {
		CAN_Send(Can2Handle, UpsCanID.All, ThirdTxBuf.Buf, 8, CAN2_FRAME_FORMAT_UPS);
	}
	
	return TRUE;
}


//并机电池通信在线数量
uint8_t fnParallelOnlineNum(void)
{
	uint8_t byI=0,m=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			m++;		
		}	
	}
	
	return m;
}

//并机电池可放电在线数量
uint8_t fnParallelCanDisBatNum(void)
{
	uint8_t byI=0, m=0;
	g_ParallelData.Alarm.OtherSta.Bit.CannotDisChg = 0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.OtherSta.Bit.CannotDisChg == 0)
			{
				m++;
			}else
			{
				g_ParallelData.Alarm.OtherSta.Bit.CannotDisChg |= g_BmsParallData[byI].Alarm.OtherSta.Bit.CannotDisChg;
			}
		}	
	}
	
	return m;
}

//并机电池可充电在线数量
uint8_t fnParallelCanChgBatNum(void)
{
	uint8_t byI=0, m=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			//禁充标志位-处于不能充电的模式时,禁充标志置位
			if(!g_BmsParallData[byI].Alarm.OtherSta.Bit.CannotChg)
			{
				m++;
			}
		}	
	}
	
	return m;
}

//并机电池可放电电池不能再放电了(有欠压预警,过流，过温预警,低温预警)
bool fnParallelCanDisBatCantDis(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if((g_BmsParallData[byI].WorkMode == ALONE_MODE)
			|| (g_BmsParallData[byI].WorkMode == CHARGE_MODE)
			|| (g_BmsParallData[byI].WorkMode == DISCHG_MODE)
			|| (g_BmsParallData[byI].WorkMode == WAIT_DIS_MODE))
			{
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_F_Dis	//Cell_UV_P
				|| g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_F_Dis	//Bat_UV_P
				|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P1
				|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P2
				|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P3
				|| g_BmsParallData[byI].Alarm.TempSta.Bit.DisOverTempAlarm
				|| g_BmsParallData[byI].Alarm.TempSta.Bit.DisUnderTempAlarm)
				{
					if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_F_Dis)	//Cell_UV_P
					{
						g_Data.Sys.BmsReqOffReason = CELL_UV_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_F_Dis)	//Bat_UV_P
					{
						g_Data.Sys.BmsReqOffReason = BATT_UV_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P1)
					{
						g_Data.Sys.BmsReqOffReason = OC_P1_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P2)
					{
						g_Data.Sys.BmsReqOffReason = OC_P2_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P3)
					{
						g_Data.Sys.BmsReqOffReason = OC_P3_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.TempSta.Bit.DisOverTempAlarm)
					{
						g_Data.Sys.BmsReqOffReason = OT_ALM_REQ_OFF;
					}else if(g_BmsParallData[byI].Alarm.TempSta.Bit.DisUnderTempAlarm)
					{
						g_Data.Sys.BmsReqOffReason = UT_ALM_REQ_OFF;
					}
					return TRUE;
				}
			}
		}	
	}
	
	return FALSE;
}

//并机电池总放电电流
uint16_t fnParallelBatTotalDisCurr(void)
{
	uint8_t byI=0;
	uint16_t Poscurr=0, Negcurr=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			Poscurr += g_BmsParallData[byI].DisCurrPos;
			Negcurr += g_BmsParallData[byI].DisCurrNeg;
		}	
	}

	return Max2(Poscurr, Negcurr);
}

//并机电池总充电电流
uint16_t fnParallelBatTotalChgCurr(void)
{
	uint8_t byI=0;
	uint16_t Poscurr=0, Negcurr=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			Poscurr += g_BmsParallData[byI].ChgCurrPos;
			Negcurr += g_BmsParallData[byI].ChgCurrNeg;
		}	
	}

	return Max2(Poscurr, Negcurr);
}

//并联电池不可以减少并机个数并继续放电
bool fnParallelBattContinueDis(void)
{
	if(fnParallelCanDisBatNum() >= 2)
	{
		//总放电电流是否大于((当前放电电池柜数量-1)*放电过流保护值)
		if(fnParallelBatTotalDisCurr() > ((uint32_t)g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH * (fnParallelCanDisBatNum()-1)))
		{
			return TRUE;
		}
	}else if(fnParallelCanDisBatNum() >= 1)
	{
		//总放电电流是否大于((当前放电电池柜数量-1)*放电过流保护值)
		if(fnParallelBatTotalDisCurr() > ((uint32_t)g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))
		{
			return TRUE;
		}
	}else {
		return TRUE;
	}
	
	return FALSE;
}

//并联电池过压告警
bool fnParallelBatCellOverVolt(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_HV_P)
			{
				return TRUE;
			}
		}
	}

	return FALSE;
}

//并联电池欠压告警
bool fnParallelBatCellUnderVolt(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_LV_P)
			{
				return TRUE;
			}
		}	
	}

	return FALSE;
}

//并联电池充电过流告警
bool fnParallelBatChgOverCurr(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Chg_OC_A)
			{
				return TRUE;
			}
		}	
	}

	return FALSE;
}

//并联电池放电过流告警
bool fnParallelBatDisOverCurr(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_A)
			{
				return TRUE;
			}
		}	
	}

	return FALSE;
}

//并联电池任一不能充电(除自己外)
bool fnParallelAnyBatCantChg(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(byI == g_Para.basic.SYS_ID)
			{
				//不判断自己的状态
			}else
			{
				if((g_BmsParallData[byI].WorkMode == POWERON_MODE)
				|| (g_BmsParallData[byI].WorkMode == STANDBY_MODE)
				|| (g_BmsParallData[byI].WorkMode == WAIT_DIS_MODE)
				|| (g_BmsParallData[byI].WorkMode == LOCK_MODE)
				)
				{
					return TRUE;
				}			
			}
		}	
	}

	return FALSE;
}

//并联电池任一不能放电(除自己外)
bool fnParallelAnyBatCantDis(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(byI == g_Para.basic.SYS_ID)
			{
				//不判断自己的状态
			}else
			{
				if((g_BmsParallData[byI].WorkMode == POWERON_MODE)
				|| (g_BmsParallData[byI].WorkMode == STANDBY_MODE)
				|| (g_BmsParallData[byI].WorkMode == WAIT_CHG_MODE)
				|| (g_BmsParallData[byI].WorkMode == LOCK_MODE)
				)
				{
					return TRUE;
				}			
			}			
		}	
	}

	return FALSE;
}

//并联电池任一转锁定(除自己外)
bool fnParallelAnyBatToLock(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))  //通信正常
		{
			if(byI == g_Para.basic.SYS_ID)
			{
				//不判断自己的状态
			}else
			{
				if(g_BmsParallData[byI].WorkMode == LOCK_MODE)
				{
					return TRUE;
				}			
			}
		}	
	}

	return FALSE;
}
//CAN3周期数据和发送处理
void THIRD_CycleDeal(void)
{
	int byI=0,byK=0;
	u16 CellVoltMax=0, CellVoltMin=0, SysSoc=0, SysSoh=0;
	s16 CellTempMax=0, CellTempMin=0;
	u16 ChgLimitVoltPos=0, ChgLimitVoltNeg=0, ChgLimitCurrPos=0, ChgLimitCurrNeg=0;
	u16 DisLimitVoltPos=0, DisLimitVoltNeg=0, DisLimitCurrPos=0, DisLimitCurrNeg=0;
	u16 ChgCurrPos=0, ChgCurrNeg=0, DisCurrPos=0, DisCurrNeg=0;
	
	u16 CellMaxPack;	//最高单体所在PACK
	u16 CellMaxPackNum; //最高单体编号
	u16 CellMinPack;	//最低单体所在PACK
	u16 CellMinPackNum; //最低单体编号
	
	u16 TempMaxPack;   	//最高温度单体所在PACK
	u16 TempMaxPackNum; //最高温度单体编号
	u16 TempMinPack;   	//最低温度单体所在PACK
	u16 TempMinPackNum; //最低温度单体编号
	
	if(Timer_GetMsDif(g_ThirdCtx.SendIntevalTim, Timer_GetMs()) >= 100)	//100ms
	{
		g_ThirdCtx.SendIntevalTim = Timer_GetMs();

		//每10秒将标志计数清零一次
		if(g_BmsCtrlCtx.setBMSForceOutputTimeOut)
		{
			g_BmsCtrlCtx.setBMSForceOutputTimeOut --;
		}else
		{
								//超时计数赋值
			g_BmsCtrlCtx.setBMSForceOutputTimeOut = 100;
					
			g_BmsCtrlCtx.setBMSForceOutputCnt = 0;
		}
		
		
		//主动上报关机
////		if(g_Para.basic.SYS_ID == 1)	//只有1号地址模块上报EOD关机
		{
			if(g_ThirdCtx.CmdUpsOffFlag)	//上报关机
			{
				if(g_ThirdCtx.CmdUpsOffCnt < 10)
				{
					g_ThirdCtx.CmdUpsOffCnt ++;
					g_Data.Sys.CmdOffPCSFlag = 0xAA;
					//发送数据帧
					if(g_Para.basic.canProtocol == SCU_PCS)
					{
						THIRD_SendPcs(CMD_OFF_PCS, 1, g_ThirdCtx.CmdUpsOffUpsAddr, g_Para.basic.SYS_ID, 0, 0);
					}else if(g_Para.basic.canProtocol == SCU_UPS){
						THIRD_SendUps(CMD_UPS_OFF_UPS, 1, g_ThirdCtx.CmdUpsOffUpsAddr, g_Para.basic.SYS_ID, 0, 0);
					}
					
				}else
				{
					fnWarnRecStore(REQUEST_SHUTDOWN, g_Data.Sys.BmsReqOffReason);
					g_Data.Sys.CmdOffPCSFlag = 0x00;
					g_ThirdCtx.CmdUpsOffCnt = 0;
					g_ThirdCtx.CmdUpsOffFlag = 0;
				}
			}
		}

		//并机告警状态
		if(g_ParallelData.SysSocAvg < g_Para.basic.SOC_TOO_LOW)
		{
			g_ThirdCtx.AlarmStatus = 4;//SOC过低
		}else if(g_BmsParallDeal.ParallCommOnlineAlm)
		{
			g_ThirdCtx.AlarmStatus = 3;//并机通信异常
		}else if(g_BmsParallDeal.ParallAddrCOnflictAlm)
		{
			g_ThirdCtx.AlarmStatus = 2;//并机地址冲突
		}else
		{
			g_ThirdCtx.AlarmStatus = 0;
		}

		//并机告警位
		//电池欠压告警
		if(fnParallelBatCellUnderVolt())
		{
			g_ThirdCtx.BmsAlarm.Bits.BattUnderVolt = 1;
		}else
		{
			g_ThirdCtx.BmsAlarm.Bits.BattUnderVolt = 0;
		}
		//电池过压告警
		if(fnParallelBatCellOverVolt())
		{
			g_ThirdCtx.BmsAlarm.Bits.BattOverVolt = 1;
		}else
		{
			g_ThirdCtx.BmsAlarm.Bits.BattOverVolt = 0;
		}
		//电池充电过流预警
		if(fnParallelBatChgOverCurr())
		{
			g_ThirdCtx.BmsAlarm.Bits.BattChgCurrOver = 1;
		}else
		{
			g_ThirdCtx.BmsAlarm.Bits.BattChgCurrOver = 0;
		}
		//电池放电过流预警
		if(fnParallelBatDisOverCurr())
		{
			g_ThirdCtx.BmsAlarm.Bits.BattDisCurrOver = 1;
		}else
		{
			g_ThirdCtx.BmsAlarm.Bits.BattDisCurrOver = 0;
		}
		
		//并机模式时
		if(g_Para.basic.WORK_MODE == 1)
		{
			byK = 1;
			for(byI=1; byI<=g_Para.basic.BMS_NUM; byI++)
			{
				if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((u32)1 << byI)))
				{
					if(byK == 1)
					{
						byK = 0;
						
						CellVoltMax = g_BmsParallData[byI].SysCellMaxVolt;
						CellVoltMin = g_BmsParallData[byI].SysCellMinVolt;
						CellTempMax = g_BmsParallData[byI].SysBatMaxTemp;
						CellTempMin = g_BmsParallData[byI].SysBatMinTemp;
						
						CellMaxPack 	= g_BmsParallData[byI].CellMaxPack;//最高单体所在PACK
						CellMaxPackNum 	= g_BmsParallData[byI].CellMaxPackNum;
						CellMinPack 	= g_BmsParallData[byI].CellMinPack;//最低单体所在PACK
						CellMinPackNum 	= g_BmsParallData[byI].CellMinPackNum;
						
						TempMaxPack 	= g_BmsParallData[byI].TempMaxPack;//最高温度单体所在PACK
						TempMaxPackNum 	= g_BmsParallData[byI].TempMaxPackNum;
						TempMinPack 	= g_BmsParallData[byI].TempMinPack;//最低温度单体所在PACK
						TempMinPackNum 	= g_BmsParallData[byI].TempMinPackNum;

						ChgLimitVoltPos = g_BmsParallData[byI].ChgVoltLimitPos;
						ChgLimitVoltNeg = g_BmsParallData[byI].ChgVoltLimitNeg;
						
						DisLimitVoltPos = g_BmsParallData[byI].DisVoltLimitPos;
						DisLimitVoltNeg = g_BmsParallData[byI].DisVoltLimitNeg;
						
					}else
					{
						//计算单体电压最大值
						if(CellVoltMax < g_BmsParallData[byI].SysCellMaxVolt)
						{
							CellVoltMax = g_BmsParallData[byI].SysCellMaxVolt;
							//最高单体所在PACK
							CellMaxPack 	= g_BmsParallData[byI].CellMaxPack + (byI-1)*g_Para.basic.packNum;
							CellMaxPackNum 	= g_BmsParallData[byI].CellMaxPackNum;
						}
						
						//计算单体电压最小值
						if(CellVoltMin > g_BmsParallData[byI].SysCellMinVolt)
						{
							CellVoltMin = g_BmsParallData[byI].SysCellMinVolt;
							//最低单体所在PACK
							CellMinPack 	= g_BmsParallData[byI].CellMinPack + (byI-1)*g_Para.basic.packNum;
							CellMinPackNum 	= g_BmsParallData[byI].CellMinPackNum;
						}
						
						//计算单体温度最大值
						if(CellTempMax < g_BmsParallData[byI].SysBatMaxTemp)
						{
							CellTempMax = g_BmsParallData[byI].SysBatMaxTemp;
							//最高温度单体所在PAC
							TempMaxPack 	= g_BmsParallData[byI].TempMaxPack + (byI-1)*g_Para.basic.packNum;
							TempMaxPackNum 	= g_BmsParallData[byI].TempMaxPackNum;
						}

						//计算单体温度最小值
						if(CellTempMin > g_BmsParallData[byI].SysBatMinTemp)
						{
							CellTempMin = g_BmsParallData[byI].SysBatMinTemp;
							//最低温度单体所在PACK
							TempMinPack 	= g_BmsParallData[byI].TempMinPack + (byI-1)*g_Para.basic.packNum;
							TempMinPackNum 	= g_BmsParallData[byI].TempMinPackNum;
						}	

						//充电限压+(取最大值)
						if(ChgLimitVoltPos < g_BmsParallData[byI].ChgVoltLimitPos)
						{
							ChgLimitVoltPos = g_BmsParallData[byI].ChgVoltLimitPos;
						}
						
						//充电限压-(取最大值)
						if(ChgLimitVoltNeg < g_BmsParallData[byI].ChgVoltLimitNeg)
						{
							ChgLimitVoltNeg = g_BmsParallData[byI].ChgVoltLimitNeg;
						}
							

						//放电限压+(取最大值)
						if(DisLimitVoltPos < g_BmsParallData[byI].DisVoltLimitPos)
						{
							DisLimitVoltPos = g_BmsParallData[byI].DisVoltLimitPos;
						}
						
						//放电限压-(取最大值)
						if(DisLimitVoltNeg < g_BmsParallData[byI].DisVoltLimitNeg)
						{
							DisLimitVoltNeg = g_BmsParallData[byI].DisVoltLimitNeg;
						}
						
					}
				}else
				{
					//在此处清除并机数据
					memset((u8*)&g_BmsParallData[byI].SysCellMaxVolt,0,sizeof(BMS_PARALL_DATA));
				}
				
				SysSoc += g_BmsParallData[byI].SysSoc;
				SysSoh += g_BmsParallData[byI].SysSoh;
				
				ChgCurrPos += g_BmsParallData[byI].ChgCurrPos;
				ChgCurrNeg += g_BmsParallData[byI].ChgCurrNeg;
				DisCurrPos += g_BmsParallData[byI].DisCurrPos;
				DisCurrNeg += g_BmsParallData[byI].DisCurrNeg;
				
				ChgLimitCurrPos += g_BmsParallData[byI].ChgCurrLimitPos;
				ChgLimitCurrNeg += g_BmsParallData[byI].ChgCurrLimitNeg;
				DisLimitCurrPos += g_BmsParallData[byI].DisCurrLimitPos;
				DisLimitCurrNeg += g_BmsParallData[byI].DisCurrLimitNeg;
			}
			//电流累加
			g_ParallelData.SysChgCurrPos = ChgCurrPos;
			g_ParallelData.SysChgCurrNeg = ChgCurrNeg;
			g_ParallelData.SysDisCurrPos = DisCurrPos;
			g_ParallelData.SysDisCurrNeg = DisCurrNeg;
			
			if(g_ParallelData.SysDisCurrPos > g_ParallelData.SysChgCurrPos)//20230201, scf.
			{
				g_ParallelData.DisAndChgCurrPos = g_ParallelData.SysDisCurrPos;
			}else
			{
				g_ParallelData.DisAndChgCurrPos = -g_ParallelData.SysChgCurrPos;
			}
			if(g_ParallelData.SysDisCurrNeg > g_ParallelData.SysChgCurrNeg)
			{
				g_ParallelData.DisAndChgCurrNeg = g_ParallelData.SysDisCurrNeg;
			}else
			{
				g_ParallelData.DisAndChgCurrNeg = -g_ParallelData.SysChgCurrNeg;
			}
						
			//最高最低电压温度
			g_ParallelData.CellMaxVolt = CellVoltMax;
			g_ParallelData.CellMinVolt = CellVoltMin;
			g_ParallelData.CellMaxTemp = CellTempMax;
			g_ParallelData.CellMinTemp = CellTempMin;
			
			g_ParallelData.CellMaxPack 		= CellMaxPack;	  //最高单体所在PACK
			g_ParallelData.CellMaxPackNum 	= CellMaxPackNum; //最高单体编号
			g_ParallelData.CellMinPack 		= CellMinPack;	  //最低单体所在PACK
			g_ParallelData.CellMinPackNum	= CellMinPackNum; //最低单体编号
			
			g_ParallelData.TempMaxPack 		= TempMaxPack;    //最高温度单体所在PACK
			g_ParallelData.TempMaxPackNum 	= TempMaxPackNum; //最高温度单体编号
			g_ParallelData.TempMinPack 		= TempMinPack;    //最低温度单体所在PACK
			g_ParallelData.TempMinPackNum 	= TempMinPackNum; //最低温度单体编号
			
			//计算平均SOC
			if(fnParallelOnlineNum() > 0)
			{
				g_ParallelData.SysSocAvg = SysSoc / fnParallelOnlineNum();
				g_ParallelData.SysSohAvg = SysSoh / fnParallelOnlineNum();
			}else
			{
				g_ParallelData.SysSocAvg = 0;
				g_ParallelData.SysSohAvg = 0;
			}

			//充电限制
			g_ParallelData.ChgLimitVoltPos = ChgLimitVoltPos;
			g_ParallelData.ChgLimitVoltNeg = ChgLimitVoltNeg;
			g_ParallelData.ChgLimitCurrPos = ChgLimitCurrPos;// * fnParallelCanChgBatNum();
			g_ParallelData.ChgLimitCurrNeg = ChgLimitCurrNeg;// * fnParallelCanChgBatNum();				
			
			//放电限制
			g_ParallelData.DisLimitVoltPos = DisLimitVoltPos;
			g_ParallelData.DisLimitVoltNeg = DisLimitVoltNeg;
			g_ParallelData.DisLimitCurrPos = DisLimitCurrPos;// * fnParallelCanDisBatNum();
			g_ParallelData.DisLimitCurrNeg = DisLimitCurrNeg;// * fnParallelCanDisBatNum();
			
			//并机时，禁放标志 清零判断
			if(fnParallel_F_Dis_Status() == 0)
			{
				//单体欠压告警/总欠压告警/放电过流/放电低温/放电高温
				g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_F_Dis = 0;
				g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_F_Dis = 0;
				g_ParallelData.Alarm.TempSta.Bit.DisOverTempAlarm = 0;
				g_ParallelData.Alarm.TempSta.Bit.DisUnderTempAlarm = 0;
				g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P1 = 0;
				g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P2 = 0;
				g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P3 = 0;
			}
			
			//并机时，禁充标志 清零判断
			if(fnParallel_F_Chg_Status() == 0)
			{
				//禁充标志位-处于不能充电的模式时,禁充标志置位
				g_ParallelData.Alarm.VoltSta.Bit.Cell_HV_P = 0;
				g_ParallelData.Alarm.VoltSta.Bit.Bat_HV_P = 0;
				g_ParallelData.Alarm.TempSta.Bit.ChgOverTempAlarm = 0;
				g_ParallelData.Alarm.TempSta.Bit.ChgUnderTempAlarm = 0;
			}
			
			//并机时，放电截止 清零
			if(fnParallel_UV_P_Status() == 0)
			{
				g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_P = 0;
				g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_P = 0;
			}
			
			fnParallel_F_Dis_Set();//禁放置位
			fnParallel_UV_P_Set();//放电截止 置位
			
			//电池上报UPS关机
			if(g_ThirdCtx.CmdUpsOffAlylize == 0)//0(开启 检测关机条件)
			{				
				//并机可放电电池柜出现不能再继续放电的 && 并联电池不可以减少并机个数继续放电
				if(g_Para.basic.CenterLine)//双边	
				{
					if(fnParallelCanDisBatCantDis() && fnParallelBattContinueDis())
					{
						g_ThirdCtx.CmdUpsOffFlag = 1;
						g_ThirdCtx.CmdUpsOffAlylize = 1;
//						fnWarnRecStore(REQUEST_SHUTDOWN, g_Data.Sys.BmsReqOffReason);
					}
				}else{
					if( (g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_P == 1)
					||(g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_P == 1)
					)
					{
						
						g_ThirdCtx.CmdUpsOffFlag = 1;
						g_ThirdCtx.CmdUpsOffAlylize = 1;
						if(g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_P)
						{
							g_Data.Sys.BmsReqOffReason = CELL_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, CELL_UV_REQ_OFF);
						}else if(g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_P)
						{
							g_Data.Sys.BmsReqOffReason = BATT_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, BATT_UV_REQ_OFF);
						}
					}
				}
			}else
			{
				//并机总电流小于 A,清除这个标志,总电流小于 A表示UPS已经关机了
				//0时，检测关机条件(电流没有减小，或者又开始充放电后，清零(开启 检测关机条件) )
				if(fnParallelBatTotalDisCurr() > (g_Para.basic.BAT_AH >> 1))////(g_Para.basic.OVER_CURR_DC * g_Para.basic.BAT_AH))
				{
					g_ThirdCtx.CmdUpsOffAlylize = 0;
					g_Data.Sys.BmsReqOffReason = 0;
				}
			}
		}else
		{
			//单机模式直接使用自己的值
			g_ParallelData.SysChgCurrPos = g_Data.Sys.ChgCurrPos;
			g_ParallelData.SysChgCurrNeg = g_Data.Sys.ChgCurrNeg;
			g_ParallelData.SysDisCurrPos = g_Data.Sys.DisChgCurrPos;
			g_ParallelData.SysDisCurrNeg = g_Data.Sys.DisChgCurrNeg;			
			
			g_ParallelData.CellMaxVolt = g_Data.Sys.CellMax;
			g_ParallelData.CellMinVolt = g_Data.Sys.CellMin;
			g_ParallelData.CellMaxTemp = g_Data.Sys.BatMaxTemp;
			g_ParallelData.CellMinTemp = g_Data.Sys.BatMinTemp;
			
			g_ParallelData.SysSocAvg = g_Data.Sys.SocPos;
			g_ParallelData.SysSohAvg = g_Data.Sys.SohPos;
			
			//充电限制
			g_ParallelData.ChgLimitVoltPos = g_Data.Sys.ChgLimitVoltPos;
			g_ParallelData.ChgLimitVoltNeg = g_Data.Sys.ChgLimitVoltNeg;
			g_ParallelData.ChgLimitCurrPos = g_Data.Sys.ChgLimitCurrPos;
			g_ParallelData.ChgLimitCurrNeg = g_Data.Sys.ChgLimitCurrNeg;
			
			//放电限制
			g_ParallelData.DisLimitVoltPos = g_Data.Sys.DisLimitVoltPos;
			g_ParallelData.DisLimitVoltNeg = g_Data.Sys.DisLimitVoltNeg;
			g_ParallelData.DisLimitCurrPos = g_Data.Sys.DisLimitCurrPos;
			g_ParallelData.DisLimitCurrNeg = g_Data.Sys.DisLimitCurrNeg;
			
			g_ParallelData.Alarm.VoltSta.All = g_Data.Sys.BattAlarmSta.VoltSta.All;
			g_ParallelData.Alarm.CurrSta.All = g_Data.Sys.BattAlarmSta.CurrSta.All;
			g_ParallelData.Alarm.TempSta.All = g_Data.Sys.BattAlarmSta.TempSta.All;
			g_ParallelData.Alarm.OtherSta.All = g_Data.Sys.BattAlarmSta.OtherSta.All;
			
			//电池上报UPS关机
			if(g_ThirdCtx.CmdUpsOffAlylize == 0)//0(开启 检测关机条件)
			{
				if(g_Para.basic.CenterLine)//双边	
				{
					//欠压告警/总欠压告警/放电过流/放电低温/放电高温
					if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis   //
					|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis    //
					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm
					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
					{
						g_ThirdCtx.CmdUpsOffFlag = 1;
						g_ThirdCtx.CmdUpsOffAlylize = 1;
						if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)     //
						{
							g_Data.Sys.BmsReqOffReason = CELL_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, CELL_UV_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis)      //
						{
							g_Data.Sys.BmsReqOffReason = BATT_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, BATT_UV_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm)
						{
							g_Data.Sys.BmsReqOffReason = OT_ALM_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OT_ALM_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)
						{
							g_Data.Sys.BmsReqOffReason = UT_ALM_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, UT_ALM_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1)
						{
							g_Data.Sys.BmsReqOffReason = OC_P1_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P1_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2)
						{
							g_Data.Sys.BmsReqOffReason = OC_P2_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P2_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
						{
							g_Data.Sys.BmsReqOffReason = OC_P3_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P3_REQ_OFF);
						}
					}
				}else{//单边
					//单体欠压告警/总欠压告警/放电过流/放电低温/放电高温
					if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P     //
					|| g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P      //
					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm
					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2
					|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3
					)
					{
						g_ThirdCtx.CmdUpsOffFlag = 1;
						g_ThirdCtx.CmdUpsOffAlylize = 1;
						if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_P)     //
						{
							g_Data.Sys.BmsReqOffReason = CELL_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, CELL_UV_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_P)      //
						{
							g_Data.Sys.BmsReqOffReason = BATT_UV_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, BATT_UV_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempAlarm)
						{
							g_Data.Sys.BmsReqOffReason = OT_ALM_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OT_ALM_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.TempSta.Bit.DisUnderTempAlarm)
						{
							g_Data.Sys.BmsReqOffReason = UT_ALM_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, UT_ALM_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1)
						{
							g_Data.Sys.BmsReqOffReason = OC_P1_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P1_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2)
						{
							g_Data.Sys.BmsReqOffReason = OC_P2_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P2_REQ_OFF);
						}else if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
						{
							g_Data.Sys.BmsReqOffReason = OC_P3_REQ_OFF;
//							fnWarnRecStore(REQUEST_SHUTDOWN, OC_P3_REQ_OFF);
						}
					}
				}
				
//				if(CHARGE_MODE == g_Data.Sys.gbBattSta){
//					//禁充标志位-处于不能充电的模式时,禁充标志置位
//					if((g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P)	//Cell_OV_F_Chg)
//					|| (g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P)	//Bat_OV_F_Chg)
//					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm
//					|| g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgUnderTempAlarm
////					|| (g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P1)
////					|| (g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P2)
////					|| (g_Data.Sys.BattAlarmSta.CurrSta.Bit.Chg_OC_P3)
////					|| (g_Data.Sys.PackCommErrAlm) 
//					)
//					{
//						g_ThirdCtx.CmdUpsOffFlag = 1;
//						g_ThirdCtx.CmdUpsOffAlylize = 1;
//					}
//				}
			}else
			{
				//电流小于0.05C表示UPS已经停止放电
				if(g_Para.basic.CenterLine)
				{
					if(Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg) > (g_Para.basic.BAT_AH >> 1))
					{
						//0时，检测关机条件(电流没有减小，或者又开始充放电后，清零(开启 检测关机条件) )
						g_ThirdCtx.CmdUpsOffAlylize = 0;
						g_Data.Sys.BmsReqOffReason = 0;
					}
				}else{
					if(g_Data.Sys.DisChgCurrPos > (g_Para.basic.BAT_AH >> 1))	
					{
						//0时，检测关机条件(电流没有减小，或者又开始充放电后，清零(开启 检测关机条件) )
						g_ThirdCtx.CmdUpsOffAlylize = 0;
						g_Data.Sys.BmsReqOffReason = 0;
					}	
				}
			}
		}
	}
}

//CAN3接收解析并发送
//pcs协议
void Pcs_THIRD_Analyse(void)
{
//	u8 RecDestAdr, RecSourAdr, RecCmd;
//	u8 SIDH, SIDL, EID8, EID0;
//	u32 Id;
	u16 TurnOffValue;
	u8 SCUPcsOnlineNum = 0;
	
	if(Can2RcvMsg.Nums)
	{
		PcsCanID_Rcv.All = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Id.ExtId;
		
		if(   (g_Para.basic.WORK_MODE == 1)
		   && ((PcsCanID_Rcv.Bits.Cmd >= PARALL_CMD_CELL_TEMP) && (PcsCanID_Rcv.Bits.Cmd <= PARALL_CMD_CELL_TEMP_POS))
		  ) //只有并机模式是才会上报和处理CAN2总线的并机数据
		{
			PARALLEL_Analyse(PcsCanID_Rcv.Bits.SourAddr, PcsCanID_Rcv.Bits.DestAddr, PcsCanID_Rcv.Bits.Cmd);//并机数据解析
		}
		else 
		{
			if((PcsCanID_Rcv.Bits.DestAddr == g_Para.basic.SYS_ID) || (PcsCanID_Rcv.Bits.DestAddr == 0xFF))
			{
				//如果其他的设备设置为并机模式发送数据时,当前设备没有设置为并机模式,
				//会由于并机发送的数据广播地址为0xFF而任意回复数据，
				//占用总线资源,因此增加命令数据范围判断
				if(PcsCanID_Rcv.Bits.Cmd == CMD_FORCE_OUTPUT_PCS)
				{
					//接收次数累加
					g_BmsCtrlCtx.setBMSForceOutputCnt ++;
					if(g_BmsCtrlCtx.setBMSForceOutputCnt >= 5)
					{
						g_BmsCtrlCtx.setBMSForceOutputCnt = 0;
						//接收到PCS强制输出指令
						g_BmsCtrlCtx.setBMSForceOutput = 1;
					}
				}else if(PcsCanID_Rcv.Bits.Cmd == CMD_RESET_PCS)//控制箱复位
				{
					if((g_Data.Sys.gbBattSta != CHARGE_MODE) 
					|| (g_Data.Sys.gbBattSta != DISCHG_MODE))
					{
						g_Data.Flags.Reset = 1;
					}
				}else if(PcsCanID_Rcv.Bits.Cmd == CMD_OFF_OUTPUT_PCS)
				{
					TurnOffValue = ((u16)Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[1] << 8) | Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
					if((TurnOffValue == 0xA55A)&&(g_Data.Sys.gbBattSta != WAIT_CHG_MODE))
					{
						g_BmsCtrlCtx.setBmsTurnOffOutput = 1;
					}else{
						g_BmsCtrlCtx.setBmsTurnOffOutput = 0;
					}					
				}else if(PcsCanID_Rcv.Bits.Cmd == CMD_PCS_ONLINE_NUM)
				{
					g_ThirdCtx.SCUPcsOfflineCnt = 0;
					g_ThirdCtx.SCUPcsOfflineFlg = 0;
					
					SCUPcsOnlineNum = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Data[0];
					if(SCUPcsOnlineNum > 0)
					{
						g_Data.Flags.PcsConcumeP_Auto = 1;
					}else
					{
						g_Data.Flags.PcsConcumeP_Auto = 0;						
					}
				}else if(PcsCanID_Rcv.Bits.Cmd >= VOLT_CURR_LIMIT_PCS)
				{
					g_ThirdCtx.CmdUpsOffUpsAddr = PcsCanID_Rcv.Bits.SourAddr;
					PcsCanID_Rcv.Bits.DestAddr = g_Para.basic.SYS_ID;
					//接收到查询数据后
					THIRD_SendPcs(PcsCanID_Rcv.Bits.Cmd, 1, PcsCanID_Rcv.Bits.SourAddr, PcsCanID_Rcv.Bits.DestAddr, 0, 0);	
				}				
			}
		}
		
		Can2RcvMsg.Rout++;
		if(Can2RcvMsg.Rout >= MAX_CAN2_MSGS) {
			Can2RcvMsg.Rout = 0;
		}   
		Can2RcvMsg.Nums--;
	}
	
}

//CAN3接收解析并发送
//UPS协议
void Ups_THIRD_Analyse(void)
{
//	u8 RecDestAdr, RecSourAdr, RecCmd;
//	u8 SIDH, SIDL, EID8, EID0;
//	u32 Id;
	
	if(Can2RcvMsg.Nums)
	{
		UpsCanID_Rcv.All = Can2RcvMsg.Msg[Can2RcvMsg.Rout].Id.ExtId;
		
		if(   (g_Para.basic.WORK_MODE == 1)
		   && ((UpsCanID_Rcv.Bits.Cmd >= PARALL_CMD_CELL_TEMP) && (UpsCanID_Rcv.Bits.Cmd <= PARALL_CMD_CELL_TEMP_POS))
		  ) //只有并机模式是才会上报和处理CAN2总线的并机数据
		{
			PARALLEL_Analyse(UpsCanID_Rcv.Bits.SourAddr, UpsCanID_Rcv.Bits.DestAddr, UpsCanID_Rcv.Bits.Cmd);//并机数据解析
		}
		else 
		{
			if((UpsCanID_Rcv.Bits.DestAddr == g_Para.basic.SYS_ID) || (UpsCanID_Rcv.Bits.DestAddr == 0xFF))
			{
				if(UpsCanID_Rcv.Bits.Cmd >= VOLT_CURR_LIMIT_UPS)
				{
					g_ThirdCtx.CmdUpsOffUpsAddr = UpsCanID_Rcv.Bits.SourAddr;
					UpsCanID_Rcv.Bits.DestAddr = g_Para.basic.SYS_ID;
					//接收到查询数据后
					THIRD_SendUps(UpsCanID_Rcv.Bits.Cmd, 1, UpsCanID_Rcv.Bits.SourAddr, UpsCanID_Rcv.Bits.DestAddr, 0, 0);	
				}				
			}
		}
		
		Can2RcvMsg.Rout++;
		if(Can2RcvMsg.Rout >= MAX_CAN2_MSGS) {
			Can2RcvMsg.Rout = 0;
		}   
		Can2RcvMsg.Nums--;
	}	
}

//并机电池 禁放状态
//1：禁放；0：不禁放
bool fnParallel_F_Dis_Status(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_F_Dis	//Cell_UV_P
			|| g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_F_Dis	//Bat_UV_P
			|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P1
			|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P2
			|| g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P3
			|| g_BmsParallData[byI].Alarm.TempSta.Bit.DisOverTempAlarm
			|| g_BmsParallData[byI].Alarm.TempSta.Bit.DisUnderTempAlarm)
			{
				return TRUE;
			}
		}
	}
	
	return FALSE;
}


//并机电池 禁放状态 置位
//1：禁放；0：不禁放
void fnParallel_F_Dis_Set(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if((g_BmsParallData[byI].WorkMode == ALONE_MODE)
			|| (g_BmsParallData[byI].WorkMode == CHARGE_MODE)
			|| (g_BmsParallData[byI].WorkMode == DISCHG_MODE)
			|| (g_BmsParallData[byI].WorkMode == WAIT_DIS_MODE))
			{
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_F_Dis)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_F_Dis = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_F_Dis)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_F_Dis = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P1)
				{
					g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P1 = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P2)
				{
					g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P2 = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.CurrSta.Bit.Dis_OC_P3)
				{
					g_ParallelData.Alarm.CurrSta.Bit.Dis_OC_P3 = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.TempSta.Bit.DisOverTempAlarm)
				{
					g_ParallelData.Alarm.TempSta.Bit.DisOverTempAlarm = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.TempSta.Bit.DisUnderTempAlarm)
				{
					g_ParallelData.Alarm.TempSta.Bit.DisUnderTempAlarm = 1;
					return;
				}
			}
		}	
	}
}


//并机电池 禁充状态
//1：禁充；0：不禁充
bool fnParallel_F_Chg_Status(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_HV_P
			|| g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_HV_P
			|| g_BmsParallData[byI].Alarm.TempSta.Bit.ChgOverTempAlarm
			|| g_BmsParallData[byI].Alarm.TempSta.Bit.ChgUnderTempAlarm)
			{
				return TRUE;
			}
		}
	}
	
	return FALSE;
}

//并机电池 禁充状态 置位
//1：禁充；0：不禁充
void fnParallel_F_Chg_Set(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if((g_BmsParallData[byI].WorkMode == ALONE_MODE)
			|| (g_BmsParallData[byI].WorkMode == CHARGE_MODE)
			|| (g_BmsParallData[byI].WorkMode == DISCHG_MODE)
			|| (g_BmsParallData[byI].WorkMode == WAIT_CHG_MODE))
			{
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_HV_P)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Cell_HV_P = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_HV_P)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Bat_HV_P = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.TempSta.Bit.ChgOverTempAlarm)
				{
					g_ParallelData.Alarm.TempSta.Bit.ChgOverTempAlarm = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.TempSta.Bit.ChgUnderTempAlarm)
				{
					g_ParallelData.Alarm.TempSta.Bit.ChgUnderTempAlarm = 1;
					return;
				}
			}
		}	
	}
}

//并机电池 到达放电截止电压
//1：放电截止；0：无
bool fnParallel_UV_P_Status(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
			if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_P
			|| g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_P
			  )
			{
				return TRUE;
			}
		}
	}
	
	return FALSE;
}

//并机电池 到达放电截止电压 置位
//1：放电截止；0：无
void fnParallel_UV_P_Set(void)
{
	uint8_t byI=0;
	
	for(byI = 1; byI <= g_Para.basic.BMS_NUM; byI++)
	{	
		if(!(g_BmsParallDeal.ParallCommOnlineAlm & ((uint32_t)1 << byI)))  //通信正常
		{
//			if((g_BmsParallData[byI].WorkMode == ALONE_MODE)
//			|| (g_BmsParallData[byI].WorkMode == CHARGE_MODE)
//			|| (g_BmsParallData[byI].WorkMode == DISCHG_MODE)
//			|| (g_BmsParallData[byI].WorkMode == WAIT_DIS_MODE))
			{
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Cell_UV_P)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Cell_UV_P = 1;
					return;
				}
				
				if(g_BmsParallData[byI].Alarm.VoltSta.Bit.Bat_UV_P)
				{
					g_ParallelData.Alarm.VoltSta.Bit.Bat_UV_P = 1;
					return;
				}
			}
		}	
	}
}
