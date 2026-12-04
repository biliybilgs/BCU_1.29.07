#include "stm32f10x.h"
#include "stm32lib.h"
#include "timer.h"
#include "Modbus.h"
#include "uart.h"
#include "CommonDefine.h"
#include "delay.h"
#include "gpio.h"
#include "Third.h"
#include "Global.h"
#include "datasave.h"
#include "Pack.h"
#include "BmsCtrl.h"
#include "Check.h"	//引入CHECK_findBalNum函数声明，供均衡时间查询使用 lsy20261130
extern u8 m_CurrHighTH; 
extern u8 m_CurrLowTH;

extern float g_BatCapBaseOnTemp;
extern u8 s_PcsConsumption;
TUART_HOST 			HostComm;

union  DISCRETE_DATA	DiscreteData;

void fnErrCodeHost(void);
void Modbus_GetDiscreteData(void);
void Modbus_GetAnalogData(void);
void Modbus_GetAlarmData(void);
void Modbus_GetPackData(u16 i);
void Modbus_GetParallelData(void);
void Modbus_GetSoftVersion(void);
void Modbus_DebugData(void);

void MODBUS_InitData(void)
{
	HostComm.pbBufHead = (u8 *)&HostComm.ReceBuf;
	HostComm.pbBufTail = (u8 *)&HostComm.ReceBuf;
	HostComm.pbBufDeal = (u8 *)&HostComm.ReceBuf;
	HostComm.pbRptr 	 = (u8 *)&HostComm.ReceBuf;
	HostComm.ReceSta = 0;
	HostComm.ReceDone = 0;
	HostComm.RcvFreamCnt = 0;
	HostComm.InitOk = 1;	//0:初始化未完成；1：初始化完成
	
	UART2_485_SND_DIS();//485 send disenable
}

//Modbus process
void MODBUS_Process(void)
{
	MODBUS_RcvJudgeFrame();
	MODBUS_SndDeal();
}

//Modbus receive frame
void MODBUS_RcvJudgeFrame(void)
{
	u8 *pbySur, *pbyDes;
//	u8 u8Tmp;
	static u8 byCmd,byLen,byByteNum,ReceByteCnt;
	static u8 CrcChkHi = 0, CrcChkLo;
	static u16 CrcChk = 0;

	//判帧
	while(HostComm.pbBufDeal != HostComm.pbRptr)
	{
		switch(HostComm.ReceSta)
		{
		case 0:
			if(*HostComm.pbBufDeal == (g_Para.basic.SYS_ID))
			{
				HostComm.pbBufHead = HostComm.pbBufDeal;
				HostComm.ReceSta++;
			}
			break;
		case 1:
			byCmd = *HostComm.pbBufDeal;
			switch(byCmd)
			{
				case MODBUS_READ_DISCRETE_REGS:
				case MODBUS_READ_HOLD_REGS:
				case MODBUS_READ_INPUT_REGS:	
				case MODBUS_WRITE_HOLD_REGS:		//写单个寄存器
				case MODBUS_WRITE_DEBUG_REGS:
						byLen = 4;
						HostComm.ReceSta = 2;
					break;
				default : 
					fnErrCodeHost();
			}
			break;
		case 2:
			if(byLen)
			{
				byLen --;
			}else
			{
				HostComm.ReceSta = 6;
			}
			break;
		case 3:
			if(byLen)
			{
				byLen --;
			}else
			{
				byByteNum = *HostComm.pbBufDeal;//字节数
				HostComm.ReceSta = 5;
			}
			break;		
		case 5:
			if(byByteNum)
			{
				byByteNum --;
			}else
			{
				HostComm.ReceSta = 6;
			}
			break;
		case 6:
			ReceByteCnt=0;

			HostComm.pbBufTail = HostComm.pbBufDeal;
			pbySur = HostComm.pbBufHead;
			pbyDes = HostComm.DealBuf;
			
			do
			{
				*pbyDes++ = *pbySur++;
				ReceByteCnt++;
				if( pbyDes >= HostComm.DealBuf + DEAL_BUF_LEN)
				{
					pbyDes = HostComm.DealBuf;					
				}

				if(pbySur >= HostComm.ReceBuf + RECE_BUF_LEN)
				{
					pbySur = HostComm.ReceBuf;					
				}
			}while(pbySur !=  HostComm.pbBufTail);

			*pbyDes = *HostComm.pbBufTail;

			CrcChk = ModbusCRC(HostComm.DealBuf, ReceByteCnt-1);
			CrcChkHi = (uint8_t)(CrcChk >> 8);
			CrcChkLo = (uint8_t)CrcChk;		
							
			if((HostComm.DealBuf[ReceByteCnt-1] == CrcChkLo) && (HostComm.DealBuf[ReceByteCnt] == CrcChkHi))
			{
				HostComm.ReceDone = 1;
				ReceByteCnt = 0;					
			}else
			{
				fnErrCodeHost();
			}

			HostComm.ReceSta = 0;
			break;
		default:
			break;
		}

		HostComm.pbBufDeal++;
		if(HostComm.pbBufDeal >= (HostComm.ReceBuf + RECE_BUF_LEN))
		{
			HostComm.pbBufDeal = HostComm.ReceBuf;				
		}
	}
}

