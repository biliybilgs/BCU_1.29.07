#include "stm32f10x.h"
#include "stm32lib.h"
#include "timer.h"
#include "Modbus.h"
#include "Air.h"
#include "uart.h"
#include "CommonDefine.h"
#include "delay.h"
#include "gpio.h"

#include "Global.h"
#include "datasave.h"
////#include "sys.h"
////#include "bmsctrl.h"

////#include "alarm.h"

AIR_HOST	AirHost;
AIR_TX_QUEUE    g_AirTx;

void AIR_ErrCode(void);


void AIR_InitData(void)
{
	AirHost.pbBufHead = (u8 *)&AirHost.ReceBuf;
	AirHost.pbBufTail = (u8 *)&AirHost.ReceBuf;
	AirHost.pbBufDeal = (u8 *)&AirHost.ReceBuf;
	AirHost.pbRptr 	 = (u8 *)&AirHost.ReceBuf;
	AirHost.ReceSta = 0;
	AirHost.ReceDone = 0;
	AirHost.RcvFreamCnt = 0;
	AirHost.InitOk = 1;	//0:初始化未完成；1：初始化完成
	
	UART3_485_SND_DIS();//485 send disenable
}

void AIR_SndProcess(void)
{	
	if(g_AirTx.Txnums != 0)		//有要发送的数据
	{
		AirHost.RcvStep = 0;
		
		//有数据发送时,如果是第一次发送,需要转换为发送模式,并延时5ms之后发送
		switch(AirHost.SndStep)
		{
			case 0:
				//使能发送引脚
				UART3_485_SND_EN();
				AirHost.RS485SndEnTimeout = Timer_GetMs();
				AirHost.SndStep = 1;
				break;
			case 1:
				if(Timer_GetMsDif(AirHost.RS485SndEnTimeout, Timer_GetMs()) > 5)	//5ms
				{			
					AirHost.SndStep = 2;
				}
				break;
			case 2:
				//上一个字节发送完毕后,再发送下一个字节
				if(USART_SendDataStu(COM_AIR) == 1)
				{
					USART_SendDat(COM_AIR, g_AirTx.TxBuf[g_AirTx.Txout]);
					
					g_AirTx.Txout++;
					if(g_AirTx.Txout >= AIR_TX_LEN){	//优化取余% //20220718, scf.
						g_AirTx.Txout = 0;
					}
					g_AirTx.Txnums--;
				}
				break;
			default:
				AirHost.SndStep = 0;
				break;
			
		}
	}else
	{
		AirHost.SndStep = 0;
		
		//发送完毕后,延时2ms再转换为接收模式
		switch(AirHost.RcvStep)
		{
			case 0:
				AirHost.RS485RcvEnTimeout = Timer_GetMs();
				AirHost.RcvStep = 1;
				break;
			case 1:
				if(Timer_GetMsDif(AirHost.RS485RcvEnTimeout, Timer_GetMs()) > 2)	//2ms
				{
					AirHost.RcvStep = 2;
				}
				break;
			case 2:
				UART3_485_SND_DIS();	//485转换为接收
				break;
			default:
				AirHost.RcvStep = 0;
				break;
		}
		
		//当出现数据超量导致的in和out不匹配时,将其更新为同一值
		g_AirTx.Txout = g_AirTx.Txin;
	}
}

