

#include <string.h>
#include "Pack.h"
#include "main.h"
#include "can.h"
#include "timer.h"
#include "Check.h"
#include "DataSave.h"
#include "Alarm.h"

//===================================
//与电池PACK通信使用CAN1波特率125K
//===================================
#define MY_CAN1   0

extern CAN1_RX_QUEUE_T	Can1RcvMsg;
TCANDATA		CanTxBuf;
TCANID			CanSid;
CAN_ID_PACK_t	CanID;
CAN_HALL_COMM CanHall;

s32 Can1Handle;//can1 handle

PACK_CTX g_Pack; //应用上下文

u16 g_CmdAux = 0;//0时表示常规采样或主动上报; 1-15: 同步采样

////UPDATE_PRO_CANID UpDateProCanId;
u16 m_u16BalState = PACK_BAL_IDEL;//电池均衡过程状态机

u32 m_BalChg		; //均衡充电，bit0-bit16 对应cell 0 - cell 16
u32 m_BalDischg		; //均衡放电，bit0-bit16 对应cell 0 - cell 16

s8 g_s8TmpMinC[3], g_s8TmpMaxC[3];//均衡充电电芯号码
s8 g_s8TmpMinD[3], g_s8TmpMaxD[3];//均衡放电电芯号码



//每颗电芯累计均充均放时间统计 lsy20261130
u32 g_BalTimeChg[16][16];		//[包-1][芯-1] 均充累计秒数 lsy20261130
u32 g_BalTimeDis[16][16];		//[包-1][芯-1] 均放累计秒数 lsy20261130
static u32 s_BalTimeTick = 0;	//均衡时间统计1s采样基准 lsy20261130

/**
 * @brief  累计每颗电芯的均衡通电时长，1s采样一次 lsy20261130
 * @note   以电池包回报的均衡状态位为准，与BCU状态机无关 lsy20261130
 */
void PACK_BalTimeStat(void)
{
	u8  i, j;
	u16 m;
	u32 dt;

	dt = Timer_GetMsDif(s_BalTimeTick, Timer_GetMs());
	if(dt < 1000) {
		return;
	}
	s_BalTimeTick = Timer_GetMs();

	dt /= 1000;
	if(dt > 300) {
		dt = 300;				//异常长延时的保护 lsy20261130
	}

	for(i = 0; (i < g_Para.basic.packNum) && (i < 16); i++)
	{
		if(g_Data.Sys.PackCommErrAlm & ((u32)1 << i)) {
			continue;			//通信异常的包不计入均衡时长 lsy20261130
		}

		m = g_Data.Pack[i].BalStaChg;	//包回报的正在均充电芯位图 lsy20261130
		for(j = 0; j < 16; j++)
		{
			if(m & ((u16)1 << j)) {
				g_BalTimeChg[i][j] += dt;
			}
		}

		m = g_Data.Pack[i].BalStaDischg;	//包回报的正在均放电芯位图 lsy20261130
		for(j = 0; j < 16; j++)
		{
			if(m & ((u16)1 << j)) {
				g_BalTimeDis[i][j] += dt;
			}
		}
	}
}

u8 PACK_QuerySyncSampSta(void);
void PACK_ClearSyncSampSta(void);
void PACK_SetBalStop(u8 stop);
u8 PACK_BalJudge(void);

//初始化
void PACK_Init(void)
{
	Can1Handle = CAN_InitCan1(CAN_PACK_BPS);
	
	//data init
	memset((u8*)&g_Pack.AskPackAddr, 0, sizeof(PACK_CTX));
	memset((u8*)&CanHall.u32Time, 0, sizeof(CAN_HALL_COMM));
	g_Pack.AskPackAddr = 1;
}

//pack communication process
void PACK_Comm(void)
{
	CheckCanHallComm();
	AnalyseBmsPackRcv();    //解帧	
	PACK_BalCtrl();	//balance control
#ifdef BALANCE_BETWEEN_PACK_EN
	PACK_BalBetweenPacks();	//包间均衡判断
#endif
	BmsPackSendPro();
	ClearBmsPackDat();
}

void CheckCanHallComm(void)
{	
	if(Timer_GetMsDif(CanHall.u32Time, Timer_GetMs()) >= CAN_HALL_REPORT_CYCLE)
	{
		CanHall.u32Time = Timer_GetMs();
		if(g_Para.basic.CanHallEn == 1)
		{
			CanHall.CommErrCnt++;
			if(CanHall.CommErrCnt >= CAN_HALL_COMM_ERR_CNT)//30s
			{
				CanHall.CommErrCnt = 0;
				CanHall.CommFlg = -1;
			}
		}else{
			CanHall.CommErrCnt = 0;
			CanHall.CommFlg = 0;
		}	
	}
}
/**
 * @brief  模块-发送数据
 * @param[in] Cmd	: command
 * @param[in] CmdAux	: auxiliary command
 * @param[in] Dst	: destination address
 * @param[in] Src	: source address
 * @param[in] Pri	: prior
 * @param[in] DSeg	: data segment
 * @param[in] RR	: request or response flag
 * @return data number sent
 */
int PACK_Send(u8 Cmd, u8 CmdAux, u8 Dst, u8 Src, u8 Pri, u8 DSeg, u8 RR)
{	
	int ret=0;
	u8  len=0;
	
	CanID.Bits.Seg 		= DSeg;	//数据段
	CanID.Bits.CmdAux 	= 0;//CmdAux;	//auxiliary cmd
	CanID.Bits.Dst 		= Dst;	//目的地址
	CanID.Bits.Src 		= Src;	//源地址
	CanID.Bits.RR 		= RR;	//R为1时表示该帧为应答帧，R为0时表示该帧为下询帧
	CanID.Bits.Cmd 		= Cmd;	//命令
	CanID.Bits.Pri 		= Pri;	//优先级，从最高0设置到最低3
	
	switch(CanID.Bits.Pri)
	{
	case CAN_PRI_CTRL://	遥控	控制指令
		switch(Cmd)
		{
		case CTRL_ON_OFF:
			if(g_Data.Flags.PowerDown == 2) {
				CanTxBuf.Buf[0] = OFF_CMD;			
			}
			len = 1;
			break;
		case CTRL_BALANCE://下发均衡控制
			CanTxBuf.Words.Word1 = m_BalChg;	////balance charge
			CanTxBuf.Words.Word2 = 0;	//
			CanTxBuf.Words.Word3 = m_BalDischg;////balance discharge
			CanTxBuf.Words.Word4 = 0;	//
			len = 8;
			break;
		case CTRL_SOFT_RESET://复位命令
			len = 0;
			break;
		case CTRL_FAN_HEAT://风机/加热使能控制
			
			#ifdef AIR_CONDITIONER
			//如果检测到低温制热也会开启风机
			g_Data.Flags.FanEn |= g_Data.Flags.HeatEn;
			#endif
		
			if(g_Data.Flags.FanEn !=0 ) {
				//Bit0-31代表pack1-32，1有效 启动
				CanTxBuf.Words.Word1 = (g_Data.Flags.FanEn & 0x0000FFFF);
				CanTxBuf.Words.Word2 = ((g_Data.Flags.FanEn>>16)&0x0000FFFF);	//
			}else {
				//Bit0-31代表pack1-32，1有效 启动
				CanTxBuf.Words.Word1 = (g_Data.Flags.BalFanEn & 0x0000FFFF);
				CanTxBuf.Words.Word2 = ((g_Data.Flags.BalFanEn>>16)&0x0000FFFF);	//
			}
			
			//Bit0-15代表pack1-16，1有效 启动
			CanTxBuf.Words.Word3 = (g_Data.Flags.HeatEn & 0x0000FFFF);
			CanTxBuf.Words.Word4 = ((g_Data.Flags.HeatEn>>16)&0x0000FFFF);	//
		
			len = 8;
			break;
		default:
			return  -1;
		}
		break;
	case CAN_PRI_PARA://	遥调	参数调试指令
		switch(Cmd)
		{
		case SET_PARA:
			CanTxBuf.Buf[0] = g_Para.basic.cellUnbal & 0xFF;
			CanTxBuf.Buf[1] = g_Para.basic.cellUnbal >> 8;
			CanTxBuf.Buf[2] = g_Para.basic.moduleUnbal & 0xFF;
			CanTxBuf.Buf[3] = g_Para.basic.moduleUnbal >> 8;
			CanTxBuf.Buf[4] = g_Para.basic.OVER_TEMP_START_FUN_C;
			CanTxBuf.Buf[5] = 0;
			CanTxBuf.Buf[6] = 0;
			CanTxBuf.Buf[7] = 0;
		
			len = 8;
			break;
		default:
			return  -1;
		}
		break;
	case CAN_PRI_STA://	遥信	状态查询指令
		switch(Cmd)
		{
		case QUERY_STA:
			len = 0;
			break;
		default:
			return  -1;
		}
		break;
	case CAN_PRI_DATA://	遥测	数据查询指令，允许主动上报
		switch(Cmd)
		{
		case QUERY_DATA_BASIC:
			//充放电电流用不到
			CanTxBuf.Buf[0] = g_CmdAux;	//充电电流
			
			len = 8;
			break;
		case QUERY_VER:
			len = 0;
			break;
		default:
			return  -1;
		}
		break;
	default:
		return  -1;
	}
	
	ret = CAN_Send(Can1Handle, CanID.All, CanTxBuf.Buf, len, CAN1_FRAME_FORMAT);	
	return ret;
}



