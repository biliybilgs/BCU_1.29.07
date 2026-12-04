#ifndef __MODBUS_H_
#define __MODBUS_H_	 

#include "stm32f10x.h"

//  Modbus Command
#define     MODBUS_READ_DISCRETE_REGS       0x02 //读取离散寄存器
#define     MODBUS_READ_HOLD_REGS          	0x03 //保持寄存器
#define     MODBUS_READ_INPUT_REGS          0x04 //输入寄存器
#define     MODBUS_WRITE_HOLD_REGS        	0x06 //写保持寄存器
#define     MODBUS_WRITE_HOLD_REGS_MUL      0x10 //写多个保持寄存器
#define     MODBUS_WRITE_DEBUG_REGS        	0x07 //调试寄存器

#define    	CMD_ERR              	0x01	//不合法功能代码
#define    	STR_ADR_ERR          	0x02	//不合法数据地址
#define    	END_ADR_ERR          	0x03	//不合法地址区域
#define    	SLA_ACT_ERR          	0x04	//从机执行请求动作时出现错误
#define    	WIT_DATA_ERR          	0x05	//遥调或遥控数据错误
#define    	REG_NUM_ERR          	0x06	//遥调或遥控数据错误

#define    	MAX_REG_NUM          123

#define     WRITE_HOLD_REGS_ADDR_START   0x0400
#define     WRITE_HOLD_REGS_ADDR_END     0x046D
//上位机通信
#define		RECE_BUF_LEN	  128
#define		SEND_BUF_LEN	  256
#define		DEAL_BUF_LEN	  128

typedef struct{
	u8 ReceBuf[RECE_BUF_LEN];
	u8 SendBuf[SEND_BUF_LEN];
	u8 DealBuf[DEAL_BUF_LEN];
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
	
	u16 TempBuf[1536];	//1K
	
	u32 RS485SndEnTimeout;
	u32 RS485RcvEnTimeout;
	u8 SndStep;
	u8 RcvStep;
	
}TUART_HOST;
extern TUART_HOST HostComm;	//HostComm.TempBuf
 
__packed union  DISCRETE_DATA
{
	u8 All[28];//27]; max:27Byte = 0-215. 这里多一个字节，用于处理最后一个字节补位的情况，不至于数组溢出。
	__packed struct{

		u8 OV_Bat_F			:1;	//
		u8 UV_Bat_F			:1;	//
		u8 OC_Bat_F			:1;	//
		u8 SocH_F				:1;	////
		u8 SocL_F				:1;	//
		u8 Insul_F			:1;	//
		u8 OT_Pole_F			:1;	//
		u8 OV_Cell_F			:1;	//
		
		u8 UV_Cell_F			:1;	//
		u8 OC_Cell_F			:1;	//
		u8 SocH_Cell_F		:1;	//
		u8 SocL_Cell_F		:1;	////
		u8 OT_Cell_F			:1;	//
		u8 OTQ_Cell_F			:1;	//
		u8 Rly_F			    :1;	//
		u8 Rsvd_15_F			:1; //15
		
		u8 Rsvd_16_95[10]; //Byte3-12

		u8 Rsvd_96_99		:4; ////
		u8 OV_Bat_A			:1;	//
		u8 UV_Bat_A			:1;	//
		u8 OC_Bat_A			:1;	//
		u8 SocH_A			:1;	////
		u8 SocL_A			:1;	//
		u8 Insul_A			:1;	//
		u8 OT_Pole_A		:1;	//
		u8 OV_Cell_A		:1;	//
		
		u8 UV_Cell_A		:1;	//
		u8 OC_Cell_A		:1;	//
		u8 SocH_Cell_A		:1;	//
		u8 SocL_Cell_A		:1;	////
		u8 OT_Cell_A		:1;	//
		u8 OTQ_Cell_A		:1;	//
		u8 Rly_A			:1;	//
		u8 Rsvd_115_119		:5; //
		
		u8 Rsvd_120_199[10]; //Byte16-25
		
		u8 OV_Bat			:1;	//
		u8 UV_Bat			:1;	//
		u8 OC_Bat			:1;	//
		u8 SocH				:1;	////
		u8 SocL				:1;	//
		u8 Insul			:1;	//
		u8 OT_Pole			:1;	//
		u8 OV_Cell			:1;	//
		
		u8 UV_Cell			:1;	//
		u8 OC_Cell			:1;	//
		u8 SocH_Cell		:1;	//
		u8 SocL_Cell		:1;	////
		u8 OT_Cell			:1;	//
		u8 OTQ_Cell			:1;	//
		u8 Rly			    :1;	//214
		u8 Rsvd_15			:1; //15
	}Bit;
};



void MODBUS_InitData(void);
void MODBUS_Process(void);
void MODBUS_RcvFrame(void);
void MODBUS_Send(u8 byCmd, u16 byRegAdr, u16 byRegNum, u8 IsOK);
void MODBUS_RcvJudgeFrame(void);
void MODBUS_SndDeal(void);
u8 MODBUS_SysDataCtrl(u16 Reg, u8 *DataPtr, u16 DataNum, u16 Cmd);

void MemPtrSet(u8 *Dest, u8 *Sour, u16 Num);
u16 ModbusCRC(u8 *data, u16 len);

#endif
