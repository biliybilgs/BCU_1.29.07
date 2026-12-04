#include "Ins.h"
#include "gpio.h"
#include "Modbus.h"
#include "timer.h"
#include  <string.h>

COMM_TASK SlaveComm;
INS_DEAL_DATA Ins;
H2_DEAL_DATA H2;

void Ins_InitData(void)
{
	SlaveComm.RxData.pbBufHead = (u8 *)&SlaveComm.RxData.ReceBuf;
	SlaveComm.RxData.pbBufTail = (u8 *)&SlaveComm.RxData.ReceBuf;
	SlaveComm.RxData.pbRcvPtr = (u8 *)&SlaveComm.RxData.ReceBuf;
	SlaveComm.RxData.pbBufDeal = (u8 *)&SlaveComm.RxData.ReceBuf;

	SlaveComm.RxData.ReceSta = 0;
	SlaveComm.RxData.ReceDone = 0;
	SlaveComm.InitOk = 1;	//0:初始化未完成；1：初始化完成
	memset(&Ins, 0, sizeof(Ins));
	memset(&H2, 0, sizeof(H2));
	UART3_485_SND_DIS();//485 send disenable
}

void Ins_Process(void)
{
	if((g_Para.basic.InsMonitorEn == 1)&&(g_Data.Flags.InsFlg != 2))
	{	
		Ins_SndDataDeal();
		HostRcv_JudgeFrame(&SlaveComm.RxData, SlaveComm.recordInfo.Id);
		SlaveComm_RcvDataDeal();
	}else if((g_Para.basic.InsMonitorEn == 0)||(g_Data.Flags.InsFlg == 2))
	{
		H2_SndDataDeal();
		HostRcv_JudgeFrame(&SlaveComm.RxData, SlaveComm.recordInfo.Id);
		SlaveComm_RcvDataDeal();
	}
}

void H2_SndDataDeal(void)
{
	if(Timer_GetMsDif(H2.taskTime, Timer_GetMs()) >= 1000)	//1s
	{
		H2.taskTime = Timer_GetMs();
		
		if(H2.IsFrameSnd == 1) 
		{
            H2.CommTimeOutCnt++;
            if (H2.CommTimeOutCnt >= 3) 
			{
                // 处理单次超时
				H2.IsFrameSnd = 0;
				H2.CommTimeOut = 1;  //单次超时
				
                H2.CommTimeOutCnt = 0;
				
                H2.CommFailCnt++;
                if (H2.CommFailCnt >= 3) {
                    // 触发通信中断
                    H2.CommFlg = -1; //通信异常
                    H2.CommFailCnt = 0;
                }   
			}		
		}
		SerialQueryOrSetData(&SlaveComm, H2_DEV_ID, 0x03, REG_ADDR_H2_PPM, 4);		
	}
}