//模块-解析数据
void AnalyseBmsPackRcv(void)
{
	s8 s8TmpMin, s8TmpMax;
	s32 CurrentValueData = 0;
	
	if(Can1RcvMsg.Nums)
	{
		if(Can1RcvMsg.Msg[Can1RcvMsg.Rout].FrmDef.FF == CAN_FRAME_STANDARD)
		{			
			if(g_Para.basic.CanHallEn == 1)
			{
				if(Can1RcvMsg.Msg[Can1RcvMsg.Rout].Id.StdId == 0x3C2)
				{
					if(Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4] >> 7 == 0)
					{
						CanHall.DataValid = 1;
						CurrentValueData = (((int )Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0]) << 24) | ((int)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1] << 16 )|(((int)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3];
						CurrentValueData = CurrentValueData - 0X80000000;
						g_Data.Sys.gCurrentValueData  =  (float)CurrentValueData/10;
					}else{
						CanHall.DataValid = -1;
					}
					CanHall.CommFlg = 1;
					CanHall.CommErrCnt = 0;
				}
			}
		}else{
			CanID.All = Can1RcvMsg.Msg[Can1RcvMsg.Rout].Id.ExtId;
		
			if(    (CanID.Bits.Dst == ADDR_BCU) 
				&& ((CanID.Bits.Src >= 1) && (CanID.Bits.Src <= g_Para.basic.packNum))
			  )
			{
				switch(CanID.Bits.Pri)
				{
				case CAN_PRI_STA://	遥信	状态查询指令
					switch(CanID.Bits.Cmd)//命令
					{
					case QUERY_STA:
						switch(CanID.Bits.Seg)//数据段
						{	
						case 0:
							g_Data.Pack[CanID.Bits.Src-1].BalStaChg    = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							g_Data.Pack[CanID.Bits.Src-1].BalStaChg2    = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							g_Data.Pack[CanID.Bits.Src-1].BalStaDischg = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							g_Data.Pack[CanID.Bits.Src-1].BalStaDischg2 = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];
							break;
						case 1:
							g_Data.Pack[CanID.Bits.Src-1].OnOffSta 						= Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];//开关机状态  0关机， 1开机
							g_Data.Pack[CanID.Bits.Src-1].WorkSta 						= Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1];//工作模式
							g_Data.Pack[CanID.Bits.Src-1].AlmSta 						= Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];//告警状态
							g_Data.Pack[CanID.Bits.Src-1].OtherSta.Bits.FanEnSta		= (Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3] & 0x01);
							g_Data.Pack[CanID.Bits.Src-1].OtherSta.Bits.HeatEnSta		= ((Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3] & 0x02)>>1);
							g_Data.Pack[CanID.Bits.Src-1].OtherSta.Bits.Fire_Abnormal   = ((Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3] & 0x04)>>2);
							g_Data.Pack[CanID.Bits.Src-1].OtherSta.Bits.FanFault        = ((Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3] & 0x10)>>4);
							g_Data.Pack[CanID.Bits.Src-1].DebugDat[0]                   = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];					
							
							break;
						}
						break;
					}
					break;
				case CAN_PRI_DATA://	遥测	数据查询指令，允许主动上报
					switch(CanID.Bits.Cmd)//命令
					{
					case QUERY_DATA_BASIC:
						if((CanID.Bits.Src == g_Ctrl.BalChgPackNum[0]) && (m_u16BalState > PACK_BAL_IDEL))
						{
							//均衡电芯号码，及其左、右电芯的号码，的数据，不用于最值。
							s8TmpMax = g_s8TmpMaxC[0];
							s8TmpMin = g_s8TmpMinC[0];
						}else if((CanID.Bits.Src == g_Ctrl.BalChgPackNum[1]) && (m_u16BalState > PACK_BAL_IDEL))
						{
							//均衡电芯号码，及其左、右电芯的号码，的数据，不用于最值。
							s8TmpMax = g_s8TmpMaxC[1];
							s8TmpMin = g_s8TmpMinC[1];
						}else if((CanID.Bits.Src == g_Ctrl.BalDischgPackNum[0]) && (m_u16BalState > PACK_BAL_IDEL))
						{
							s8TmpMax = g_s8TmpMaxD[0];
							s8TmpMin = g_s8TmpMinD[0];
						}else if((CanID.Bits.Src == g_Ctrl.BalDischgPackNum[1]) && (m_u16BalState > PACK_BAL_IDEL))
						{
							s8TmpMax = g_s8TmpMaxD[1];
							s8TmpMin = g_s8TmpMinD[1];
						}else {
							s8TmpMin = 15;
							s8TmpMax = 0;
						}
						
						switch(CanID.Bits.Seg)//数据段
						{
						case 0:
							if((0 <= s8TmpMin)||(0 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							}
							if((1 <= s8TmpMin)||(1 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							}
							if((2 <= s8TmpMin)||(2 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[2] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							}
							if((3 <= s8TmpMin)||(3 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[3] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];
							}
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x01;
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[2] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[3] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];
							}
							break;
						case 1:
							if((4 <= s8TmpMin)||(4 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[4] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							}
							if((5 <= s8TmpMin)||(5 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[5] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							}
							if((6 <= s8TmpMin)||(6 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[6] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							}
							if((7 <= s8TmpMin)||(7 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[7] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];
							}
							
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x02;
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[4] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[5] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[6] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[7] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];
							}
							break;
						case 2:
							if((8 <= s8TmpMin)||(8 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[8] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							}
							if((9 <= s8TmpMin)||(9 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[9] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							}
							if((10 <= s8TmpMin)||(10 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[10] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							}
							if((11 <= s8TmpMin)||(11 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[11] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];							
							}
							
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x04;
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[8] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[9] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[10] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[11] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];							
							}
							break;
						case 3:
							if((12 <= s8TmpMin)||(12 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[12] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							}
							if((13 <= s8TmpMin)||(13 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[13] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							}
							if((14 <= s8TmpMin)||(14 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[14] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							}
							if((15 <= s8TmpMin)||(15 >= s8TmpMax)) {
								g_Data.Pack[CanID.Bits.Src-1].CellVolt[15] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];							
							}
							
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x08;
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[12] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[13] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[14] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].CellVoltR[15] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];							
							}
							break;
						case 4:
							g_Data.Pack[CanID.Bits.Src-1].Temp[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							g_Data.Pack[CanID.Bits.Src-1].Temp[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							g_Data.Pack[CanID.Bits.Src-1].Temp[2] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							g_Data.Pack[CanID.Bits.Src-1].Temp[3] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];					
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x10;
								g_Data.Pack[CanID.Bits.Src-1].TempR[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].TempR[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].TempR[2] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].TempR[3] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];					
							
							}
							break;
						case 5:
								g_Data.Pack[CanID.Bits.Src-1].Temp[4] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].Temp[5] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].Temp[6] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].Temp[7] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];					
							if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x20;
								g_Data.Pack[CanID.Bits.Src-1].TempR[4] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].TempR[5] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].TempR[6] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
								g_Data.Pack[CanID.Bits.Src-1].TempR[7] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[7]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[6];					
							}
							break;
						case 6:
							g_Data.Pack[CanID.Bits.Src-1].FuseTemp[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
							g_Data.Pack[CanID.Bits.Src-1].FuseTemp[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
							g_Data.Pack[CanID.Bits.Src-1].EnvTemp = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
		
						if(CanID.Bits.CmdAux == g_CmdAux) 
							{
								g_Data.Pack[CanID.Bits.Src-1].SyncSampRcvFlag |= 0x40;
								g_Data.Pack[CanID.Bits.Src-1].FuseTempR[0] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
								g_Data.Pack[CanID.Bits.Src-1].FuseTempR[1] = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[3]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[2];
								g_Data.Pack[CanID.Bits.Src-1].EnvTempR = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[5]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[4];
							}
							break;						
						}
						if (g_Pack.CommErrCnt[CanID.Bits.Src-1])
							g_Pack.CommErrCnt[CanID.Bits.Src-1]--;
						
						break;
					case QUERY_VER:
						g_Data.Pack[CanID.Bits.Src-1].SoftVersion = (((u16)Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[1]) << 8) | Can1RcvMsg.Msg[Can1RcvMsg.Rout].Data[0];
						
						g_Pack.ReadSoftVer[CanID.Bits.Src-1] = 1;	//收到版本号的不再查询
						break;
					}
					break;
				default:
					break;
				}
			}
		}		
		Can1RcvMsg.Rout++;
		if(Can1RcvMsg.Rout >= MAX_MSGS) {
			Can1RcvMsg.Rout = 0;
		}
	//	Can1RcvMsg.Rout = Can1RcvMsg.Rout % MAX_MSGS;
		Can1RcvMsg.Nums--;
	}
}

