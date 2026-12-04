#ifndef __AIR_H_
#define __AIR_H_	 

#include "stm32f10x.h"

//  Modbus Command
#define     AIR_READ_HOLD_REGS      0x03 //保持寄存器
#define     AIR_WRITE_HOLD_REGS     0x06 //写保持寄存器

#define    	CMD_ERR              	0x01	//不合法功能代码
#define    	STR_ADR_ERR          	0x02	//不合法数据地址
#define    	END_ADR_ERR          	0x03	//不合法地址区域
#define    	SLA_ACT_ERR          	0x04	//从机执行请求动作时出现错误
#define    	WIT_DATA_ERR          	0x05	//遥调或遥控数据错误
#define    	REG_NUM_ERR          	0x06	//遥调或遥控数据错误

////空调寄存器地址
#define AIR_REG_COLD		0x29 //41(29H) 制冷设定点 模拟（读写）;制冷开启=制冷设定点+制冷偏差;
#define AIR_REG_COLD_OFS	0x2A //42(2AH) 制冷偏差   模拟（读写）;制冷停止=制冷设定点

#define AIR_REG_HEAT		0x0D //13(0DH) 加热设定点 模拟（读写）;制热开启=加热设定点
#define AIR_REG_HEAT_OFS	0x0E //14(0EH) 加热偏差   模拟（读写）;制热停止=加热设定点+加热偏差

#define AIR_REG_TEMP		0x66 //102(66H) 柜内当前温度 模拟（只读）
#define AIR_REG_SWITCH		0x40 // 64(40H)开关机; 1 是开机， 0 是关机
////

#define    	AIR_MAX_REG_NUM          123

//上位机通信
#define		AIR_RECE_BUF_LEN	  128
#define		AIR_SEND_BUF_LEN	  128
#define		AIR_DEAL_BUF_LEN	  128

typedef struct{
	u8 ReceBuf[AIR_RECE_BUF_LEN];
	u8 SendBuf[AIR_SEND_BUF_LEN];
	u8 DealBuf[AIR_DEAL_BUF_LEN];
	u8 *pbBufHead;
	u8 *pbBufTail;
	u8 *pbBufDeal;
	u8 *pbRptr;
	u8 *pbSendPtr;
	u16 SendLen;
	
	unsigned InitOk			:2;	//0:初始化未完成；1：初始化完成
	unsigned ReceDone		:2;	//0:未收到数据，1接收成功，2命令错误，3CRC校验错误
	unsigned ReceSta		:4;
	
	u16 RcvFreamCnt;
	
	u16 TempBuf[128];	//
	
	u32 RS485SndEnTimeout;
	u32 RS485RcvEnTimeout;
	u8 SndStep;
	u8 RcvStep;
	
}AIR_HOST;
extern AIR_HOST	AirHost;	//HostComm.TempBuf
 
//发送BUF,缓存100个字节,要发送的数据放入buf中,在大循环中执行发送,每次发送一个字节
#define AIR_TX_LEN 128
typedef struct{
	uint8_t		TxBuf[AIR_TX_LEN];
	uint16_t	Txin;
	uint16_t	Txout;
	uint16_t	Txnums;
}AIR_TX_QUEUE;
extern AIR_TX_QUEUE    g_AirTx;

void AIR_InitData(void);
void AIR_Process(void);
void AIR_RcvFrame(void);
void AIR_Send(u8 byCmd, u16 byRegAdr, u16 byRegNum, u8 IsOK);


#endif