void Ins_SndDataDeal(void)
{
	static u16 StepDly = 0;
	static u16 s_ResPct = 0;

	if(Timer_GetMsDif(Ins.TasTime, Timer_GetMs()) >= 120)	//100ms
	{
		Ins.TasTime = Timer_GetMs();
		
		//通信超时检测
		if (Ins.IsFrameSnd == 1) {
            Ins.InsCommTimeOutCnt++;
            if (Ins.InsCommTimeOutCnt >= 3) {
                // 处理单次超时
				Ins.IsFrameSnd = 0;
				Ins.InsCommTimeOut = 1;  //单次超时
                Ins.InsCommTimeOutCnt = 0;
                Ins.InsCommFailCnt++;
                
                if (Ins.InsCommFailCnt >= 3) {
                    // 触发通信中断
                    Ins.InsCommFlg = -1; //通信异常
					g_Data.Sys.InsResPos = 0xFFFF;
					g_Data.Sys.InsResNeg = 0xFFFF;
                    Ins.InsCommFailCnt = 0;
                    Ins.InsChkStep = INS_END; //结束
                }   
                
            }
        }
				
		switch(Ins.InsChkStep)
		{
			case INS_IDEL:
				if(g_Data.Flags.InsFlg == 1)
				{
					g_Data.Flags.InsFlg = 0;
					Ins.InsChkStep = CTRL_INS_START;
				}
				break;
			case CTRL_INS_START: //开启绝缘监测
				SerialQueryOrSetData(&SlaveComm, INS_DEV_ID, 0x06, REG_ADDR_INS_CTRL, PARAM_INS_START);				
				Ins.InsChkStep = WAIT_INS_DETECT_FINISH;
				StepDly = 10;
				break;
				
			case WAIT_INS_DETECT_FINISH://等待1s开启完成
				if(Ins.InsCommTimeOut == 1)
				{
					Ins.InsChkStep = CTRL_INS_START;
				}else{
					if(StepDly)
					{
						StepDly --;
					}else
					{											
						Ins.InsChkStep = QUERY_DATA_STA;
					}
				}					
				break;
			case QUERY_DATA_STA:
				SerialQueryOrSetData(&SlaveComm, INS_DEV_ID, 0x03, REG_ADDR_INS_IO_STA, 1);//查询绝缘数据状态
				Ins.InsChkStep = JUDGE_DATA_STA;
				break;
			case JUDGE_DATA_STA: 
				if(Ins.InsCommTimeOut == 1)
				{
					Ins.InsChkStep = QUERY_DATA_STA;
				}else{				
					if(Ins.InsIOSta & INS_VALUE_VALID)//绝缘电阻监测有效
					{
						Ins.InsDataValid = 1;
						Ins.InsChkStep = QUERY_INS_RES_VALUE;						
					}else{
						Ins.InsDataInvalidCnt++;						
						if(Ins.InsDataInvalidCnt < 3)
						{
							Ins.InsChkStep = CTRL_INS_START;
						}else{//查询三次后，绝缘电阻监测数据仍无效，结束
							Ins.InsDataValid = -1;
							Ins.InsDataInvalidCnt = 0;
							Ins.InsChkStep = ClOSE_INS;
 						}
					}
				}				
				break;
			case QUERY_INS_RES_VALUE://查询绝缘电阻值
				SerialQueryOrSetData(&SlaveComm, INS_DEV_ID, 0x03, REG_ADDR_INS_RES, 2);
				Ins.InsChkStep = JUDGE_INS_RES_VALUE;
				break;				
			case JUDGE_INS_RES_VALUE://判断绝缘是否正常
				if(Ins.InsCommTimeOut == 1)
				{
					Ins.InsChkStep = QUERY_INS_RES_VALUE;
				}else{
					s_ResPct = (g_Data.Sys.CellQty * 3.2)/10;//单位kΩ    故障：<100Ω/V

					//绝缘电阻保护
					if((Ins.InsulPosAndGndRes <= s_ResPct) || (Ins.InsulNegAndGndRes <= s_ResPct))
					{
						Ins.InsPct = 1;
					}else
					{
						Ins.InsPct = 0;
					}
										
					g_Data.Sys.InsResPos = Ins.InsulPosAndGndRes;
					g_Data.Sys.InsResNeg = Ins.InsulNegAndGndRes;
					Ins.InsChkStep = ClOSE_INS;					
				}
				break;
			case ClOSE_INS:
				SerialQueryOrSetData(&SlaveComm, INS_DEV_ID, 0x06, REG_ADDR_INS_CTRL, PARAM_INS_CLOSE);//关闭绝缘监测
				Ins.InsChkStep = WAIT_INS_DEV_ClOSE;
				break;
			case WAIT_INS_DEV_ClOSE:
				if(Ins.InsCommTimeOut == 1)
				{
					Ins.InsChkStep = ClOSE_INS;
				}else{
					Ins.InsChkStep = QUERY_INS_DEV_STA;
				}
				break;
			case QUERY_INS_DEV_STA:
				SerialQueryOrSetData(&SlaveComm, INS_DEV_ID, 0x03, REG_ADDR_INS_IO_STA, 1);//查询绝缘监测设备状态
				Ins.InsChkStep = JUDGE_INS_DEV_STA;
				break;
			case JUDGE_INS_DEV_STA:
				if(Ins.InsCommTimeOut == 1)
				{
					Ins.InsChkStep = QUERY_INS_DEV_STA;
				}else{
					if((Ins.InsIOSta & INS_ON) == 0)//绝缘监测仪关闭
					{
						Ins.InsChkStep = INS_END;
					}else{
						Ins.InsOffFailCnt++;
						if(Ins.InsOffFailCnt < 3)
						{
							Ins.InsChkStep = ClOSE_INS;
						}else{//下发关三次后，绝缘电阻监测仪仍未关闭，结束
							Ins.InsChkStep = INS_END;
						}
					}
				}
				break;		
			case INS_END:
				g_Data.Flags.InsFlg = 2; //绝缘监测结束
				break;
			default:
				Ins.InsChkStep = INS_IDEL;
				break;
		}
		
	}

}