void ClearBmsPackDat(void)
{
	u8 i;//, j;
	static uint32_t chk_comm_timeout = 0;
	
	//1000ms
	if (Timer_GetMsDif(chk_comm_timeout, Timer_GetMs()) > 60)
	{
		chk_comm_timeout = Timer_GetMs();
		
		for(i=0; i<g_Para.basic.packNum; i++)
		{
			if (g_Pack.CommErrCnt[i] <= 50)
				g_Pack.CommErrCnt[i]++;

			if(!(g_Data.Sys.PackCommErrChk & ((u32)1 << i)))  //通信异常
			{
				if (g_Pack.CommErrCnt[i] < 15)   // 通信恢复且持续5s后认为通信正常
				{
					g_Data.Sys.PackCommErrChk |= ((u32)1 << i);   //通信正常
					g_Pack.ReadSoftVer[i] = 0;	//需要重新查询版本号
					g_Pack.AskPackAddr = 1;
				}
			}else if (g_Pack.CommErrCnt[i] > 45)  // 通信中断15s后认为通信异常
			{
				g_Data.Sys.PackCommErrChk &= (~((u32)1 << (i)));  // 通信异常
			}		
		}
	}
}

//模块-周期发送数据查询数据
void BmsPackSendPro(void)
{
	int ret;
	u16 i;
	u32 FanEnSta = 0x0;		//Bit0-15代表pack1-16，1有效 风机启动
	u32 BalFanEnSta = 0x0;		//Bit0-15代表pack1-16，1有效 风机启动//通过风机，进行包间均衡。
	u32 HeatEnSta= 0x0;		//Bit0-15代表pack1-16，1有效 加热启动
	u8 BalPackAddr;	//均衡电池包地址
	static u8 s_IndexCmdBal = 0;//均衡命令下标
	
	//300ms
	if(  (Timer_GetMsDif(g_Pack.SendTout, Timer_GetMs()) > PACK_SEND_INTERVAL)
	   ||((g_Ctrl.CmdBal[s_IndexCmdBal]!=0)&&(Timer_GetMsDif(g_Pack.SendTout, Timer_GetMs()) >30))
	   ||((g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal)&&(Timer_GetMsDif(g_Pack.SendTout, Timer_GetMs()) >30))
	)//如果有均衡命令待发送时，间隔30ms;其他命令，间隔300ms
	{
		g_Pack.SendTout = Timer_GetMs();

		//comm err acc		
		//风机、加热状态检测
		for(i=0; i<g_Para.basic.packNum; i++)
		{
			if(g_Data.Pack[i].OtherSta.Bits.FanEnSta == 1) {
				FanEnSta |= ((u16)1<<i);
			}
			
			if(g_Data.Pack[i].OtherSta.Bits.HeatEnSta == 1) {
				HeatEnSta |= ((u16)1<<i);
			}
		}
		//
		if(g_Data.Flags.FanEn != 0)//风机需要启动时，不进行包间均衡。
		{
			BalFanEnSta = 0x0;
			g_Data.Flags.BalFanEn = 0;
		}else{
			BalFanEnSta = FanEnSta;
#ifdef HEAT_AS_FAN		
			g_Data.Flags.HeatEn = g_Data.Flags.BalFanEn;//一个电池包上两个风机，第二个风机用的加热口，这里给第二个风机使能。
#endif
		}
		
		if(g_Data.Flags.PowerDown == 2)//发送关机命令
		{
			ret = PACK_Send(CTRL_ON_OFF, 0, ADDR_BROADCAST, ADDR_BCU, CAN_PRI_CTRL, 0, CAN_RR_REQ);
			if(ret != -1) {
				g_Data.Flags.PowerDown = 1;
			}
		}
		else if( ((g_Ctrl.CmdBal[s_IndexCmdBal] >= PACK_BAL_CMD_CHG) 
			   && (g_Ctrl.CmdBal[s_IndexCmdBal] <= PACK_BAL_CMD_DISCHG_STOP))
		)
		{//发送均衡命令
			if(g_Ctrl.CmdBal[s_IndexCmdBal] == PACK_BAL_CMD_CHG) {//均衡充命令
				BalPackAddr = g_Ctrl.BalChgPackNum[s_IndexCmdBal];	//均衡电池包地址
				m_BalChg 	= g_Ctrl.BalChg[s_IndexCmdBal];
				m_BalDischg = 0;
			} else if(g_Ctrl.CmdBal[s_IndexCmdBal] == PACK_BAL_CMD_CHG_STOP) {//均衡充 停止命令
				BalPackAddr = g_Ctrl.BalChgPackNum[s_IndexCmdBal];
				m_BalChg 	= 0;
				m_BalDischg = 0;
			} else if(g_Ctrl.CmdBal[s_IndexCmdBal] == PACK_BAL_CMD_DISCHG) {//均衡放命令
				BalPackAddr = g_Ctrl.BalDischgPackNum[s_IndexCmdBal];
				m_BalChg 	= 0;
				m_BalDischg = g_Ctrl.BalDischg[s_IndexCmdBal];
			} else {//PACK_BAL_CMD_DISCHG_STOP	//均衡放 停止命令
				BalPackAddr = g_Ctrl.BalDischgPackNum[s_IndexCmdBal];
				m_BalChg 	= 0;
				m_BalDischg = 0;
			}
			ret = PACK_Send(CTRL_BALANCE, 0, BalPackAddr, ADDR_BCU, CAN_PRI_CTRL, 0, CAN_RR_REQ);
			if(ret != -1){
				g_Data.Flags.OverTempStartFan[MY_CAN1] = 0;
				g_Ctrl.CmdBal[s_IndexCmdBal] = 0;
				s_IndexCmdBal++;
				if(s_IndexCmdBal > 2) {
					s_IndexCmdBal = 0;
				}
				
				if(g_Ctrl.CmdBal[s_IndexCmdBal] == 0) 
				{
					s_IndexCmdBal = 0;
				}
			}
		}
		else if( ((g_Data.Flags.FanEn != FanEnSta) || (g_Data.Flags.HeatEn != HeatEnSta))
			  && (g_Data.Flags.BalFanEn == 0)	////(CtrlFanCnt == 0)
		)//发送风机、加热命令
		{
			ret = PACK_Send(CTRL_FAN_HEAT, 0, ADDR_BROADCAST, ADDR_BCU, CAN_PRI_CTRL, 0, CAN_RR_REQ);
		}
		else if(g_Data.Flags.BalFanEn != BalFanEnSta)//通过风机，进行包间均衡
		{
			ret = PACK_Send(CTRL_FAN_HEAT, 0, ADDR_BROADCAST, ADDR_BCU, CAN_PRI_CTRL, 0, CAN_RR_REQ);
		}
		else if(g_Ctrl.CmdSyncSamp == 1)//发送同步采样命令
		{
			g_Ctrl.CmdSyncSamp = 0;//下发同步采样命令标志清零
			if(g_CmdAux >= 1) {
				g_CmdAux = 0;//0时表示常规采样或主动上报; 1-15: 同步采样
			}
			g_CmdAux++;
		
			ret = PACK_Send(QUERY_DATA_BASIC, g_CmdAux, ADDR_BROADCAST, ADDR_BCU, CAN_PRI_DATA, 0, CAN_RR_REQ);
		}
		else if(g_Pack.ReadSoftVer[g_Pack.AskPackAddr-1] == 0)//未查到BMU版本号，则查询
		{
			ret = PACK_Send(QUERY_VER, 0, g_Pack.AskPackAddr, ADDR_BCU, CAN_PRI_DATA, 0, CAN_RR_REQ);	
		}
		
		if((g_Pack.ReadSoftVer[g_Pack.AskPackAddr-1] == 1)&&(g_Pack.AskPackAddr != 21))//查到了BMU版本号，则查询地址加1
		{
			g_Pack.AskPackAddr++;					
			if(g_Pack.AskPackAddr > g_Para.basic.packNum)
			{
				g_Pack.AskPackAddr = 21;
			}
		}
	}	
}