//Modbus process
void AIR_Process(void)
{
	u8 byRecCmd, byRecIsOK = 0, i;
	u16 byRecStaAdr, byRecRegNum;
	
	static u32 s_Tsnd = 0;
	
	byRecIsOK = byRecIsOK;
	

	if(Timer_GetMsDif(s_Tsnd, Timer_GetMs()) > 5000)	//ms
	{
		s_Tsnd = Timer_GetMs();
		AIR_Send(AIR_READ_HOLD_REGS, AIR_REG_TEMP, 1, 1);
	}
	AIR_SndProcess();

	AIR_RcvFrame();
	if(AirHost.ReceDone)		//如果接收完成
	{
		AirHost.ReceDone = 0;

		AirHost.RcvFreamCnt++;
		
		for(i=0; i<3; i++)
		{
			if(!byRecIsOK)
			{
				switch(i)
				{
					case 0:
						byRecCmd = AirHost.DealBuf[1];
					
						if((byRecCmd == AIR_READ_HOLD_REGS)
						||(byRecCmd == AIR_WRITE_HOLD_REGS))
						{
							byRecIsOK = 0;
						}else
						{
							byRecIsOK = CMD_ERR;//命令错误
						}					
						break;
					case 1:	//判断数据长度 或 起始地址范围
						if(byRecCmd == AIR_READ_HOLD_REGS)
						{
							byRecRegNum = AirHost.DealBuf[2];
							if(byRecRegNum <= (AIR_RECE_BUF_LEN-5))
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = REG_NUM_ERR;
							}
						}else if(byRecCmd == AIR_WRITE_HOLD_REGS)
						{
							byRecStaAdr = (((uint16_t)AirHost.DealBuf[2]) << 8) | AirHost.DealBuf[3]; 	
							if(  (byRecStaAdr == 0x40) 
							  || (byRecStaAdr == 0x29) || (byRecStaAdr == 0x2A)
							  || (byRecStaAdr == 0x0D) || (byRecStaAdr == 0x0E))	
							{
								byRecIsOK = 0;	
							}else
							{
								byRecIsOK = STR_ADR_ERR;
							}
						}
						break;
					case 2://接收数据
						if(byRecCmd == AIR_READ_HOLD_REGS)
						{
							g_Data.Sys.VoltNeg = (((u16)AirHost.DealBuf[3]) << 8) + AirHost.DealBuf[4]; 
							
						}else if(byRecCmd == AIR_WRITE_HOLD_REGS)
						{
						}
						break;
				}
			}
		}
////		AIR_Send(byRecCmd, byRecStaAdr, byRecRegNum, byRecIsOK);
	}
}

//Modbus receive frame
void AIR_RcvFrame(void)
{
	u8 *pbySur, *pbyDes;
//	u8 u8Tmp;
	static u8 byCmd,byLen,byByteNum,ReceByteCnt;
	static u8 CrcChkHi = 0, CrcChkLo;
	static u16 CrcChk = 0;

	//判帧
	while(AirHost.pbBufDeal != AirHost.pbRptr)
	{
		switch(AirHost.ReceSta)
		{
		case 0:
			if(*AirHost.pbBufDeal == (g_Para.basic.SYS_ID))
			{
				AirHost.pbBufHead = AirHost.pbBufDeal;
				AirHost.ReceSta++;
			}
			break;
		case 1:
			byCmd = *AirHost.pbBufDeal;
			switch(byCmd)
			{
				case AIR_READ_HOLD_REGS:
					byLen = 1;
					AirHost.ReceSta = 3;
				case AIR_WRITE_HOLD_REGS:		//写单个寄存器
					byLen = 4;
					AirHost.ReceSta = 2;
					break;
				default : 
					AIR_ErrCode();
			}
			break;
		case 2:
			if(byLen)
			{
				byLen --;
			}else
			{
				AirHost.ReceSta = 6;
			}
			break;
		case 3:
			byByteNum = *AirHost.pbBufDeal;//字节数
			AirHost.ReceSta = 5;
			break;		
		case 5:
			if(byByteNum)
			{
				byByteNum --;
			}else
			{
				AirHost.ReceSta = 6;
			}
			break;
		case 6:
			ReceByteCnt=0;

			AirHost.pbBufTail = AirHost.pbBufDeal;
			pbySur = AirHost.pbBufHead;
			pbyDes = AirHost.DealBuf;
		
			do
			{
				*pbyDes++ = *pbySur++;
				ReceByteCnt++;
				if( pbyDes >= AirHost.DealBuf + AIR_DEAL_BUF_LEN)
				{
					pbyDes = AirHost.DealBuf;					
				}

				if(pbySur >= AirHost.ReceBuf + AIR_RECE_BUF_LEN)
				{
					pbySur = AirHost.ReceBuf;					
				}
			}while(pbySur !=  AirHost.pbBufTail);

			*pbyDes = *AirHost.pbBufTail;

			CrcChk = ModbusCRC(AirHost.DealBuf, ReceByteCnt-1);
			CrcChkHi = (uint8_t)(CrcChk >> 8);
			CrcChkLo = (uint8_t)CrcChk;		
							
			if((AirHost.DealBuf[ReceByteCnt-1] == CrcChkLo) && (AirHost.DealBuf[ReceByteCnt] == CrcChkHi))
			{
				AirHost.ReceDone = 1;
				ReceByteCnt = 0;					
			}else
			{
				AIR_ErrCode();
			}

			AirHost.ReceSta = 0;
			break;
		default:
			break;
		}

		AirHost.pbBufDeal++;
		if(AirHost.pbBufDeal >= (AirHost.ReceBuf + AIR_RECE_BUF_LEN))
		{
			AirHost.pbBufDeal = AirHost.ReceBuf;				
		}
	}
}