//数据错误，重新接收
void Ins_Comm_RcvErr(void)
{
	SlaveComm.RxData.ReceSta = 0;
	SlaveComm.RxData.pbBufDeal = SlaveComm.RxData.pbBufHead;
}

void HostRcv_JudgeFrame(RX_DATA *pData, uint8_t id)
{
	uint8_t *pbySur, *pbyDes;
	static uint8_t byCmd=0, byLen=0, ReceByteCnt=0;
	static uint16_t CrcChk=0;
	static uint8_t CrcChkHi=0, CrcChkLo=0;

	while(pData->pbBufDeal != pData->pbRcvPtr)
	{
		switch(pData->ReceSta)
		{
			case 0:
				//设备地址
				if(*pData->pbBufDeal == id)
				{
					pData->pbBufHead = pData->pbBufDeal;
					pData->ReceSta++;
				}
			break;
			case 1:
				byCmd = *pData->pbBufDeal;

				switch(byCmd)
				{
					case MODBUS_READ_HOLD_REGS:
					case MODBUS_READ_INPUT_REGS:	
						pData->ReceSta = 2;
					break;
					case MODBUS_WRITE_HOLD_REGS:		//写单个寄存器
						pData->ReceSta = 3;
					break;
					default : Ins_Comm_RcvErr();
				}
			break;
			case 2:
				byLen = *pData->pbBufDeal;
				pData->ReceSta = 4;
			break;
			case 3:
				byLen = 2;
				pData->ReceSta = 4;
			break;
			case 4:
				if(byLen)
				{
					byLen --;
				}else
				{
					pData->ReceSta = 5;		
				}
			break;
			case 5:
				ReceByteCnt = 0;
				pData->pbBufTail = pData->pbBufDeal;
			
				pbySur = pData->pbBufHead;				//将成帧放入DealBuf里面准备处理
				pbyDes = pData->DealBuf;
				do
				{
					*pbyDes++ = *pbySur++;
					ReceByteCnt ++;
					if(pbySur >= pData->ReceBuf + INS_RECE_BUF_LEN)
					{
						pbySur = pData->ReceBuf;							
					}
					
					if(pbyDes >= pData->DealBuf + INS_DEAL_BUF_LEN)
					{
						pbyDes = pData->DealBuf;					
					}
					
				}while(pbySur !=  pData->pbBufTail);
				*pbyDes = *pData->pbBufTail;

				CrcChk = ModbusCRC(pData->DealBuf, ReceByteCnt-1);
				CrcChkHi = (uint8_t)(CrcChk >> 8);
				CrcChkLo = (uint8_t)CrcChk;	
				
				if((pData->DealBuf[ReceByteCnt-1] == CrcChkLo) 
				&& (pData->DealBuf[ReceByteCnt] == CrcChkHi))
				{
					pData->ReceDone = 1;
					ReceByteCnt = 0;
				}else
				{
					Ins_Comm_RcvErr();
				}

				pData->ReceSta = 0;
				
			break;
		}

		pData->pbBufDeal++;
		if(pData->pbBufDeal >= pData->ReceBuf + INS_DEAL_BUF_LEN)
		{
			pData->pbBufDeal = pData->ReceBuf;		
		}
	}	
}