/**
 * @brief  Query syncSamp Status
 * @param  None
 * @return 1: sync samp ok; other: not complete
 */
u8 PACK_QuerySyncSampSta(void)
{
	u8 i, j;
	
	j = 0;
	for(i=0; i<g_Para.basic.packNum; i++) {
		if(0x0F == (g_Data.Pack[i].SyncSampRcvFlag & 0x0F)) {
			j++;
		}
	}
	
	if(j == g_Para.basic.packNum) {
		return 1;
	} else {
		return 0;
	}
}

/**
 * @brief  Clear syncSamp Status
 * @param  None
 * @return 1: sync samp ok; other: not complete
 */
void PACK_ClearSyncSampSta(void)
{
	u8 i;
	
	for(i=0; i<g_Para.basic.packNum; i++) {
		g_Data.Pack[i].SyncSampRcvFlag = 0;
	}
}

/**
 * @brief  set balance stop
 * @param[in] stop 3-stop balance charge; 4-stop balance discharge.
 * @return None
 */
void PACK_SetBalStop(u8 stop)
{
	if(PACK_BAL_CMD_CHG_STOP == stop)
	{
		if(g_Ctrl.BalChgPackNum[0] != 0) {
			g_Ctrl.CmdBal[0] = stop;//上位机下发的均衡 关闭 命令标志.
		}
		if(g_Ctrl.BalChgPackNum[1] != 0) {
			g_Ctrl.CmdBal[1] = stop;//上位机下发的均衡 关闭 命令标志.
		}
		if(g_Ctrl.BalChgPackNum[2] != 0) {
			g_Ctrl.CmdBal[2] = stop;//上位机下发的均衡 关闭 命令标志.
		}
	} else if(PACK_BAL_CMD_DISCHG_STOP == stop){
		if(g_Ctrl.BalDischgPackNum[0] != 0) {
			g_Ctrl.CmdBal[0] = stop;//上位机下发的均衡 关闭 命令标志.
		}
		if(g_Ctrl.BalDischgPackNum[1] != 0) {
			g_Ctrl.CmdBal[1] = stop;//上位机下发的均衡 关闭 命令标志.
		}
		if(g_Ctrl.BalDischgPackNum[2] != 0) {
			g_Ctrl.CmdBal[2] = stop;//上位机下发的均衡 关闭 命令标志.
		}
	}
	
	g_Ctrl.BalChg[0]	 = 0;	////balance charge
	g_Ctrl.BalDischg[0]  = 0;////balance discharge
	g_Ctrl.BalChg[1]	 = 0;	////balance charge
	g_Ctrl.BalDischg[1]  = 0;////balance discharge
	g_Ctrl.BalChg[2]	 = 0;	////balance charge
	g_Ctrl.BalDischg[2]  = 0;////balance discharge
}

/**
 * @brief  balance judge
 * @param  None
 * @return None
 */
