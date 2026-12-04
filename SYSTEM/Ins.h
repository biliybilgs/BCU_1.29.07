#ifndef __INS_H_
#define __INS_H_

#include "stm32f10x.h"

#define INS_DEV_ID                	1
#define H2_DEV_ID                	2

#define	INS_RECE_BUF_LEN	  		30
#define	INS_SEND_BUF_LEN	  		10
#define	INS_DEAL_BUF_LEN	  		30

#define INS_IDEL 			  		0
#define CTRL_INS_START 			  	1
#define WAIT_INS_DETECT_FINISH		2
#define QUERY_DATA_STA 		        3
#define JUDGE_DATA_STA 		        4
#define QUERY_INS_RES_VALUE 		5
#define JUDGE_INS_RES_VALUE 		6
#define ClOSE_INS           		7
#define WAIT_INS_DEV_ClOSE		    8
#define QUERY_INS_DEV_STA 		    9
#define JUDGE_INS_DEV_STA 		    10
#define INS_END 		       		11


#define REG_ADDR_INS_CTRL			0x0102
#define REG_ADDR_INS_IO_STA			0x001B
#define REG_ADDR_INS_RES			0x0012 //正极对地电阻

#define PARAM_INS_START             0x0011
#define PARAM_INS_CLOSE			    0x0000

#define INS_VALUE_VALID				0x02
#define INS_ON				        0x04

#define REG_ADDR_H2_PPM				0x0065


typedef struct{
    u8 Id;
    u8 Cmd;
    u16 startReg;
    u16 regNum;
}MODBUS_UNIT;

typedef struct{
	u8 ReceBuf[INS_RECE_BUF_LEN]; //接收帧
	u8 *pbBufHead;
	u8 *pbBufTail;
	u8 *pbRcvPtr; 
	
	u8 DealBuf[INS_DEAL_BUF_LEN];
	u8 *pbBufDeal;
	
	u8 ReceSta;
    u8 ReceDone;
}RX_DATA;

typedef struct{
	u8 SndBuf[INS_SEND_BUF_LEN];  //发送帧
	u8 *pbSendPtr;
	u8 SendLen;
}TX_DATA;

typedef struct{		
	
	u32 TasTime;
	
	u8 InsChkStep;
	
	s8 InsDataValid;
	u8 InsDataInvalidCnt;
	u8 InsOffFailCnt;
	s8 InsCommFlg;
	u8 InsCommTimeOut;
	u8 InsCommTimeOutCnt;	
	u8 InsCommFailCnt;
	
	u8 InsAlm;
	u8 InsPct;
	
	u8 IsFrameSnd;		//查询帧是否发送--1发送,0未发送
	u8 IsFrameRcv;		//查询帧是否收到--1发送,0未发送

	u16 InsIOSta;
	u16 InsulPosAndGndRes;
	u16 InsulNegAndGndRes;
		
}INS_DEAL_DATA;

typedef struct
{
	u32 taskTime;
	u8 H2CommFlg;
	u8 IsFrameSnd;
	u8 CommTimeOutCnt;
	u8 CommTimeOut;
	u8 CommFailCnt;
	s16 CommFlg;


}H2_DEAL_DATA;

typedef  struct
{
	RX_DATA		RxData;
	TX_DATA		TxData;
	MODBUS_UNIT	recordInfo;
//	DEAL_DATA	DealData;
	u8 InitOk;
}COMM_TASK;
extern COMM_TASK SlaveComm;
extern INS_DEAL_DATA Ins;
extern H2_DEAL_DATA H2;
	
void HostRcv_JudgeFrame(RX_DATA *pData, uint8_t id);
void SlaveComm_RcvDataDeal(void);
void Ins_SndDataDeal(void);
void Ins_InitData(void);
void Ins_Process(void);
void SerialQueryOrSetData(COMM_TASK *pData, uint8_t QueryId, uint8_t cmd, uint16_t regAddr, uint16_t regDataOrParam);
void H2_SndDataDeal(void);

#endif