void SlaveComm_RcvDataDeal(void)
{
	u8 SlaveId=0;
//	u16 tempData=0;
	
	if(SlaveComm.RxData.ReceDone == 1)
	{
		SlaveComm.RxData.ReceDone = 0;
		
		SlaveId = SlaveComm.RxData.DealBuf[0];
			
		if(SlaveId == INS_DEV_ID)
		{
			Ins.IsFrameRcv = 1;
				
			Ins.IsFrameSnd = 0;
			Ins.InsCommTimeOut = 0;
			Ins.InsCommTimeOutCnt = 0;
			Ins.InsCommFailCnt = 0;
			Ins.InsCommFlg = 1; // 通信正常	
			
			//判断当前命令--用03命令
			if(SlaveComm.recordInfo.Cmd == MODBUS_READ_HOLD_REGS)
			{
				switch(SlaveComm.recordInfo.startReg)
				{
					case REG_ADDR_INS_RES:
						Ins.InsulPosAndGndRes = (((uint16_t)SlaveComm.RxData.DealBuf[3]) << 8) + SlaveComm.RxData.DealBuf[4];
						Ins.InsulNegAndGndRes = (((uint16_t)SlaveComm.RxData.DealBuf[5]) << 8) + SlaveComm.RxData.DealBuf[6];
					break;
					case REG_ADDR_INS_IO_STA:    //
						//此处只针对低8位赋值,高8位作为自定义状态,详见协议
						Ins.InsIOSta = (((uint16_t)SlaveComm.RxData.DealBuf[3]) << 8) + SlaveComm.RxData.DealBuf[4];
					break;
				}
			}
		}else if(SlaveId == H2_DEV_ID){
			
			H2.IsFrameSnd = 0;
			H2.CommTimeOut = 0;
			H2.CommTimeOutCnt = 0;
			H2.CommFailCnt = 0;
			H2.CommFlg = 1; // 通信正常				
			
			g_Data.Sys.H2Data[0] = (((uint16_t)SlaveComm.RxData.DealBuf[3]) << 8) + SlaveComm.RxData.DealBuf[4];
			g_Data.Sys.H2Data[1] = (((uint16_t)SlaveComm.RxData.DealBuf[5]) << 8) + SlaveComm.RxData.DealBuf[6];
			g_Data.Sys.H2Data[2] = (((uint16_t)SlaveComm.RxData.DealBuf[7]) << 8) + SlaveComm.RxData.DealBuf[8];
			g_Data.Sys.H2Data[3] = (((uint16_t)SlaveComm.RxData.DealBuf[9]) << 8) + SlaveComm.RxData.DealBuf[10];

		}
		
		//处理接收的数据
	
	}
}

void SerialQueryOrSetData(COMM_TASK *pData, uint8_t QueryId, uint8_t cmd, uint16_t regAddr, uint16_t regDataOrParam)
{
	uint8_t  *pbySendPtr, *pbyStartAddr;
  	uint16_t lenth=0, iCrcChk=0;//i=0, byRegByteNum=0, , byI	
	
	pbySendPtr = pData->TxData.SndBuf;
	pbyStartAddr = pbySendPtr;

    *pbySendPtr++ = QueryId;

    *pbySendPtr++ = cmd;   //命令
    *pbySendPtr++ = (uint8_t)(regAddr >> 8);   //寄存器地址
    *pbySendPtr++ = (uint8_t)(regAddr >> 0);
    *pbySendPtr++ = (uint8_t)(regDataOrParam >> 8);    //寄存器数量
    *pbySendPtr++ = (uint8_t)(regDataOrParam >> 0);

    iCrcChk = ModbusCRC((uint8_t*)pData->TxData.SndBuf, pbySendPtr - pbyStartAddr);

	*pbySendPtr++ = (uint8_t)iCrcChk;
	*pbySendPtr++ = (uint8_t)(iCrcChk >> 8);
	lenth = pbySendPtr-pbyStartAddr;

	pData->TxData.SendLen = lenth;
	pData->TxData.pbSendPtr = pData->TxData.SndBuf;					//数据准备完成

	UART3_485_SND_EN();//485发送使能
	while(RESET == USART_GetFlagStatus(USART3, USART_FLAG_TXE));//等待发送完成	
	USART_SendData(USART3, *pData->TxData.pbSendPtr++);
	//只要发送寄存器为空，就会一直有中断，因此，要是不发送数据时，把发送中断关闭，只在开始发送时才打开
	USART_ITConfig(USART3, USART_IT_TC, ENABLE);
	pData->TxData.SendLen--;

	if(QueryId == INS_DEV_ID)
	{
		//接收计数超时清零
		Ins.InsCommFlg = 0;
		
		//已发送查询数据标志
		Ins.IsFrameSnd = 1;
	}else if(QueryId == H2_DEV_ID)
	{
		H2.H2CommFlg = 0;
		H2.IsFrameSnd = 1;
	}


    //记录发送的查询信息
    pData->recordInfo.Id = QueryId;
    pData->recordInfo.Cmd = cmd;
    pData->recordInfo.startReg = regAddr;
    pData->recordInfo.regNum = regDataOrParam;
}
