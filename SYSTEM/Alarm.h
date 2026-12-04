#ifndef _ALARM_H
#define _ALARM_H 

#ifdef  __cplusplus
extern  "C" {
#endif


#include "stm32f10x.h"
#include "CommonDefine.h"


typedef struct
{
	uint32_t  AlarmTim;
	uint32_t  InRlyChkTim;
	uint32_t  OutRlyChkTim;
	
	uint16_t  RecRelaySta[3];   		//输入干接点状态
	uint16_t  gbChkDly[82];		//延时计数
	uint8_t   BatPackDataErrDly[16];
	
	uint8_t   LastBsuNum;
	uint8_t   LastParallNum;
	
	uint16_t  RlyOut01Dly;
	uint16_t  RlyOut02Dly;
	
	u16 LastCellAvg;	//0.001V,上一次总单体平均电压
	u16 LastCellMin;	//0.001V,上一次单体最低电压
	
	s8 CellAvgRate;	//0.001V,总单体平均电压 变化率
	s8 CellMinRate;	//0.001V,单体最低电压 变化率
	u16 CanCommChkDly;
}ALARM_CTX;

typedef struct{
	u16 AlmRecHead;		//告警第一条位置
	u16 AlmRecTail;		//告警最后一条位置
	u16 AlmPcComm;		//
	u16 AlmRecChk;		//校验
}ALMRECPTR;

extern ALMRECPTR AlmRecPtr;		//告警指针

extern ALARM_CTX  gAlarmCtx;

void InitAlarm(void);
void fnAlarmDeal(void);
void fnChkInRelaySta(void);
void fnChkOutRelaySta(void);
extern void fnAlarmDealProc(void);

bool fnCommPackAlm(void);
bool fnCommParallelAlm(void);

#define MAX_INRLY_CHK_CNT	10

#define DRY_IN_NONE			0 //未定义
#define DRY_IN_EPO			1 //EPO关机
#define DRY_IN_BSTS			2 //电池脱扣
#define DRY_IN_FORCE_CHG	3 //强制充电
#define DRY_IN_FORCE_DIS	4 //强制放电


#define DRY_OUT_NONE			0 //未定义
#define DRY_OUT_FORBID_CHG		1 //禁止充电
#define DRY_OUT_FORBID_DIS		2 //禁止放电
#define DRY_OUT_SYS_ALARM		3 //系统告警
#define DRY_OUT_SYS_FAULT		4 //系统故障			
#define DRY_OUT_SYS_FAN			5 //系统故障

#define NORMAL_OPENED			0
#define NORMAL_CLOSED			1	



u8 fnGetMaxPriUnder(u8 UpLvl);

void fnReadHistoryPara(void);
void fnSaveEventPtrPara(void);
void fnDeleteHistory(void);
void fnCurAlm_AddOne(u8 AlmNo, u8 byUnit);
void fnCurAlm_DelOne(u8 AlmNo, u8 byUnit);
void fnWarnRecStore(uint8_t byFrameType, u16 byUnit);
void Beep_Ctrl(void);

void ALARM_CellChangeRate(void);


#ifdef  __cplusplus
}
#endif
#endif