u8 PACK_BalJudge(void)
{
	u8 ret = 0;//0:do not need balance; 1:need balance.
	u8 tmp;
	u16 u16BalDiff;//判断均衡时，与平均电压的偏差值
	
	//48v母线电压>65v，则停止均衡
#if (BOARD_V02 == 1)
	if(g_Data.Sys.RelaySta & IN_ISO)		//
#else
	if(g_Data.Sys.RelaySta & IN_BAL_OV)		//
#endif
	{
		return ret;
	}	
	
	//通信异常，则停止均衡
	if(g_Data.Sys.PackCommErrAlm)
	{
		return ret;
	}
	
	if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis)
	{	
		return ret;
	}	
	
	CHECK_CellBalJudge();//获取单体最值
	
	g_Ctrl.BalChgPackNum[0]    	= 0; //均衡充 电池包号 必须 >0
	g_Ctrl.BalDischgPackNum[0] 	= 0; //均衡放 电池包号
	g_Ctrl.BalChg[0]	  		= 0;	////balance charge
	g_Ctrl.BalDischg[0]  		= 0;////balance discharge
	
	g_Ctrl.BalChgPackNum[1]    	= 0; //均衡充 电池包号 必须 >0
	g_Ctrl.BalDischgPackNum[1] 	= 0; //均衡放 电池包号
	g_Ctrl.BalChg[1]	 		= 0;	////balance charge
	g_Ctrl.BalDischg[1]  		= 0;////balance discharge
	
	g_Ctrl.BalChgPackNum[2]    	= 0; //均衡充 电池包号 必须 >0
	g_Ctrl.BalDischgPackNum[2]	= 0; //均衡放 电池包号
	g_Ctrl.BalChg[2]	 		= 0;	////balance charge
	g_Ctrl.BalDischg[2]  		= 0;////balance discharge
	
	
	//静置、充电、放电、充电等待、放电等待统一25mV压差门槛，不再区分高低端段 lsy20261130
	if(  (ALONE_MODE==g_Data.Sys.gbBattSta)
	   ||(CHARGE_MODE==g_Data.Sys.gbBattSta)
	   ||(DISCHG_MODE==g_Data.Sys.gbBattSta)
	   ||(WAIT_CHG_MODE==g_Data.Sys.gbBattSta)
	   ||(WAIT_DIS_MODE==g_Data.Sys.gbBattSta)
	  )
	{
		u16BalDiff = 15;    //差值 lsy20261130
	} else {
		u16BalDiff = 0;//不均衡
	}

	if(0 != u16BalDiff) {
		if(g_Para.basic.CenterLine)
		{
			//正边，均充判断
			if((g_Data.Sys.CellMinPos + u16BalDiff) <=  g_Data.Sys.CellAvgVoltPos)
			{
				if(  (g_Data.Pack[g_Data.Sys.CellMinPackPos-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
					 &&(g_Data.Pack[g_Data.Sys.CellMinPackPos-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
				{
					//1
					g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackPos; //均衡充 电池包号 必须 >0
					tmp = g_Data.Sys.CellMinPackNumPos + 16 - g_Para.basic.CellNum - 1;
					g_Ctrl.BalChg[0] =	((u16)1<<tmp);
					ret = 1;
				}
			}
			//正边，均放判断
			if( (g_Data.Sys.CellMaxPos >=  (g_Data.Sys.CellAvgVoltPos + u16BalDiff)))
			{//dis 1
				g_Ctrl.BalDischgPackNum[0] = g_Data.Sys.CellMaxPackPos; //电池包号 必须 >0
				tmp = g_Data.Sys.CellMaxPackNumPos + 16 - g_Para.basic.CellNum - 1;
				g_Ctrl.BalDischg[0]	  =	((u16)1<<tmp);
			}
			
			if(g_Ctrl.BalDischg[0] != 0)//有均衡放1
			{
				if(g_Ctrl.BalChg[0] == 0)
				{
					if(   (g_Data.Pack[g_Data.Sys.CellMinPackPos-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
								&&(g_Data.Pack[g_Data.Sys.CellMinPackPos-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
							&&(g_Ctrl.BalDischgPackNum[0] != g_Data.Sys.CellMinPackPos))
					{
						//没有均充，且最小电芯包号与 最大电芯包号 不一样
						g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackPos; //给最低电芯充
						tmp = g_Data.Sys.CellMinPackNumPos + 16 - g_Para.basic.CellNum - 1;
						g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
						ret = 1;
					} else if(  (g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
						 &&(g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
						 &&(g_Ctrl.BalDischgPackNum[0] == g_Data.Sys.CellMinPackPos))
					{
						//没有均充，且最小电芯包号与 最大电芯包号 一样，则给次最低电芯充电
						g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackPos2; //给次最低电芯充
						tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
						g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
						ret = 1;
					}else {
						g_Ctrl.BalDischgPackNum[0] = 0;
						g_Ctrl.BalDischg[0]	  =	0;
						ret = 0;//取消均衡
					}
				}else if((g_Ctrl.BalChg[0] != 0)&&(g_Ctrl.BalDischgPackNum[0] == g_Ctrl.BalChgPackNum[0]))
				{
					//有均充，且均充电芯包号 与 均放 电芯包号 一样，则取消均放
					g_Ctrl.BalDischgPackNum[0] = 0;
					g_Ctrl.BalDischg[0]	  =	0;
				}
			}
			
			///////////
			//负边，均充判断
			if((g_Data.Sys.CellMinNeg + u16BalDiff) <=  g_Data.Sys.CellAvgVoltNeg)
			{
				if(  (g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
					 &&(g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
				{
					if(g_Ctrl.BalChg[0] == 0) { //正边没有需要充电的电芯
						//2
						g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackNeg; //均衡充 电池包号 必须 >0
						tmp = g_Data.Sys.CellMinPackNumNeg + 16 - g_Para.basic.CellNum - 1;
						g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
						ret = 1;
					} else {
						//1
						g_Ctrl.BalChgPackNum[1] = g_Data.Sys.CellMinPackNeg; //均衡充 电池包号 必须 >0
						tmp = g_Data.Sys.CellMinPackNumNeg + 16 - g_Para.basic.CellNum - 1;
						g_Ctrl.BalChg[1]	 	 =	((u16)1<<tmp);
					}
				}
			}
			
			//负边，均放判断
			if( (g_Data.Sys.CellMaxNeg >=  (g_Data.Sys.CellAvgVoltNeg + u16BalDiff)))
			{//dis 2
				g_Ctrl.BalDischgPackNum[1] = g_Data.Sys.CellMaxPackNeg; //电池包号 必须 >0
				tmp = g_Data.Sys.CellMaxPackNumNeg + 16 - g_Para.basic.CellNum - 1;
				g_Ctrl.BalDischg[1]	  =	((u16)1<<tmp);
			}
			
			if(g_Ctrl.BalDischg[1] != 0)//有均衡放2
			{
				if(g_Ctrl.BalDischg[0] == 0)
				{
					if(  ((g_Ctrl.BalChg[0] != 0) && (g_Ctrl.BalChg[1] == 0) && (g_Ctrl.BalDischgPackNum[1] != g_Ctrl.BalChgPackNum[0]) )
						 ||((g_Ctrl.BalChg[0] != 0) && (g_Ctrl.BalChg[1] != 0) && (g_Ctrl.BalDischgPackNum[1] != g_Ctrl.BalChgPackNum[1]) )
					)
					{
						//有均充，且均充电芯包号 与 均放 电芯包号 不一样，则均放2信息复制给均放1，取消均放2。
						g_Ctrl.BalDischgPackNum[0] = g_Ctrl.BalDischgPackNum[1]; //电池包号 必须 >0
						g_Ctrl.BalDischg[0]	       = g_Ctrl.BalDischg[1];
					}else if((g_Ctrl.BalChg[0] == 0) && (g_Ctrl.BalChg[1] == 0))
					{
						g_Ctrl.BalDischgPackNum[0] = g_Ctrl.BalDischgPackNum[1]; //电池包号 必须 >0
						g_Ctrl.BalDischg[0]	       = g_Ctrl.BalDischg[1];
							
						if(  (g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
									 &&(g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
							 &&(g_Ctrl.BalDischgPackNum[1] != g_Data.Sys.CellMinPackNeg) )
						{
							//无均充，负边最小电压包号 与 待放包号不一样，给负边最小电压包号 均充
							g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackNeg; //给最低电芯充
							tmp = g_Data.Sys.CellMinPackNumNeg + 16 - g_Para.basic.CellNum - 1;
							g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
							ret = 1;
						}else if( (g_Data.Pack[g_Data.Sys.CellMinPackNeg2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
										&&(g_Data.Pack[g_Data.Sys.CellMinPackNeg2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
										&&(g_Ctrl.BalDischgPackNum[1] != g_Data.Sys.CellMinPackNeg2) )
						{
							//无均充，负边 次最小电压包号 与 待放包号不一样，给负边 次最小电压包号 均充
							g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackNeg2; //给次最低电芯充
							tmp = g_Data.Sys.CellMinPackNumNeg2 + 16 - g_Para.basic.CellNum - 1;
							g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
							ret = 1;
							} else {
							g_Ctrl.BalDischgPackNum[0] = 0;
							g_Ctrl.BalDischg[0]	  =	0;
							ret = 0;//取消均衡
						}
					}
					g_Ctrl.BalDischgPackNum[1] 	= 0;
					g_Ctrl.BalDischg[1]  		= 0;
				}else 
				{   
					if(g_Ctrl.BalChg[1] != 0)//均充2有 且 与此均充2电芯包号一样，则取消次均放
					{ 
						if(g_Ctrl.BalDischgPackNum[1] == g_Ctrl.BalChgPackNum[1]) {
							g_Ctrl.BalDischgPackNum[1] 	= 0;
							g_Ctrl.BalDischg[1]  		= 0;
						}
					} else {//
						if(  (g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
									 &&(g_Data.Pack[g_Data.Sys.CellMinPackNeg-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
							 &&(g_Ctrl.BalDischgPackNum[1] != g_Data.Sys.CellMinPackNeg) )
						{
							//无均充，负边最小电压包号 与 待放包号不一样，给负边最小电压包号 均充
							g_Ctrl.BalChgPackNum[1] = g_Data.Sys.CellMinPackNeg; //给最低电芯充
							tmp = g_Data.Sys.CellMinPackNumNeg + 16 - g_Para.basic.CellNum - 1;
							g_Ctrl.BalChg[1]	 	 =	((u16)1<<tmp);
						}else if( (g_Data.Pack[g_Data.Sys.CellMinPackNeg2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
										&&(g_Data.Pack[g_Data.Sys.CellMinPackNeg2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT)
										&&(g_Ctrl.BalDischgPackNum[1] != g_Data.Sys.CellMinPackNeg2) )
						{
							//无均充，负边 次最小电压包号 与 待放包号不一样，给负边 次最小电压包号 均充
							g_Ctrl.BalChgPackNum[1] = g_Data.Sys.CellMinPackNeg2; //给次最低电芯充
							tmp = g_Data.Sys.CellMinPackNumNeg2 + 16 - g_Para.basic.CellNum - 1;
							g_Ctrl.BalChg[1]	 	 =	((u16)1<<tmp);
							} else {
							g_Ctrl.BalDischgPackNum[1] 	= 0;
							g_Ctrl.BalDischg[1]  		= 0;
						}
					}
				}
			}
		}else{
			//1
			if((g_Data.Sys.CellMin + u16BalDiff) <=  g_Data.Sys.CellAvgVolt)
			{
				if(  (g_Data.Pack[g_Data.Sys.CellMinPack-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
					 &&(g_Data.Pack[g_Data.Sys.CellMinPack-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
				{
					g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPack; //均衡充 电池包号 必须 >0
					#if (BAT_CELL_NUM_S1 != 0)
						if(g_Ctrl.BalChgPackNum[0] == 16) {
							tmp = g_Data.Sys.CellMinPackNum + 16 - BAT_CELL_NUM_S1 - 1;
						} else {
							tmp = g_Data.Sys.CellMinPackNum + 16 - g_Para.basic.CellNum - 1;
						}
					#else
						tmp = g_Data.Sys.CellMinPackNum + 16 - g_Para.basic.CellNum - 1;
					#endif
					g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
					ret = 1;
					
					//2
					if(  (g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
						 &&(g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
					{
						if((g_Data.Sys.CellMinPos2 + u16BalDiff) <=  g_Data.Sys.CellAvgVolt)
						{
							g_Ctrl.BalChgPackNum[1] = g_Data.Sys.CellMinPackPos2; //均衡充 电池包号 必须 >0
							#if (BAT_CELL_NUM_S1 != 0)
								if(g_Ctrl.BalChgPackNum[1] == 16) {
									tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - BAT_CELL_NUM_S1 - 1;
								} else {
									tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
								}
							#else
								tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
							#endif
							
							g_Ctrl.BalChg[1]	 	 =	((u16)1<<tmp);
						}
					}
				}else {//均衡启动失败计数器达到4次。
					//1
					if(  (g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
						 &&(g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
					{
						if((g_Data.Sys.CellMinPos2 + u16BalDiff) <=  g_Data.Sys.CellAvgVolt) {
							g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackPos2; //均衡充 电池包号 必须 >0
							#if (BAT_CELL_NUM_S1 != 0)
								if(g_Ctrl.BalChgPackNum[0] == 16) {
									tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - BAT_CELL_NUM_S1 - 1;
								} else {
									tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
								}
							#else
								tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
							#endif
							g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
							ret = 1;
						}
					}
				}
			}

			//discharge 1   
			//充电/静置状态下，只看压差阈值就行；放电状态下，压差阈值和 3.4V 必须同时满足 lsy20261130
			if( (g_Data.Sys.CellMax >= (g_Data.Sys.CellAvgVolt + u16BalDiff))
			 && ((DISCHG_MODE != g_Data.Sys.gbBattSta) || (g_Data.Sys.CellMax >= 3400)) )   
			{
				g_Ctrl.BalDischgPackNum[0] = g_Data.Sys.CellMaxPack; //电池包号 必须 >0
				#if (BAT_CELL_NUM_S1 != 0)
					if(g_Ctrl.BalDischgPackNum[0] == 16) {
						tmp = g_Data.Sys.CellMaxPackNum + 16 - BAT_CELL_NUM_S1 - 1;
					} else {
						tmp = g_Data.Sys.CellMaxPackNum + 16 - g_Para.basic.CellNum - 1;
					}
				#else
					tmp = g_Data.Sys.CellMaxPackNum + 16 - g_Para.basic.CellNum - 1;
				#endif
				g_Ctrl.BalDischg[0]	  =	((u16)1<<tmp);
			}
			//discharge 2
			//充电/静置状态下，只看压差阈值就行；放电状态下，压差阈值和 3.4V 必须同时满足 lsy20261130
			if( (g_Data.Sys.CellMaxPos2 >= (g_Data.Sys.CellAvgVolt + u16BalDiff))
			 && ((DISCHG_MODE != g_Data.Sys.gbBattSta) || (g_Data.Sys.CellMaxPos2 >= 3400)) ) 
			{
				g_Ctrl.BalDischgPackNum[1] = g_Data.Sys.CellMaxPackPos2; //电池包号 必须 >0
				#if (BAT_CELL_NUM_S1 != 0)
					if(g_Ctrl.BalDischgPackNum[1] == 16) {
						tmp = g_Data.Sys.CellMaxPackNumPos2 + 16 - BAT_CELL_NUM_S1 - 1;
					} else {
						tmp = g_Data.Sys.CellMaxPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
					}
				#else
					tmp = g_Data.Sys.CellMaxPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
				#endif
				g_Ctrl.BalDischg[1]	  =	((u16)1<<tmp);
			}
			
			if(g_Ctrl.BalDischg[0] != 0)
			{
				if(   (g_Ctrl.BalChg[0] == 0)
					&&(g_Ctrl.BalDischgPackNum[0] != g_Data.Sys.CellMinPack)
					)
				{//没有均充，且最小电芯包号与 最大电芯包号 不一样
					if(  (g_Data.Pack[g_Data.Sys.CellMinPack-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
						 &&(g_Data.Pack[g_Data.Sys.CellMinPack-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
					{
						g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPack; //给最低电芯充
						#if (BAT_CELL_NUM_S1 != 0)
							if(g_Ctrl.BalChgPackNum[0] == 16) {
								tmp = g_Data.Sys.CellMinPackNum + 16 - BAT_CELL_NUM_S1 - 1;
							} else {
								tmp = g_Data.Sys.CellMinPackNum + 16 - g_Para.basic.CellNum - 1;
							}
						#else
							tmp = g_Data.Sys.CellMinPackNum + 16 - g_Para.basic.CellNum - 1;
						#endif
						g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
						ret = 1;
					} else {
						g_Ctrl.BalDischgPackNum[0] = 0;
						g_Ctrl.BalDischg[0]	  =	0;
						ret = 0;//取消均衡
					}
				}else if(   (g_Ctrl.BalChg[0] == 0)
								 &&(g_Ctrl.BalDischgPackNum[0] == g_Data.Sys.CellMinPack)
					)
				{//没有均充，且最小电芯包号与 最大电芯包号 一样，则给次最低电芯充电
					if(  (g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalFailCnt < PACK_BAL_FAIL_MAX_CNT)
						 &&(g_Data.Pack[g_Data.Sys.CellMinPackPos2-1].BalPauseCnt < PACK_BAL_PAUSE_MAX_CNT))
					{
						g_Ctrl.BalChgPackNum[0] = g_Data.Sys.CellMinPackPos2; //给次最低电芯充
						#if (BAT_CELL_NUM_S1 != 0)
							if(g_Ctrl.BalChgPackNum[0] == 16) {
								tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - BAT_CELL_NUM_S1 - 1;
							} else {
								tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
							}
						#else
							tmp = g_Data.Sys.CellMinPackNumPos2 + 16 - g_Para.basic.CellNum - 1;
						#endif
						g_Ctrl.BalChg[0]	 	 =	((u16)1<<tmp);
						ret = 1;
					}else {
						g_Ctrl.BalDischgPackNum[0] = 0;
						g_Ctrl.BalDischg[0]	  =	0;
						ret = 0;//取消均衡
					}
				}else if((g_Ctrl.BalChg[0] != 0)&&(g_Ctrl.BalDischgPackNum[0] == g_Ctrl.BalChgPackNum[0]))
				{//有均充，且均充电芯包号 与 均放 电芯包号 一样，则取消均放
					g_Ctrl.BalDischgPackNum[0] = 0;
					g_Ctrl.BalDischg[0]	  =	0;
				}
			}
			
			if(g_Ctrl.BalDischg[1] != 0)
			{
				if(g_Ctrl.BalDischg[0] == 0)
				{//有均充，且均充电芯包号 与 均放 电芯包号 不一样，则均放2信息复制给均放1，取消均放2。
					if((g_Ctrl.BalChg[0] != 0) && (g_Ctrl.BalDischgPackNum[1] != g_Ctrl.BalChgPackNum[0]) )
					{
						g_Ctrl.BalDischgPackNum[0] = g_Ctrl.BalDischgPackNum[1]; //电池包号 必须 >0
						g_Ctrl.BalDischg[0]	       = g_Ctrl.BalDischg[1];
					}
					g_Ctrl.BalDischgPackNum[1] 	= 0;
					g_Ctrl.BalDischg[1]  		= 0;
				}else if(  (g_Ctrl.BalChg[1] == 0)
								 ||(g_Ctrl.BalDischgPackNum[1] == g_Ctrl.BalChgPackNum[1])
								)
				{//均充2没有  或者 与此均充2电芯包号一样，则取消次均放
					g_Ctrl.BalDischgPackNum[1] 	= 0;
					g_Ctrl.BalDischg[1]  		= 0;
				}
			}
		}
	}
	
	return ret;
}

/**
 * @brief  balance control
 * @param  None
 * @return None
 */
void PACK_BalCtrl(void)
{
	static u32 s_BalT = 0;
	static u8  s_BalDischgStopCnt = 0;//均衡放电停止命令次数。
	s8 s8Tmp;
	u32 u32Tmp;
	
	PACK_BalTimeStat();	//统计每颗电芯均充均放时间 lsy20261130
	
	if((g_Ctrl.BalPowEn == 0))  //均衡电源禁能
	{
		m_u16BalState = PACK_BAL_IDEL;
	}
		
	switch(m_u16BalState)
	{
	case PACK_BAL_IDEL:	//空闲
		if(g_Ctrl.BalPowEn == 1)//均衡电源使能
		{
			if(g_Ctrl.BalPowStartDly == 0) {
				g_Ctrl.BalPowStartDly++;
				s_BalT = Timer_GetMs();
				HEAT_CTRL(ON);		//HEAT//for start balance power.
			}			  

			if(  ((g_Data.Sys.CellAvgVoltPos > 3400) && ((CHARGE_MODE==g_Data.Sys.gbBattSta)||(WAIT_DIS_MODE==g_Data.Sys.gbBattSta)))
			   ||((g_Data.Sys.CellAvgVoltPos <= 2800))	//&& (DISCHG_MODE==g_Data.Sys.gbBattSta))
			)
			{
				u32Tmp = PACK_BAL_INTERVAL_2;
			} else {
				u32Tmp = PACK_BAL_INTERVAL;
			}
			
			if(g_Ctrl.BalPowStartDly < 10){
			  u32Tmp = 1000;
			}
			
			if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= u32Tmp) 
			{
				if(g_Ctrl.BalPowStartDly < 10) { //均衡电源开启需要10s,这里做更长点延时
					g_Ctrl.BalPowStartDly++;
					s_BalT = Timer_GetMs();
				} else {
					m_u16BalState = PACK_BAL_START_SAMP;
				}
			}
		} else{
			if(g_Ctrl.BalPowStartDly > 0) {
				HEAT_CTRL(OFF);//HEAT//for stop balance power.
			}
			g_Ctrl.BalPowStartDly = 0;
		}
		break;
	
	case PACK_BAL_START_SAMP:	//开始同步采样
		s_BalDischgStopCnt = 0;
		PACK_ClearSyncSampSta();//清除同步采样完成标志。
		g_Ctrl.CmdSyncSamp = 1;//下发同步采样命令
		s_BalT = Timer_GetMs();
		m_u16BalState = PACK_BAL_WAIT_SAMP;
		break;
	
	case PACK_BAL_WAIT_SAMP:	//等待同步采样完成
		if(1 == PACK_QuerySyncSampSta()) {
		//	PACK_ClearSyncSampSta();//清除同步采样完成标志。
			m_u16BalState = PACK_BAL_JUDGE;
		} else if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_SYNC_SAMP_TOUT)
		{
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_START_SAMP;

		}
		break;
	case PACK_BAL_JUDGE:		//均衡判断
		if(1 == PACK_BalJudge()) 
		{	
			g_Ctrl.CmdBal[0] = PACK_BAL_CMD_CHG;//上位机下发的均衡充 命令标志.
			s8Tmp = CHECK_findBalNum(g_Ctrl.BalChg[0]);
			g_s8TmpMinC[0] = s8Tmp-3;//均衡充电电芯号码
			g_s8TmpMaxC[0] = s8Tmp+1;
			if(g_Ctrl.BalChgPackNum[1] != 0) {
				g_Ctrl.CmdBal[1] = PACK_BAL_CMD_CHG;//上位机下发的均衡充 命令标志.
				s8Tmp = CHECK_findBalNum(g_Ctrl.BalChg[1]);
				g_s8TmpMinC[1] = s8Tmp-3;//均衡充电电芯号码
				g_s8TmpMaxC[1] = s8Tmp+1;
			}
			
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_CHG_F;
		} else {
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_IDEL;
		}
		break;
	case PACK_BAL_WAIT_CHG_F:		//等待均充标志
		if(g_Ctrl.BalChg[0] == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg)
		{
			s8Tmp = 1;
			//如果有第2个均充，等待第二个均充标志
			if(g_Ctrl.BalChgPackNum[1] != 0) {
				if(g_Ctrl.BalChg[1] != g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalStaChg) {
					s8Tmp = 0;
				}
			}
			
			if(s8Tmp == 1) {
				if(g_Ctrl.BalDischgPackNum[0] != 0) { //均衡放
					g_Ctrl.CmdBal[0] = PACK_BAL_CMD_DISCHG;//上位机下发的均衡放 命令标志.
					s8Tmp = CHECK_findBalNum(g_Ctrl.BalDischg[0]);
					g_s8TmpMinD[0] = s8Tmp-3;//均衡放电电芯号码
					g_s8TmpMaxD[0] = s8Tmp+1;
					if(g_Ctrl.BalDischgPackNum[1] != 0) { //均衡放
						g_Ctrl.CmdBal[1] = PACK_BAL_CMD_DISCHG;//上位机下发的均衡放 命令标志.
						s8Tmp = CHECK_findBalNum(g_Ctrl.BalDischg[1]);
						g_s8TmpMinD[1] = s8Tmp-3;//均衡放电电芯号码
						g_s8TmpMaxD[1] = s8Tmp+1;
					}
					
					s_BalT = Timer_GetMs();
					m_u16BalState = PACK_BAL_WAIT_DISCHG_F;
				} else { //等待均衡充 结束
					s_BalT = Timer_GetMs();
					m_u16BalState = PACK_BAL_CHG_KEEP;
				}
			}
		}
		
		if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_CMD_TOUT)
		{
			PACK_SetBalStop(PACK_BAL_CMD_CHG_STOP);
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_VOLT_DROP;
		}
		break;
	
	case PACK_BAL_CHG_KEEP:			//均充保持
		s8Tmp = 0;
		if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg)//第1个均充停止了，异常停止
		{
			s8Tmp = 1;
			g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalFailCnt++;//均衡启动失败计数器。
			if(g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalFailCnt >= PACK_BAL_FAIL_MAX_CNT)
			{
				fnWarnRecStore(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[0]);
				fnCurAlm_AddOne(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[0]);	
				g_Data.Sys.BalFailPack |= ((u32)1 << (g_Ctrl.BalChgPackNum[0]-1));				
			}
		}
		if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg2)//第1个均充停止了，充到截止电压了
		{
			s8Tmp = 1;
			g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalPauseCnt++;//均衡暂停计数器
		}
		
		if(   (Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_CHG_TOUT)
			||(s8Tmp == 1)
		   )
		{
			PACK_SetBalStop(PACK_BAL_CMD_CHG_STOP);
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_CHG_F_CLR;
		}
		break;
	
	case PACK_BAL_WAIT_DISCHG_F:	//等待均放标志
		if(g_Ctrl.BalDischg[0] == g_Data.Pack[g_Ctrl.BalDischgPackNum[0]-1].BalStaDischg)
		{
			s8Tmp = 1;
			//如果有第2个均放，等待第2个均放标志
//			if(g_Ctrl.BalDischgPackNum[1] != 0) {
//				if(g_Ctrl.BalDischg[1] != g_Data.Pack[g_Ctrl.BalDischgPackNum[1]-1].BalStaDischg) {
//					s8Tmp = 0;
//				}
//			}
			
			if(s8Tmp == 1) {
				s_BalT = Timer_GetMs();
				m_u16BalState = PACK_BAL_DISCHG_KEEP;
			}
		}
		
		if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_CMD_TOUT)
		{
			PACK_SetBalStop(PACK_BAL_CMD_DISCHG_STOP);
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_DISCHG_F_CLR;
		}
		break;
	
	case PACK_BAL_DISCHG_KEEP:		//均放保持
		s8Tmp = 0;
		if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg)//第1个均充停止了
		{
			s8Tmp = 1;
			g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalFailCnt++;//均衡启动失败计数器。
			if(g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalFailCnt >= PACK_BAL_FAIL_MAX_CNT)
			{
				fnWarnRecStore(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[0]);
				fnCurAlm_AddOne(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[0]);
				g_Data.Sys.BalFailPack |= ((u32)1 << (g_Ctrl.BalChgPackNum[0]-1));				
			}
		}
		
		if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg2)//第1个均充停止了，充到截止电压了
		{
			s8Tmp = 1;
			g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalPauseCnt++;//均衡暂停计数器
		}
		
		//第2个均放正在工作，第2个均充停止了，则发送停止均衡命令
		if(g_Ctrl.BalDischgPackNum[1] != 0) {
			if(0 != g_Data.Pack[g_Ctrl.BalDischgPackNum[1]-1].BalStaDischg) {
				if(g_Ctrl.BalChgPackNum[1] != 0) {
					if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalStaChg) {
						s8Tmp = 1;
						//均衡启动失败计数器。
						g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalFailCnt++;
						if(g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalFailCnt >= PACK_BAL_FAIL_MAX_CNT)
						{
							fnWarnRecStore(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[1]);
							fnCurAlm_AddOne(BALANCE_CHG_FAIL, g_Ctrl.BalChgPackNum[1]);
							g_Data.Sys.BalFailPack |= ((u32)1 << (g_Ctrl.BalChgPackNum[1]-1));				
						}
					}
					
					if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalStaChg2) {
						s8Tmp = 1;
						//均衡暂停计数器
						g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalPauseCnt++;
					}
				}
			}
		}
		
#if (BOARD_V02 == 1)
		if(g_Data.Sys.RelaySta & IN_ISO)	//48v母线电压>65v，则停止均衡
#else 
		if(g_Data.Sys.RelaySta & IN_BAL_OV)	//48v母线电压>65v，则停止均衡
#endif
		{
			s8Tmp = 1;
		}
		
		if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_DISCHG_TOUT)
		{
			s8Tmp = 1;
		}
		
		if(s8Tmp == 1) {
			PACK_SetBalStop(PACK_BAL_CMD_DISCHG_STOP);
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_DISCHG_F_CLR;
		}
		break;
	
	case PACK_BAL_WAIT_DISCHG_F_CLR://等待均放标志清零
		if(0 == g_Data.Pack[g_Ctrl.BalDischgPackNum[0]-1].BalStaDischg)
		{
			s8Tmp = 1;
			//如果有第二个均放，则查询
			if(g_Ctrl.BalDischgPackNum[1] != 0) {
				if(0 != g_Data.Pack[g_Ctrl.BalDischgPackNum[1]-1].BalStaDischg) {
					s8Tmp = 0;
				}
			}
			
			if(s8Tmp == 1) {
				PACK_SetBalStop(PACK_BAL_CMD_CHG_STOP);
				s_BalT = Timer_GetMs();
				m_u16BalState = PACK_BAL_WAIT_CHG_F_CLR;
			}
		} else if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_CMD_TOUT)
		{
			if(s_BalDischgStopCnt >= 1) { //均衡放电停止命令次数。
				PACK_SetBalStop(PACK_BAL_CMD_CHG_STOP);
				s_BalT = Timer_GetMs();
				m_u16BalState = PACK_BAL_WAIT_CHG_F_CLR;
			} else {
				PACK_SetBalStop(PACK_BAL_CMD_DISCHG_STOP);//再发一次关均放命令
				s_BalDischgStopCnt++;
				
				s_BalT = Timer_GetMs();
				m_u16BalState = PACK_BAL_WAIT_DISCHG_F_CLR;
			}
		}
		break;
	
	case PACK_BAL_WAIT_CHG_F_CLR:	//等待均充标志清零
		if(0 == g_Data.Pack[g_Ctrl.BalChgPackNum[0]-1].BalStaChg)
		{
			s8Tmp = 1;
			//如果有第2个均充，等待第二个均充标志
//			if(g_Ctrl.BalChgPackNum[1] != 0) {
//				if(0 != g_Data.Pack[g_Ctrl.BalChgPackNum[1]-1].BalStaChg) {
//					s8Tmp = 0;
//				}
//			}
			
			if(s8Tmp == 1) {
				s_BalT = Timer_GetMs();
				m_u16BalState = PACK_BAL_WAIT_VOLT_DROP;
			}
		} else if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_CMD_TOUT)
		{
			PACK_SetBalStop(PACK_BAL_CMD_CHG_STOP);
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_WAIT_VOLT_DROP;
		}
		break;
	case PACK_BAL_WAIT_VOLT_DROP:
		if(Timer_GetMsDif(s_BalT, Timer_GetMs()) >= PACK_BAL_V_DROP_TIM)
		{
			s_BalT = Timer_GetMs();
			m_u16BalState = PACK_BAL_IDEL;
		}
		break;
	default:
		s_BalT = Timer_GetMs();
		m_u16BalState = PACK_BAL_IDEL;
		break;
	}
	
}


/**
 * @brief  balance beteen packs//包间均衡判断
 * @param  None
 * @return None
 */
void PACK_BalBetweenPacks(void)	
{
	u16 i;
	u16 u16PackVoltMin;//最低包电压
	u32 PackNumBit = 0;//每一位代表一个电池包。
	
	if(  (g_Data.Sys.BattAlarmSta.OtherSta.Bit.Fire_Abnormal == 1)//出现消防异常时,直接关闭风机
	   ||(g_Data.Sys.gbBattSta == STANDBY_MODE)
	   ||(g_Data.Sys.gbBattSta == WAIT_CHG_MODE)
	   ||(g_Data.Sys.gbBattSta == LOCK_MODE)
	   ||(g_Data.Sys.PackCommErrAlm != 0)
	   ||(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_F_Dis)
	   ||(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_UV_F_Dis))	
	{
		g_Data.Flags.BalFanEn = 0;//关闭风机
	} else {
		u16PackVoltMin = g_Data.Sys.PackVolt[0];
		for(i=1; i<g_Para.basic.packNum; i++) 
		{
			if(u16PackVoltMin > g_Data.Sys.PackVolt[i])
			{
				u16PackVoltMin = g_Data.Sys.PackVolt[i];
			}
		}
		
		u16PackVoltMin = (u16PackVoltMin + g_Para.basic.moduleUnbal);//单位 mV
		for(i=0; i<g_Para.basic.packNum; i++) {
			if( ((g_Data.Flags.BalFanEn>>i)&0x01) == 0x00)//风机停止
			{
				if(g_Data.Sys.PackVolt[i] > u16PackVoltMin)
				{
					PackNumBit |= ((u32)1<<i);
				}
			} else if( ((g_Data.Flags.BalFanEn>>i)&0x01) == 0x01)//风机运行中，均衡中
			{
				if((g_Data.Sys.PackVolt[i]+50) > u16PackVoltMin)//回差50mV//
				{
					PackNumBit |= ((u32)1<<i);
				}
			}
		}
		
		g_Data.Flags.BalFanEn = PackNumBit;
	}
}


