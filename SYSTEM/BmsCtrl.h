#ifndef _BMSCTRL_H
#define _BMSCTRL_H 

#ifdef  __cplusplus
extern  "C" {
#endif

#include "stm32f10x.h"
#include "CommonDefine.h"

#define BATT_TIME_3H			43200   //3小时
#define BATT_TIME_4H			57600   //4小时
#define BATT_TIME_6H			86400   //6小时
#define BATT_TIME_12H			172800  //12小时
#define BATT_ALONE_TIME			345600	//24
#define BATT_FLOAT_CHG_TIME		172800
#define BATT_EQU_CHG_TIME		345600  //24h
#define BATT_7DAY_CHG_TIME		2419200 //7天
#define BATT_2MIN_CHG_TIME		480 

//giBmsPowerOnDly
#define POWERON_DLY_TIME_500mS  2
#define POWERON_DLY_TIME_1S		4
#define POWERON_DLY_TIME_2S		8
#define POWERON_DLY_TIME_3S		12
#define POWERON_DLY_TIME_5S		20
#define POWERON_DLY_TIME_10S	40
#define POWERON_DLY_TIME_30S	120
#define POWERON_DLY_TIME_1M		240
#define POWERON_DLY_TIME_5M		1200
#define POWERON_DLY_TIME_10M	2400
#define POWERON_DLY_TIME_15M	3600
#define POWERON_DLY_TIME_1H		14400

//
#define DLY_250MS_1S	4
#define DLY_250MS_2S	8
#define DLY_250MS_3S	12

//10ms延时计数器
#define DLY_10MS_1		1	//10ms
#define DLY_10MS_2		2	
#define DLY_10MS_3		3	
#define DLY_10MS_4		4	
#define DLY_10MS_5		5	//50ms
#define DLY_10MS_6		6	
#define DLY_10MS_7		7	
#define DLY_10MS_8		8	
#define DLY_10MS_9		9	
#define DLY_10MS_10		10	//100ms
#define DLY_10MS_50		50	//500ms
#define DLY_10MS_100	100	//1 s
#define DLY_10MS_200	200	//2 s
#define DLY_10MS_300	300	//3 s
#define DLY_10MS_500	500	//5 s
#define DLY_10MS_1000	1000//10 s

//gbBmsStart
#define ADJ_CHG_VOLT			0x00
#define CHECK_CHG_VOLT			0x01
#define CONNECT_CHG_CONTACT		0X02
#define CONNECT_PRE_CONTACT		0X03
#define CONNECT_DISC_CONTACT	0X04

//gbChgErrCnt
#define CELL_VOLT_UNDER_TO_EQU			3330   //3300
#define CELL_MIN_OVER_VOLT_TO_LEAVE		3500   //3500
#define CELL_MAX_OVER_VOLT_TO_LEAVE		3550   //3600
#define CHG_LOSS_VOLT					500		//50V

//250ms时基
#define   LED_FLASH_05_05	0	//亮0.5s-灭0.5s		1100 1100 1100 1100
#define   LED_FLASH_1_1		1	//亮1s-灭1s			1111 0000 1111 0000
#define   LED_FLASH_1_3		2	//亮1s-灭3s			1111 0000 0000 0000
#define   LED_FLASH_2_2		3	//亮2s-灭2s			1111 1111 0000 0000
#define   LED_FLASH_3_1		4	//亮3s-灭1s    		1111 1111 1111 0000
#define   LED_ON			5	//常亮				1111 1111 1111 1111

#define VOLT_THD		3450	//充电转静置电压阈值

typedef struct
{	
	unsigned setDcBreakerTrip		:1; //脱扣
	unsigned reserve				:7;
}TFLAGS_BMS_CTRL;


typedef struct 
{
	u32 			BmsCtrlTim;
	
	TFLAGS_BMS_CTRL FlagsBmsCtrl;

	u16			EpoOffDly;
	
	u16			FanStopDly;
	u16			HeatStopDly;
	uint16_t	SysFanStopDly;
	
	uint16_t	DisTempOverStopDly;
	uint16_t	DisTempUnderStopDly;
	uint16_t	ParallLockStopDly;
	//poweron
	u16          PowerOnToShutDly;
	u16          BmsPowerOnDly;
	
	//standby
	u16          BmsStandbyDly;
	u8   		StandbyStep;
	u8			StandbyModeFirstFlag;
	//alone
	u8   		AloneToWaitDisDly_CellMaxVO;
	u8 			AloneToWaitDisDly_CellMinVO;
	u8           AloneToDisDly_DisCurr;	
	u8           AloneToChgDly_ChgCurr;
	u16          AloneToWaitChgDly_CellUVP;
	u32    		AloneToWaitDisDly_EquChgTime;
	u16			Alone2WaitChgDly_SocLow;////静置转充电等待延时
	
	//charge
	u8			ChgToAloneDly_Curr;
	u8    		ChgToWaitDisDly_CurrOverP;
	u8			ChgCurrOverPFlag;	//充电过流标志位
	u8			ChgTempPFlag;		//充电过温、欠温标志
	u8    		ChgToWaitDisFlag;//充电 转放电等待 标志
	u16    		ChgToLockDly_OverCurr;//频繁过流转锁定
	u8 			ChgToWaitDisDly_CommErr;

	//discharge
	u16			DisToWaitChg_CellMinDly;
	u16           DisToWaitChg_CellAvgDly;
	u8			DisToWaitChg_DisCurrOverDly;
	u8			DisToWaitChg_ParallDly;
	u8			DisChgToAloneDly_Curr;
	u8			DishgCurrOverPFlag;	//放电过流标志位
	u8 			DisToLockDly_PackUnbal;
	u16    		DisToLockDly_OverCurr;//频繁过流转锁定
	//waitdis
	u32    		WaitDis7DayDly;
	u8 			WaitDisToLockDly_ChgRlyErr;
	u8			WaitDisToDisDly_Curr;
	u8			WaitDisToAloneDly_CurrP;
	u8			WaitDisToLockDly_CellUV;
	u16			WaitDisToAloneDly_TempP;//如果是 充电过温、欠温 转 放电等待，那么5分钟恢复静置
	
	//waitchg
	u16          WaitDistoLockDly_CellKill;
	u16			WaitChgToAloneDly_CVNormal;
	u16			WaitChgToChgDly_Curr;
	u16			WaitChgToAloneDly_Comm;////恢复心跳 充电等待转 静置
	u16			WaitChgToLockDly_Comm;////无心跳 充电等待转 锁定
	u16			WaitChgToAloneDly_CurrP;//如果是 放电过流 转 充电等待，那么1分钟恢复静置

	//lock
	u8			LockModeDisRlyErrDly;
	u8			LockModeChgRlyErrDly;
	u16			LockModeCellUVPowerOff;
	u16			LockToStandbyDly_SelfReset;
	u16			LockToChgDly_Comm;	////锁定时，有心跳，转 充电等待

	u8          gbDcbreakerTripCnt;
	u16         BrkTripDisCnt;		//断路器脱扣禁止 计数器
	
	uint8_t 	setBMSForceOutput;
	uint8_t 	setBMSForceOutputCnt;
	uint8_t 	setBMSForceOutputTimeOut;
	
	u8 		setBmsTurnOffOutput;
	u8      OnceVerErr;
		s16 testDly;
}BMSCTRL_CTX;

extern BMSCTRL_CTX g_BmsCtrlCtx; //应用上下文


void InitBmsCtrl(void);
void fnBmsCtrlProc(void);
void fnBmsModeSwitch(void);
void fnModFanAndHeatCtrl(void);
void fnBattChgModeSwitchCtrl(void);
void fnCalcLimitChgValue(void);

void fnTurnToPowerOnMode(void);
void fnTurnToStandbyMode(void);
void fnTurnToAloneMode(void);
void fnTurnToChargeMode(u8 Reason);
void fnTurnToDisChgMode(u8 Reason);
void fnTurnToWaitChgMode(u8 Reason);
void fnTurnToWaitDisMode(u8 Reason);
void fnTurnToLockMode(unsigned char byLockReason);
void fnTurnToTestMode(void);
void fnModeSwitchRecord(unsigned char bySwitchReason);

void BMS_EnterLock(void);

void BMS_ModePoweon(void);		//上电模式处理
void BMS_ModeStandby(void);		//启动模式 处理
void BMS_ModeAlone(void);		//静置模式 处理
void BMS_ModeCharge(void);		//充电模式 处理
void BMS_ModeDischarge(void);	//放电模式 处理
void BMS_ModeWaitChg(void);		//充电等待模式 处理
void BMS_ModeWaitDischge(void);	//放电等待模式 处理
void BMS_ModeLock(void);		//锁定模式 处理
void BMS_ModeTest(void);

void BMS_updateWorkSta(void);	//更新开关机、工作状态

void fnSysFanAndHeatCtrl(void);	//电池系统风机和加热控制
void fnGRES_Led_Ctrl(void);	//指示灯控制
void LEDRunDisplay(uint8_t Time);

void BMS_TripCtrl(void);
	
#ifdef  __cplusplus
}
#endif


#endif