//Modbus process
void MODBUS_SndDeal(void)
{
	u8 byRecCmd, byRecIsOK = 0, i;
	u16 byRecStaAdr, byRecRegNum;

	if(HostComm.ReceDone)		//如果接收完成
	{
		HostComm.ReceDone = 0;

		HostComm.RcvFreamCnt++;
		
		for(i=0; i<4; i++)
		{
			if(!byRecIsOK)
			{
				switch(i)
				{
					case 0:
						byRecCmd = HostComm.DealBuf[1];
					
						if((byRecCmd == MODBUS_READ_DISCRETE_REGS)
						||(byRecCmd == MODBUS_READ_INPUT_REGS)
						||(byRecCmd == MODBUS_READ_HOLD_REGS)
						||(byRecCmd == MODBUS_WRITE_HOLD_REGS)
						||(byRecCmd == MODBUS_WRITE_DEBUG_REGS))
						{
							byRecIsOK = 0;
						}else
						{
							byRecIsOK = CMD_ERR;//命令错误
						}					
						break;
					case 1:	//判断起始地址范围
						byRecStaAdr = (((uint16_t)HostComm.DealBuf[2]) << 8) | HostComm.DealBuf[3]; 			
						
						if(byRecCmd == MODBUS_READ_DISCRETE_REGS)//离散数据
						{
							if(byRecStaAdr <= 214)
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_READ_INPUT_REGS)
						{
							if(  (byRecStaAdr <= 0x03FF)	//系统数据
							   ||((byRecStaAdr >= 0x0500) && (byRecStaAdr <= 0x05FF))
							)
							{
								byRecIsOK = 0;	
							}else if(((byRecStaAdr >= 0x0500) && (byRecStaAdr <= 0x05FF)))
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_READ_HOLD_REGS)
						{
							if(((byRecStaAdr >= 0x0400) && (byRecStaAdr <= 0x04FF)))
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_WRITE_HOLD_REGS)
						{
							if((byRecStaAdr >= 0x0400) && (byRecStaAdr <= 0x04FF))	
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_WRITE_DEBUG_REGS)
						{
							if((byRecStaAdr <= 0x0FFF))	
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}
						break;
					case 2://判断读取的寄存器个数，最大123个
						if((byRecCmd == MODBUS_READ_DISCRETE_REGS) 
						|| (byRecCmd == MODBUS_READ_INPUT_REGS) 
						|| (byRecCmd == MODBUS_READ_HOLD_REGS)
						|| (byRecCmd == MODBUS_WRITE_DEBUG_REGS))
						{
							byRecRegNum = (((uint16_t)HostComm.DealBuf[4]) << 8) | HostComm.DealBuf[5];
							
							if(byRecRegNum <= MAX_REG_NUM)
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = REG_NUM_ERR;
							}							
						}
						break;
					case 3:
						byRecRegNum = (((uint16_t)HostComm.DealBuf[4]) << 8) | HostComm.DealBuf[5];
						if(byRecCmd == MODBUS_READ_DISCRETE_REGS)
						{
							if((byRecStaAdr + byRecRegNum - 1) <= 214)
							{
								byRecIsOK = 0;
							}else {
								byRecIsOK = END_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_READ_INPUT_REGS)
						{
							if(  ((byRecStaAdr + byRecRegNum - 1) <= 0x03FF)
							   ||(((byRecStaAdr + byRecRegNum - 1) >= 0x0500) && ((byRecStaAdr + byRecRegNum - 1) <= 0x05FF))
							)
							{
								byRecIsOK = 0;
							}else {
								byRecIsOK = END_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_READ_HOLD_REGS)
						{
							if((byRecStaAdr + byRecRegNum - 1) <= 0x04FF)
							{
								byRecIsOK = 0;
							}else
							{
								byRecIsOK = END_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_WRITE_HOLD_REGS)
						{
							if(((byRecStaAdr) >= 0x0400) && ((byRecStaAdr) <= 0x04FF))
							{
								byRecIsOK = 0;
								byRecRegNum =(((uint16_t)HostComm.DealBuf[4]) << 8) | HostComm.DealBuf[5];
								MODBUS_SysDataCtrl(byRecStaAdr, (uint8_t*)&HostComm.DealBuf[4], 1, MODBUS_WRITE_HOLD_REGS);
							}else
							{
								byRecIsOK = END_ADR_ERR;
							}
						}else if(byRecCmd == MODBUS_WRITE_DEBUG_REGS)	//调试
						{
							if((byRecStaAdr + byRecRegNum - 1) <= 0x0FFF)
							{
								byRecIsOK = 0;
							}else
							{
								byRecIsOK = END_ADR_ERR;
							}
						}
						break;
				}
			}
		}
		MODBUS_Send(byRecCmd, byRecStaAdr, byRecRegNum, byRecIsOK);
	}
	
}

//Modbus send
void MODBUS_Send(u8 byCmd, u16 byRegAdr, u16 byRegNum, u8 IsOK)
{
	uint8_t  *pbyStartAddr;
  	uint16_t i=0, byRegByteNum=0, iCrcChk=0;
	u16 u16Remainder;//寄存器个数 余数
	u16 u16RemainderAddr;//起始地址 余数
	u16 u16Integer;//起始地址整数

	HostComm.pbSendPtr = (uint8_t *)&HostComm.SendBuf;
	pbyStartAddr = HostComm.pbSendPtr;
	
	*HostComm.pbSendPtr++ = g_Para.basic.SYS_ID;   // Station ID
	
	if(!IsOK)
	{
		*HostComm.pbSendPtr++ = byCmd;
		
		switch(byCmd)
		{
			case MODBUS_READ_DISCRETE_REGS:
				//临时数组赋值-离散数据
				Modbus_GetDiscreteData();
				break;
			case MODBUS_READ_INPUT_REGS:
				//临时数组赋值-系统数据
				Modbus_GetAnalogData();
				Modbus_GetAlarmData();
				//版本号
			    Modbus_GetSoftVersion();
				Modbus_DebugData();
				//临时数组赋值-单体数据
				for(i=0; i<20; i++)
				{
					Modbus_GetPackData(i);
				}
				//临时数组赋值-并机数据
				Modbus_GetParallelData();
				break;
			case MODBUS_READ_HOLD_REGS:
				//临时数组赋值-系统参数(0x400-0x45B)
				MemPtrSet((uint8_t*)&HostComm.TempBuf[1024], (uint8_t*)&g_Para.basic.LANG, sizeof(TERM_CONFIG_PARA_T));
				//临时数组赋值-校准参数(0x4C0-0x4CD)
				MemPtrSet((uint8_t*)&HostComm.TempBuf[1216], (uint8_t*)&g_Para.adj.VOLT_POS, sizeof(TERM_ADJ_PARA));
				//临时数组赋值-能量参数(0x4E0-0x4E8)
				HostComm.TempBuf[1248] = g_Data.Sys.SocPos;
				HostComm.TempBuf[1249] = g_Data.Sys.SohPos;
				HostComm.TempBuf[1250] = g_Data.Sys.ChgCntTotal;//总充电次数
				HostComm.TempBuf[1251] = g_Data.Sys.DisCntTotal;//总放电次数
				HostComm.TempBuf[1252] = g_Data.Sys.ChgPowerTotal & 0xFFFF;//总充电电量
				HostComm.TempBuf[1253] = g_Data.Sys.ChgPowerTotal >> 16;
				HostComm.TempBuf[1254] = g_Data.Sys.DisPowerTotal & 0xFFFF;//总放电电量
				HostComm.TempBuf[1255] = g_Data.Sys.DisPowerTotal >> 16;
				break;
		}
		
		switch(byCmd)
		{
			case MODBUS_READ_DISCRETE_REGS:
				u16Remainder = (byRegNum & 0x0007);//寄存器个数余数
				if(u16Remainder > 0) {
					byRegByteNum = 1;
				}else {
					byRegByteNum = 0;
				}
				byRegByteNum += (byRegNum>>3);//byRegNum*2;
				*HostComm.pbSendPtr++ = byRegByteNum;	//字节数

				u16Integer = (byRegAdr>>3);//起始地址整数
				u16RemainderAddr = (byRegAdr & 0x0007);//起始地址余数
				
				for(i=0; i<byRegByteNum; i++)
				{
					if(u16Remainder > 0)
					{
						*HostComm.pbSendPtr++ =  (DiscreteData.All[u16Integer +i] >> u16RemainderAddr) 
											   + (DiscreteData.All[u16Integer +i+1] << (8-u16RemainderAddr));
					}else {
						*HostComm.pbSendPtr++ = DiscreteData.All[u16Integer]; 
					}						
				}
				break;
			case MODBUS_READ_INPUT_REGS:		
				byRegByteNum = byRegNum*2;
				*HostComm.pbSendPtr++ = byRegByteNum;	//字节数
			
				for(i=byRegAdr; i<(byRegAdr+byRegNum); i++)
				{
					*HostComm.pbSendPtr++ = (uint8_t)(HostComm.TempBuf[i] >> 8);  //高8位
					*HostComm.pbSendPtr++ = (uint8_t)(HostComm.TempBuf[i]);					
				}					
				break;
			case MODBUS_READ_HOLD_REGS:
				byRegByteNum = byRegNum*2;
				*HostComm.pbSendPtr++ = byRegByteNum;	//字节数

				for(i=byRegAdr; i<(byRegAdr+byRegNum); i++)
				{
					*HostComm.pbSendPtr++ = (uint8_t)(HostComm.TempBuf[i] >> 8);  //高8位
					*HostComm.pbSendPtr++ = (uint8_t)(HostComm.TempBuf[i]);					
				}
				break;
			case MODBUS_WRITE_DEBUG_REGS:
				byRegByteNum = byRegNum;
				*HostComm.pbSendPtr++ = byRegByteNum;	//字节数
			
				for(i=byRegAdr; i<(byRegAdr+byRegNum); i++)
				{
					*HostComm.pbSendPtr++ = (uint8_t)(*(vu32*)(0x20000000 + i));				
				}
				break;
			case MODBUS_WRITE_HOLD_REGS:	
			   *HostComm.pbSendPtr++ = (uint8_t)(byRegAdr >> 8);
			   *HostComm.pbSendPtr++ = (uint8_t)(byRegAdr);
			   *HostComm.pbSendPtr++ = (uint8_t)(byRegNum >> 8);
			   *HostComm.pbSendPtr++ = (uint8_t)(byRegNum);			
				break;
		}
	}else
	{
		*HostComm.pbSendPtr++ = byCmd | 0x80;
		*HostComm.pbSendPtr++ = IsOK;
	}
	
	iCrcChk = ModbusCRC((uint8_t*)HostComm.SendBuf, HostComm.pbSendPtr-pbyStartAddr);
	*HostComm.pbSendPtr++ = (uint8_t)iCrcChk;
	*HostComm.pbSendPtr++ = (uint8_t)(iCrcChk >> 8);
	
	HostComm.SendLen = HostComm.pbSendPtr - pbyStartAddr;
	HostComm.pbSendPtr = HostComm.SendBuf;
	
	UART2_485_SND_EN();	//485发送使能
	
	while(RESET == USART_GetFlagStatus(USART2, USART_FLAG_TXE));//等待发送完成	
	USART_SendData(USART2, *HostComm.pbSendPtr++);	
	//只要发送寄存器为空，就会一直有中断，因此，要是不发送数据时，把发送中断关闭，只在开始发送时才打开
	USART_ITConfig(USART2, USART_IT_TC, ENABLE);
	HostComm.SendLen--;	

}


u8 MODBUS_SysDataCtrl(u16 Reg, u8 *DataPtr, u16 DataNum, u16 Cmd)
{
	u16 *TempPtr;
	s16 TempData=0;
	u16 ParamIndex = 0;
	TempData = (*DataPtr << 8) + *(DataPtr+1);
	if(Cmd == MODBUS_WRITE_HOLD_REGS)
	{
		if(Reg == 0x453){
			g_Para.basic.TestModeEn = (u16)TempData;
		}else if(Reg == 0x459) {	//恢复出厂设置，0xAA55有效
			g_Para.basic.FactoryReset = (u16)TempData;
			if(g_Para.basic.FactoryReset == 0xAA55) {
				g_Para.basic.FactoryReset = 1;
				InitFactSetPara();//恢复出厂设置
			}
		}else if(Reg == 0x45A) {	//复位控制，0xAA55有效
			g_Para.basic.ResetCtrl = (u16)TempData;
			if(g_Para.basic.ResetCtrl == 0xAA55) {
				g_Data.Flags.Reset = 1;
			}
		}else if(Reg == 0x45B) {	//测试io时，不用更新eeprom
			if(g_Data.Sys.gbBattSta == TEST_MODE)
			{
				GPIO_Test((u16)TempData);//测试板子的输出IO。
			}
		}else if(Reg == 0x462)
		{
			g_Para.basic.TurnOnOutput = (u16)TempData;
			if((g_Para.basic.TurnOnOutput == 0xA55A)&&(g_Data.Sys.gbBattSta == WAIT_CHG_MODE))
			{
				g_BmsCtrlCtx.setBMSForceOutput = 1;
			}else
			{
				g_BmsCtrlCtx.setBMSForceOutput = 0;
			}
		}else if(Reg == 0x463)//强制断开输出
		{
			g_Para.basic.TurnOffOutput = (u16)TempData;
			if((g_Para.basic.TurnOffOutput == 0xA55A)&&(g_Data.Sys.gbBattSta != WAIT_CHG_MODE))
			{
				g_BmsCtrlCtx.setBmsTurnOffOutput = 1;
			}else
			{
				g_BmsCtrlCtx.setBmsTurnOffOutput = 0;
			}
		}else if((Reg >= WRITE_HOLD_REGS_ADDR_START) && (Reg <= WRITE_HOLD_REGS_ADDR_END))
		{
			ParamIndex = Reg - WRITE_HOLD_REGS_ADDR_START + 6;
			if((TempData >= ParaMinMax[ParamIndex].Min)&&(TempData <= ParaMinMax[ParamIndex].Max))
			{
				TempPtr = (uint16_t*)&g_Para.basic.LANG;
				TempPtr = TempPtr + Reg - 0x0400;
				*TempPtr = TempData;
			}

			if(Reg == 0x458) {	//远程控制，bit0-1, 0-无效，1-关机，2-开机;
				if((g_Para.basic.RemoteCtrl & 0x0003) == 0x0001) {
					g_Data.Flags.RemoteSysOff = 1;
					g_Data.Flags.RemoteSysOn = 0;
				}else if((g_Para.basic.RemoteCtrl & 0x0003) == 0x0002)
				{
					g_Data.Flags.RemoteSysOff = 0;
					g_Data.Flags.RemoteSysOn = 1;
				}else
				{
					g_Data.Flags.RemoteSysOff = 0;
					g_Data.Flags.RemoteSysOn = 0;
				}
			}else if(Reg == 0x0467) //故障/告警状态重置，0：保持；1：重置
			{
				if(1 == g_Para.basic.ClrAlarm)//
				{
					g_Data.Flags.BeepEn = BEEP_DISABLE;
				}

			}else {
				AccessTermPara(RW_WRITE, &g_Para.basic.LANG, TempPtr, sizeof(TempData));
			}
			
		}else if((Reg >= 0x04C0) && (Reg <= 0x04CD))
		{
			TempPtr = (uint16_t*)&g_Para.adj.VOLT_POS;
			TempPtr = TempPtr + Reg - 0x04C0;
			*TempPtr = TempData;			
			AccessTermPara(RW_WRITE, &g_Para.adj, TempPtr, sizeof(TempData));				
		}else if((Reg >= 0x04E0) && (Reg <= 0x04E8))
		{
			switch(Reg)
			{
			case 0x04E0:
				if(TempData <= 100) {
					g_Data.Sys.SocPos = TempData;//更改SOC和SOH时，将实时数据也进行更改
					g_Data.Flags.EnergyDataChg = 1;	
				}
				break;
			case 0x04E1:
				if(TempData <= 100) {
					g_Data.Sys.SohPos = TempData;
					g_Data.Flags.EnergyDataChg = 1;	
				}
				break;
			case 0x04E2:
				g_Data.Sys.ChgCntTotal = TempData;//总充电次数
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			case 0x04E3:
				g_Data.Sys.DisCntTotal = TempData;//总放电次数
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			case 0x04E4:
				g_Data.Sys.ChgPowerTotal = (g_Data.Sys.ChgPowerTotal & 0xFFFF0000) + TempData;//总充电电量
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			case 0x04E5:
				g_Data.Sys.ChgPowerTotal = (g_Data.Sys.ChgPowerTotal & 0x0000FFFF) + ((u32)TempData<<16);
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			case 0x04E6:
				g_Data.Sys.DisPowerTotal = (g_Data.Sys.DisPowerTotal & 0xFFFF0000) + TempData;//总放电电量
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			case 0x04E7:
				g_Data.Sys.DisPowerTotal = (g_Data.Sys.DisPowerTotal & 0x0000FFFF) + ((u32)TempData<<16);
				g_Data.Flags.EnergyDataChg = 1;	
				break;
			default:
				break;
			}
		}
	}
	return 0;
}



u16 ModbusCRC(u8 *data, u16 len)
{
	int16_t i, j;
	u16 crc=0xFFFF, flag=0;

	for (i = 0; i < len; i++)
	{
		crc ^= data[i];
		for (j = 0; j < 8; j++)
		{
			flag = crc & 0x0001;
			crc >>= 1;
			if (flag)
			{
				crc ^= 0xA001;
			}
		}
	}
	return crc;
}

void fnErrCodeHost(void)
{
	HostComm.ReceSta = 0;
	HostComm.pbBufDeal = HostComm.pbBufHead;
}

//数组批量操作函数
void MemPtrSet(u8 *Dest, u8 *Sour, u16 Num)
{   
   u16 i;

   for(i=0;i<Num;i++)
   {
      *Dest++ = *Sour++;
   }
}

/**
 * @brief  Get Discrete Data
 * @param  None
 * @return None
 */
void Modbus_GetAnalogData(void)
{
	HostComm.TempBuf[0] = g_Data.Sys.VoltPos;
	HostComm.TempBuf[1] = g_Data.Sys.VoltNeg;
	HostComm.TempBuf[2] = g_Data.Sys.CoreVoltPos;
	HostComm.TempBuf[3] = g_Data.Sys.CoreVoltNeg;
	HostComm.TempBuf[4] = g_Data.Sys.DisAndChgCurrPos;
	HostComm.TempBuf[5] = g_Data.Sys.DisAndChgCurrNeg;
	HostComm.TempBuf[6] = g_Data.Sys.SocPos;
	HostComm.TempBuf[7] = g_Data.Sys.SohPos;
	HostComm.TempBuf[8] = g_Data.Sys.gbBattSta;
	HostComm.TempBuf[9] = g_Data.Sys.WorkSta;
	HostComm.TempBuf[10] = g_Data.Sys.AlarmSta;
	HostComm.TempBuf[11] = g_Data.Sys.Temp[0];
	HostComm.TempBuf[12] = g_Data.Sys.Temp[1];
	HostComm.TempBuf[13] = g_Data.Sys.CanntChgEn;
	HostComm.TempBuf[14] = g_Data.Sys.CanntDisEn;
	MemPtrSet((uint8_t*)&HostComm.TempBuf[15], (uint8_t*)&g_Data.Sys.PackVolt[0], sizeof(g_Data.Sys.PackVolt));
	HostComm.TempBuf[35] = g_Data.Sys.ChgLimitVoltPos;
	HostComm.TempBuf[36] = g_Data.Sys.ChgLimitVoltNeg;
	HostComm.TempBuf[37] = g_Data.Sys.ChgLimitCurrPos;
	HostComm.TempBuf[38] = g_Data.Sys.ChgLimitCurrNeg;
	HostComm.TempBuf[39] = g_Data.Sys.DisLimitVoltPos;
	HostComm.TempBuf[40] = g_Data.Sys.DisLimitVoltNeg;
	HostComm.TempBuf[41] = g_Data.Sys.DisLimitCurrPos;
	HostComm.TempBuf[42] = g_Data.Sys.DisLimitCurrNeg;
	HostComm.TempBuf[43] = g_Data.Sys.CellMax;
	HostComm.TempBuf[44] = g_Data.Sys.CellMaxPack;
	HostComm.TempBuf[45] = g_Data.Sys.CellMaxPackNum;
	HostComm.TempBuf[46] = g_Data.Sys.CellMin;
	HostComm.TempBuf[47] = g_Data.Sys.CellMinPack;
	HostComm.TempBuf[48] = g_Data.Sys.CellMinPackNum;
	HostComm.TempBuf[49] = g_Data.Sys.BatMaxTemp;
	HostComm.TempBuf[50] = g_Data.Sys.MaxTempInPack;
	HostComm.TempBuf[51] = g_Data.Sys.MaxTempInPackNum;
	HostComm.TempBuf[52] = g_Data.Sys.BatMinTemp;
	HostComm.TempBuf[53] = g_Data.Sys.MinTempInPack;
	HostComm.TempBuf[54] = g_Data.Sys.MinTempInPackNum;
	HostComm.TempBuf[55] = g_Data.Sys.PackMaxVolt;
	HostComm.TempBuf[56] = g_Data.Sys.PackMaxVoltNum;
	HostComm.TempBuf[57] = g_Data.Sys.PackMinVolt;
	HostComm.TempBuf[58] = g_Data.Sys.PackMinVoltNum;
	HostComm.TempBuf[59] = g_Data.Sys.PackMaxTemp;
	HostComm.TempBuf[60] = g_Data.Sys.PackMaxTempNum;
	HostComm.TempBuf[61] = g_Data.Sys.PackMinTemp;
	HostComm.TempBuf[62] = g_Data.Sys.PackMinTempNum;
	HostComm.TempBuf[63] = g_Data.Sys.ChgCntToday;
	HostComm.TempBuf[64] = g_Data.Sys.DisCntToday;
	HostComm.TempBuf[65] = g_Data.Sys.ChgCntTotal;
	HostComm.TempBuf[66] = g_Data.Sys.DisCntTotal;
	HostComm.TempBuf[67] = g_Data.Sys.ChgPowerToday;
	HostComm.TempBuf[68] = g_Data.Sys.DisPowerToday;
	HostComm.TempBuf[69] = g_Data.Sys.ChgPowerTotal & 0xFFFF;
	HostComm.TempBuf[70] = g_Data.Sys.ChgPowerTotal >> 16;
	HostComm.TempBuf[71] = g_Data.Sys.DisPowerTotal & 0xFFFF;
	HostComm.TempBuf[72] = g_Data.Sys.DisPowerTotal >> 16;
	HostComm.TempBuf[73] = g_Data.Sys.InsResPos;
	HostComm.TempBuf[74] = g_Data.Sys.InsResNeg;
	HostComm.TempBuf[75] = g_Data.Sys.EarlyWarnDisLimitCurr;
	HostComm.TempBuf[76] = g_Data.Sys.CellQty;
	HostComm.TempBuf[77] = g_Data.Sys.ChgCurrPos;
	HostComm.TempBuf[78] = g_Data.Sys.ChgCurrNeg;
	HostComm.TempBuf[79] = g_Data.Sys.DisChgCurrPos;
	HostComm.TempBuf[80] = g_Data.Sys.DisChgCurrNeg;
	HostComm.TempBuf[81] = g_Data.Sys.CurrZeroPos;
	HostComm.TempBuf[82] = g_Data.Sys.CurrZeroNeg;
	HostComm.TempBuf[83] = g_Data.Sys.CellAvgVolt;
	HostComm.TempBuf[84] = g_Data.Sys.CellAvgVoltPos;
	HostComm.TempBuf[85] = g_Data.Sys.CellAvgVoltNeg;
	HostComm.TempBuf[86] = g_Data.Sys.EstimateDisTime;
	HostComm.TempBuf[87] = g_Data.Sys.EnvTempAvg;
	HostComm.TempBuf[88] = g_Data.Sys.BatTempAvg;
	HostComm.TempBuf[89] = g_Data.Flags.NeedAdSocFlg;
	HostComm.TempBuf[90] = g_Data.Sys.CannotChgReason;
	HostComm.TempBuf[91] = g_Data.Sys.CannotDisReason;
	HostComm.TempBuf[92] = g_Data.Sys.PowConnTempMax;
	HostComm.TempBuf[93] = g_Data.Sys.PowConnTempMaxPackNum;
	HostComm.TempBuf[94] = g_Data.Sys.PowConnTempMaxCellNum;
	HostComm.TempBuf[95] = g_Data.Sys.H2Data[0];
	HostComm.TempBuf[96] = g_Data.Sys.H2Data[1];
	HostComm.TempBuf[97] = g_Data.Sys.H2Data[2];
	HostComm.TempBuf[98] = g_Data.Sys.H2Data[3];
	
	HostComm.TempBuf[99] = g_Data.Sys.aaa[0];
	HostComm.TempBuf[100] = g_Data.Sys.aaa[1];
	HostComm.TempBuf[101] = g_Data.Sys.aaa[2];
	HostComm.TempBuf[102] = g_Data.Sys.aaa[3];
	HostComm.TempBuf[103] = g_Data.Sys.aaa[4];
	HostComm.TempBuf[104] = g_Data.Sys.aaa[5];
	HostComm.TempBuf[105] = g_Data.Sys.aaa[6];
	HostComm.TempBuf[106] = g_Data.Sys.aaa[7];
	HostComm.TempBuf[107] = g_Data.Sys.aaa[8];
	HostComm.TempBuf[108] = g_Data.Sys.aaa[9];
	HostComm.TempBuf[109] = g_Data.Sys.soctest[0];
	HostComm.TempBuf[110] = g_Data.Sys.soctest[1];
	HostComm.TempBuf[111] = g_Data.Sys.soctest[2];
	HostComm.TempBuf[112] = g_Data.Sys.soctest[3];
	HostComm.TempBuf[113] = g_Data.Sys.soctest[4];
	HostComm.TempBuf[114] = g_Data.Sys.soctest[5];
	HostComm.TempBuf[115] = g_Data.Sys.soctest[6];
	HostComm.TempBuf[116] = g_Data.Sys.soctest[7];
	HostComm.TempBuf[117] = g_Data.Sys.soctest[8];
	HostComm.TempBuf[118] = g_Data.Sys.soctest[9];	

}

void Modbus_GetAlarmData(void)
{
	HostComm.TempBuf[124] = g_Data.Sys.BattCheckSta.VoltSta.All & 0xFFFF;
	HostComm.TempBuf[125] = g_Data.Sys.BattCheckSta.VoltSta.All >> 16;
	HostComm.TempBuf[126] = g_Data.Sys.BattCheckSta.CurrSta.All & 0xFFFF;
	HostComm.TempBuf[127] = g_Data.Sys.BattCheckSta.CurrSta.All >> 16;
	HostComm.TempBuf[128] = g_Data.Sys.BattCheckSta.TempSta.All & 0xFFFF;
	HostComm.TempBuf[129] = g_Data.Sys.BattCheckSta.TempSta.All >> 16;
	HostComm.TempBuf[130] = g_Data.Sys.BattCheckSta.OtherSta.All & 0xFFFF;
	HostComm.TempBuf[131] = g_Data.Sys.BattCheckSta.OtherSta.All >> 16;
	HostComm.TempBuf[132] = g_Data.Sys.BattAlarmSta.VoltSta.All & 0xFFFF;
	HostComm.TempBuf[133] = g_Data.Sys.BattAlarmSta.VoltSta.All >> 16;
	HostComm.TempBuf[134] = g_Data.Sys.BattAlarmSta.CurrSta.All & 0xFFFF;
	HostComm.TempBuf[135]=  g_Data.Sys.BattAlarmSta.CurrSta.All >> 16;
	HostComm.TempBuf[136] = g_Data.Sys.BattAlarmSta.TempSta.All & 0xFFFF;
	HostComm.TempBuf[137] = g_Data.Sys.BattAlarmSta.TempSta.All >> 16;
	HostComm.TempBuf[138] = g_Data.Sys.BattAlarmSta.OtherSta.All & 0xFFFF;
	HostComm.TempBuf[139] = g_Data.Sys.BattAlarmSta.OtherSta.All >> 16;
	
	HostComm.TempBuf[140] = g_Data.Sys.PackCommErrChk & 0xFFFF;
	HostComm.TempBuf[141] = g_Data.Sys.PackCommErrChk >> 16;
	HostComm.TempBuf[142] = g_Data.Sys.PackCommErrAlm & 0xFFFF;
	HostComm.TempBuf[143] = g_Data.Sys.PackCommErrAlm >> 16;
	HostComm.TempBuf[144] = g_Data.Sys.RelayStu.InRelayStu.All & 0xFFFF;
	HostComm.TempBuf[145] = g_Data.Sys.RelayStu.InRelayStu.All >> 16;
	HostComm.TempBuf[146] = g_Data.Sys.RelayStu.OutRelayStu.All & 0xFFFF;
	HostComm.TempBuf[147] = g_Data.Sys.RelayStu.OutRelayStu.All >> 16;
	HostComm.TempBuf[148] = g_Data.Sys.PackFanFaultAlm & 0xFFFF;
	HostComm.TempBuf[149] = g_Data.Sys.PackFanFaultAlm >> 16;
	HostComm.TempBuf[150] = g_Data.Sys.PackFuseTempHAlm & 0xFFFF;
	HostComm.TempBuf[151] = g_Data.Sys.PackFuseTempHAlm >> 16;
	HostComm.TempBuf[152] = g_Data.Sys.BalFailPack & 0xFFFF;
	HostComm.TempBuf[153] = g_Data.Sys.BalFailPack >> 16;	
	
	



}

void Modbus_GetPackData(u16 i)
{
	u16 index = 0;
	
	index = 256 + (38 * i);
	MemPtrSet((uint8_t*)&HostComm.TempBuf[index], (uint8_t*)&g_Data.Pack[i].CellVolt[0], sizeof(g_Data.Pack[i].CellVolt));
	index += sizeof(g_Data.Pack[i].CellVolt)/2;
	MemPtrSet((uint8_t*)&HostComm.TempBuf[index], (uint8_t*)&g_Data.Pack[i].Temp[0], sizeof(g_Data.Pack[i].Temp));
	index += sizeof(g_Data.Pack[i].Temp)/2;
	HostComm.TempBuf[index++] = g_Data.Pack[i].BalStaChg;
	HostComm.TempBuf[index++] = g_Data.Pack[i].BalStaChg2;
	HostComm.TempBuf[index++] = g_Data.Pack[i].BalStaDischg;
	HostComm.TempBuf[index++] = g_Data.Pack[i].BalStaDischg2;
	HostComm.TempBuf[index++] = g_Data.Pack[i].OtherSta.All;
	HostComm.TempBuf[index++] = g_Data.Pack[i].SoftVersion;
	HostComm.TempBuf[index++] = Max2(g_Data.Pack[i].FuseTemp[0],g_Data.Pack[i].FuseTemp[1]);
	HostComm.TempBuf[index++] = g_Data.Pack[i].EnvTemp;	
}

void Modbus_GetParallelData(void)
{
	HostComm.TempBuf[1280] = g_Data.Sys.VoltPos;//Total voltage + (charger terminal)
	HostComm.TempBuf[1281] = g_Data.Sys.VoltNeg;//Total voltage - (charger terminal)
	HostComm.TempBuf[1282] = g_Data.Sys.CoreVoltPos;//Total voltage + (battery side)
	HostComm.TempBuf[1283] = g_Data.Sys.CoreVoltNeg;//Total voltage - (battery side)
	HostComm.TempBuf[1284] = g_ParallelData.DisAndChgCurrPos;//Charge discharge current+
	HostComm.TempBuf[1285] = g_ParallelData.DisAndChgCurrNeg;//Charge discharge current-
	HostComm.TempBuf[1286] = g_ParallelData.SysSocAvg;//SOC
	HostComm.TempBuf[1287] = g_ParallelData.SysSohAvg;//SOH
	
	HostComm.TempBuf[1288] = g_ParallelData.ChgLimitVoltPos;//Maximum allowable charging voltage+
	HostComm.TempBuf[1289] = g_ParallelData.ChgLimitVoltNeg;//Maximum allowable charging voltage-
	HostComm.TempBuf[1290] = g_ParallelData.ChgLimitCurrPos;//Maximum allowable charging current+
	HostComm.TempBuf[1291] = g_ParallelData.ChgLimitCurrNeg;//Maximum allowable charging current-
	
	HostComm.TempBuf[1292] = g_ParallelData.DisLimitVoltPos;//Minimum discharge voltage+
	HostComm.TempBuf[1293] = g_ParallelData.DisLimitVoltNeg;//Minimum discharge voltage-
	HostComm.TempBuf[1294] = g_ParallelData.DisLimitCurrPos;//Maximum discharge current+
	HostComm.TempBuf[1295] = g_ParallelData.DisLimitCurrNeg;//Maximum discharge current-
	
	HostComm.TempBuf[1296] = g_ParallelData.CellMaxVolt;//Maximum cell voltage of system
	HostComm.TempBuf[1297] = g_ParallelData.CellMinVolt;//Minimum cell voltage of system 
	HostComm.TempBuf[1298] = g_ParallelData.CellMaxTemp;//Maximum cell temperature of system
	HostComm.TempBuf[1299] = g_ParallelData.CellMinTemp;//Minimum cell temperature of system
	HostComm.TempBuf[1300] = g_Data.Sys.CmdOffPCSFlag;//Inverter shutdown flag
}

void Modbus_GetDiscreteData(void)
{
	
	DiscreteData.Bit.OV_Bat_F		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_HV_P;	//
	DiscreteData.Bit.UV_Bat_F		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_LV_P;	//
	//放电过流保护
	if(g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P1
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P2
	|| g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_P3)
	{
		DiscreteData.Bit.OC_Bat_F		= 1;	//
	}else {
		DiscreteData.Bit.OC_Bat_F		= 0;	//
	}
	DiscreteData.Bit.SocH_F			= 0;	////
	DiscreteData.Bit.SocL_F			= 0;	//
	DiscreteData.Bit.Insul_F		= 0;	//
	DiscreteData.Bit.OT_Pole_F		= 0;	//
	DiscreteData.Bit.OV_Cell_F		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_HV_P;	//
	
	DiscreteData.Bit.UV_Cell_F		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_LV_P;	//
	DiscreteData.Bit.OC_Cell_F		= 0;	//
	DiscreteData.Bit.SocH_Cell_F	= 0;	//
	DiscreteData.Bit.SocL_Cell_F	= 0;	////
	DiscreteData.Bit.OT_Cell_F		= g_Data.Sys.BattAlarmSta.TempSta.Bit.DisOverTempP;	//
	DiscreteData.Bit.OTQ_Cell_F		= 0;	//temp vary too quickly
	//接触器故障（吸合/断开故障）
	if(g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOn 
	|| g_Data.Sys.RelayStu.InRelayStu.Bit.DisRelayPosOff
	|| g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOn 
	|| g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayPosOff
	|| g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOn 
	|| g_Data.Sys.RelayStu.InRelayStu.Bit.ChgRelayNegOff)
	{
		DiscreteData.Bit.Rly_F			= 1;	//
	}else {
		DiscreteData.Bit.Rly_F			= 0;	//
	}
	
	///////////////////////////////////////////
	DiscreteData.Bit.OV_Bat_A		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_A;	//
	DiscreteData.Bit.UV_Bat_A		= g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_UV_A;	//
	DiscreteData.Bit.OC_Bat_A		= g_Data.Sys.BattAlarmSta.CurrSta.Bit.Dis_OC_A;	//
	DiscreteData.Bit.SocH_A			= 0;	////
	DiscreteData.Bit.SocL_A			= 0;	//
	DiscreteData.Bit.Insul_A		= 0;	//
	DiscreteData.Bit.OT_Pole_A		= 0;	//
	DiscreteData.Bit.OV_Cell_A		= 0;	//
	
	DiscreteData.Bit.UV_Cell_A		= 0;	//
	DiscreteData.Bit.OC_Cell_A		= 0;	//
	DiscreteData.Bit.SocH_Cell_A	= 0;	//
	DiscreteData.Bit.SocL_Cell_A	= 0;	////
	DiscreteData.Bit.OT_Cell_A		= g_Data.Sys.BattAlarmSta.TempSta.Bit.ChgOverTempAlarm;	//
	DiscreteData.Bit.OTQ_Cell_A		= 0;	//
	DiscreteData.Bit.Rly_A			= 0;	//
	
	//////////////////////////////////////////////
	DiscreteData.Bit.OV_Bat			= 0;	//
	DiscreteData.Bit.UV_Bat			= 0;	//
	DiscreteData.Bit.OC_Bat			= 0;	//
	DiscreteData.Bit.SocH			= 0;	////
	DiscreteData.Bit.SocL			= g_Data.Sys.BattAlarmSta.OtherSta.Bit.SOCTooLowAlm;	//
	DiscreteData.Bit.Insul			= 0;	//
	DiscreteData.Bit.OT_Pole		= 0;	//
	DiscreteData.Bit.OV_Cell		= 0;	//
	
	DiscreteData.Bit.UV_Cell		= 0;	//
	DiscreteData.Bit.OC_Cell		= 0;	//
	DiscreteData.Bit.SocH_Cell		= 0;	//
	DiscreteData.Bit.SocL_Cell		= 0;	////
	DiscreteData.Bit.OT_Cell		= 0;	//
	DiscreteData.Bit.OTQ_Cell		= 0;	//
	DiscreteData.Bit.Rly			= 0;	//
	
}

void Modbus_GetSoftVersion(void)
{
	HostComm.TempBuf[237] = g_Data.Sys.DevVer1;
	HostComm.TempBuf[238] = g_Data.Sys.DevVer2;
	HostComm.TempBuf[239] = g_Data.Sys.DevVer3;
}

//查询指定包和电芯的累计均充/均放时间(秒) lsy20261130
static u32 s_u32BalTimeGet(u32 (*tab)[16], u16 packNo, u32 balMap)
{
	u8 cell = CHECK_findBalNum((u16)balMap);

	if((packNo == 0) || (packNo > 16) || (cell == 0) || (cell > 16)) {	//数组为16*16，限制包号1~16防越界 lsy20261130
		return 0;
	}
	return tab[packNo - 1][cell - 1];
}

void Modbus_DebugData(void)
{
	u32 u32T;	//暂存当前目标电芯累计均衡时间(秒) lsy20261130
	
	HostComm.TempBuf[189] = s_PcsConsumption;
	HostComm.TempBuf[190] = g_Data.Sys.BmsAloneReason;	
	HostComm.TempBuf[191] = g_Data.Sys.BmsChgReason;
	HostComm.TempBuf[192] = g_Data.Sys.BmsDisReason;
	HostComm.TempBuf[193] = g_Data.Sys.BmsWaitChgReason;
	HostComm.TempBuf[194] = g_Data.Sys.BmsWaitDisReason;
	HostComm.TempBuf[195] = g_Data.Sys.BmsLockReason;
	HostComm.TempBuf[196] = g_Data.Sys.BmsChgEndReason;
	HostComm.TempBuf[197] = g_Data.Sys.BmsDisEndReason;
	HostComm.TempBuf[198] = g_Data.Sys.BmsTripReason;
	//上位机均衡状态反馈帧的逻辑 lsy20261114
	HostComm.TempBuf[200] = g_Ctrl.BalChgPackNum[0];
	HostComm.TempBuf[201] = g_Ctrl.BalChg[0] & 0xFFFF;
	HostComm.TempBuf[202] = g_Ctrl.BalChgPackNum[1];
	HostComm.TempBuf[203] = g_Ctrl.BalChg[1] & 0xFFFF;
	HostComm.TempBuf[204] = g_Ctrl.BalChgPackNum[2];
	HostComm.TempBuf[205] = g_Ctrl.BalChg[2] & 0xFFFF;
	HostComm.TempBuf[206] = g_Ctrl.BalDischgPackNum[0];
	HostComm.TempBuf[207] = g_Ctrl.BalDischg[0] & 0xFFFF;
	HostComm.TempBuf[208] = g_Ctrl.BalDischgPackNum[1];
	HostComm.TempBuf[209] = g_Ctrl.BalDischg[1] & 0xFFFF;
	HostComm.TempBuf[210] = g_Ctrl.BalDischgPackNum[2];
	HostComm.TempBuf[211] = g_Ctrl.BalDischg[2] & 0xFFFF;
	HostComm.TempBuf[212] = g_Ctrl.CmdBal[0];
	HostComm.TempBuf[213] = g_Ctrl.CmdBal[1];
	HostComm.TempBuf[214] = g_Ctrl.CmdBal[2];
	HostComm.TempBuf[215] = g_Ctrl.CmdSyncSamp;
	HostComm.TempBuf[216] = g_Ctrl.BalPowEn;										
	
	//追加上送当前4路目标电芯累计均充均放时间(单位：秒，低16位在前高16位在后) lsy20261130
	u32T = s_u32BalTimeGet(g_BalTimeChg, g_Ctrl.BalChgPackNum[0],     g_Ctrl.BalChg[0]);
	HostComm.TempBuf[217] = (u16)u32T;
	HostComm.TempBuf[218] = (u16)(u32T >> 16);

	u32T = s_u32BalTimeGet(g_BalTimeChg, g_Ctrl.BalChgPackNum[1],     g_Ctrl.BalChg[1]);
	HostComm.TempBuf[219] = (u16)u32T;
	HostComm.TempBuf[220] = (u16)(u32T >> 16);

	u32T = s_u32BalTimeGet(g_BalTimeDis, g_Ctrl.BalDischgPackNum[0], g_Ctrl.BalDischg[0]);
	HostComm.TempBuf[221] = (u16)u32T;
	HostComm.TempBuf[222] = (u16)(u32T >> 16);

	u32T = s_u32BalTimeGet(g_BalTimeDis, g_Ctrl.BalDischgPackNum[1], g_Ctrl.BalDischg[1]);
	HostComm.TempBuf[223] = (u16)u32T;
	HostComm.TempBuf[224] = (u16)(u32T >> 16);
	
	//次高电芯电压
	HostComm.TempBuf[225] = g_Data.Sys.CellMaxPos2;  // 次高单体电压
	HostComm.TempBuf[226] = g_Data.Sys.CellMaxPackPos2; // 次高单体电压包号
	HostComm.TempBuf[227] = g_Data.Sys.CellMaxPackNumPos2; // 次高单体电压包里的电芯号
	
	//次低电芯电压
	HostComm.TempBuf[228] = g_Data.Sys.CellMinPos2;  // 次低单体电压
	HostComm.TempBuf[229] = g_Data.Sys.CellMinPackPos2; // 次低单体电压包号
	HostComm.TempBuf[230] = g_Data.Sys.CellMinPackNumPos2; // 次低单体电压包里的电芯号
}



