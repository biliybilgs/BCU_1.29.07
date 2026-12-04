/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     Parallel.c
  * @author   scf
  * @version  V1.00
  * @date     2021-09-06
  * @brief    Parallel file.
  ******************************************************************************
  * @history
  */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __PARALLEL_H_
#define __PARALLEL_H_

#ifdef __cplusplus
 extern "C" {
#endif  /* __cplusplus */

/* INCLUDES ----------------------------------------------------------------- */

#include "stm32f10x.h"
#include "Global.h"
#include "CommonDefine.h"

/** 
 * @addtogroup Parallel
 * @{
 */

/* MACROS  ------------------------------------------------------------------ */
#define PARALL_CMD_CELL_TEMP		0x01
#define PARALL_CMD_CHG_LIMIT		0x02
#define PARALL_CMD_VOLT_CURR		0x03
#define PARALL_CMD_SOC_SOH			0x04
#define PARALL_CMD_ALARM_DATA		0x05
#define PARALL_CMD_ALARM_DATA2		0x06
#define PARALL_CMD_DIS_LIMIT		0x07
#define PARALL_CMD_CELL_TEMP_POS	0x08//单体电压、温度最值定位


#define PARALLEL_SEND_INTERVAL 100  //500
#define PARALL_NUM	17

/* TYPEDEFS ----------------------------------------------------------------- */
//并机数据
typedef struct 
{
	uint16_t SysCellMaxVolt;
	uint16_t SysCellMinVolt;	
    s16 SysBatMaxTemp;
	s16 SysBatMinTemp;
	
	u16 CellMaxPack;	//最高单体所在PACK
	u16 CellMaxPackNum; //最高单体编号
	u16 CellMinPack;	//最低单体所在PACK
	u16 CellMinPackNum; //最低单体编号
	
	u16 TempMaxPack;   	//最高温度单体所在PACK
	u16 TempMaxPackNum;   //最高温度单体编号
	u16 TempMinPack;   	//最低温度单体所在PACK
	u16 TempMinPackNum;   //最低温度单体编号 //54
	
	uint16_t ChgVoltLimitPos;
	uint16_t ChgVoltLimitNeg;
	uint16_t ChgCurrLimitPos;
	uint16_t ChgCurrLimitNeg;

	uint16_t DisVoltLimitPos;
	uint16_t DisVoltLimitNeg;
	uint16_t DisCurrLimitPos;
	uint16_t DisCurrLimitNeg;
	
	uint16_t ChgCurrPos;
	uint16_t ChgCurrNeg;
	uint16_t DisCurrPos;
	uint16_t DisCurrNeg;
	
	uint8_t	SysSoc;
	uint8_t	SysSoh;
	uint8_t	WorkMode;
	BAT_SYS_STA	Alarm;
	
	uint16_t CommErrCount;
}BMS_PARALL_DATA;

typedef struct 
{
	u16 ParallCommOnlineChk;	//按位表示
	u16 ParallCommOnlineAlm;	//并机通信异常

	u8 ParallAddrCOnflictClearDly;
	u8 ParallAddrCOnflictCnt;
	u8 ParallAddrCOnflictChk;
	u8 ParallAddrCOnflictAlm;
	
	u8 HisParallelMode;
	u8 HisDeviceAddr;
	u8 HisParallelNum;
}BMS_PARALL_DEAL;


/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */
extern BMS_PARALL_DATA	g_BmsParallData[PARALL_NUM]; //应用上下文
extern BMS_PARALL_DEAL	g_BmsParallDeal;

/* GLOBAL FUNCTIONS --------------------------------------------------------- */

void PARALLEL_init(void);
void PARALLEL_Analyse(u8 RecSourAdr, u8 RecDestAdr, u8 RecCmd);
void PARALLEL_CommTask(void);//并机通信函数
//并机-发送数据
int PARALLEL_Send(u8 Cmd, u8 Ptp, u8 DestAddr, u8 SourAddr, u8 Cnt, u8 DSeg);
void PARALLEL_CommErrDeal(void);//并机通信异常判断和处理
void PARALLEL_CycleSend(void);//并机-周期发送数据
void PARALLEL_AddrConflictDeal(void);//并机地址冲突处理和判断


	
/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */

typedef struct
{
    u8 ForceCalcLimit;     // 强制立即计算限流标志
    u8 FastSendFlag;       // 并机快速发送限流标志
    u8 FastSendCnt;        // 快速发送次数计数
    u8 Reason;             // 触发原因：0=无，1=断路器断开，2=万转开关断开
} PARALLEL_LIMIT_EVT;

extern PARALLEL_LIMIT_EVT g_ParallelLimitEvt;



#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* __PARALLEL_H_ */

/**
 * @}
 */

/***************************** END OF FILE ************************************/