//Modbus send
void AIR_Send(u8 byCmd, u16 byRegAdr, u16 byRegNum, u8 IsOK)
{
	u8  *pbyStartAddr;
  	u16 iCrcChk=0;

	AirHost.pbSendPtr = (uint8_t *)&AirHost.SendBuf;
	pbyStartAddr = AirHost.pbSendPtr;
	
	*AirHost.pbSendPtr++ = g_Para.basic.SYS_ID;   // Station ID
	
	*AirHost.pbSendPtr++ = byCmd;
	
	switch(byCmd)
	{
		case AIR_READ_HOLD_REGS:
			*AirHost.pbSendPtr++ = (byRegAdr >> 8);  //起始地址高8位
			*AirHost.pbSendPtr++ = (byRegAdr);
			*AirHost.pbSendPtr++ = (byRegNum >> 8);  //寄存器个数高8位
			*AirHost.pbSendPtr++ = (byRegNum);
			break;
		case AIR_WRITE_HOLD_REGS:	
		   *AirHost.pbSendPtr++ = (uint8_t)(byRegAdr >> 8);
		   *AirHost.pbSendPtr++ = (uint8_t)(byRegAdr);
		   *AirHost.pbSendPtr++ = (uint8_t)(byRegNum >> 8);
		   *AirHost.pbSendPtr++ = (uint8_t)(byRegNum);			
			break;
		default:
			return;
	}
	
	iCrcChk = ModbusCRC((uint8_t*)AirHost.SendBuf, AirHost.pbSendPtr-pbyStartAddr);
	*AirHost.pbSendPtr++ = (uint8_t)iCrcChk;
	*AirHost.pbSendPtr++ = (uint8_t)(iCrcChk >> 8);
	
	AirHost.SendLen = AirHost.pbSendPtr - pbyStartAddr;
	AirHost.pbSendPtr = AirHost.SendBuf;
	
	while(AirHost.SendLen)
	{
		AirHost.SendLen--;
		g_AirTx.TxBuf[g_AirTx.Txin] = *AirHost.pbSendPtr++;
		g_AirTx.Txin ++;
		if(g_AirTx.Txin >= AIR_TX_LEN){	//优化取余% //20220718, scf.
			g_AirTx.Txin = 0;
		}
		
		if(g_AirTx.Txnums < AIR_TX_LEN)
		{
			g_AirTx.Txnums ++;				
		}
	}
}


void AIR_ErrCode(void)
{
	AirHost.ReceSta = 0;
	AirHost.pbBufDeal = AirHost.pbBufHead;
}

