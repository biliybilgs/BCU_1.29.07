#ifndef __THIRD_H_
#define __THIRD_H_ 



#ifdef  __cplusplus
extern  "C" {
#endif

#include "stm32f10x.h"
#include "CommonDefine.h"
#include "Global.h"
#include "CanComm.h"
//uint8_t VoltCurrLimit;


//PCS_CAN_CMD
#define CAN2_THIRD_BPS_PCS    	125000    //125K
#define CAN2_FRAME_FORMAT_PCS	  CAN_FRAME_FORMAT_EFF		    //扩展帧 1

#define VOLT_CURR_LIMIT_PCS			0x80 //充电电压、电流限制
#define SOC_SOH_DATA_PCS			0x81 //soc、soh
#define VOLT_CURR_DATA_PCS			0x82 //当前电压、电流
#define VOLT_CELL_MAX_MIN_PCS		0x83 //最高电池电压、最低电池电压信息
#define TEMP_CELL_MAX_MIN_PCS		0x84 //最高温度、最低温度信息
#define SYS_STATU_PCS				0x85 //工作状态
#define CHG_DISCHG_NUM_PCS			0x86 //充放电次数
#define CHG_DISCHG_POWER_PCS		0x87 //累计充放电电量
#define SYS_SOFTVER_PCS				0x8F
#define ALARM_CODE_PCS				0xC0 //告警状态代码
#define DEBUG_CODE_PCS				0xD0 //告警状态代码
#define CMD_OFF_PCS				    0x00
#define CMD_FORCE_OUTPUT_PCS		0x10
#define CMD_RESET_PCS				0x11 //控制箱复位
#define CMD_OFF_OUTPUT_PCS			0x12
#define CMD_PCS_ONLINE_NUM			0x13 //pcs在线个数

#define PCS_ONLINE_CMD_CYCLE       	5000  //5s
#define PCS_OFFLINE_CNT       		6  //30s

//UPS_CAN_CMD
#define CAN2_THIRD_BPS_UPS    	125000    //125K
#define CAN2_FRAME_FORMAT_UPS	  CAN_FRAME_FORMAT_EFF		    //扩展帧 1

#define VOLT_CURR_LIMIT_UPS			0x41
#define SOC_SOH_DATA_UPS			  0x42
#define VOLT_CURR_DATA_UPS			0x43
#define VOLT_CELL_MAX_MIN_UPS		0x44
#define TEMP_CELL_MAX_MIN_UPS		0x45
#define SYS_STATU_UPS				    0x46
#define CMD_UPS_OFF_UPS				  0x47
#define CMD_FORCE_OUTPUT_UPS		0x48
#define CMD_RESET_UPS				    0x11	//控制箱复位

#define DLY_100MS_5	        5   //500ms
#define DLY_100MS_10	    10   //1000ms
#define DLY_100MS_50	    50   //5000ms

#define CAN_MSGS            20

typedef union
{
	u8 Buf[8];
	
	struct{
		uint32_t u32Word1;
		uint32_t u32Word2;
	}u32Words;
		
	struct{
		uint16_t Word1;
		uint16_t Word2;
		uint16_t Word3;
		uint16_t Word4;
	}Words;

	struct{
		u8 Byte1;
		u8 Byte2;
		u8 Byte3;
		u8 Byte4;
		u8 Byte5;
		u8 Byte6;
		u8 Byte7;
		u8 Byte8;
	}Bytes;
}THIRD_CAN_DATA_T;

typedef struct{
	KOYOE_CANBUS_ID       		IdBuf[CAN_MSGS];
	THIRD_CAN_DATA_T            DataSegBuf[CAN_MSGS];
	u8 Rin;
	u8 Rout;
	u8 Nums;
}CAN_TX_QUEUE_T;

//CAN通信标识符结构

typedef union{
    u32 All;
    
    struct{
        uint16_t LowWord;
        uint16_t HighWord;
    }Words;
    
    struct{
        unsigned DataSeg    : 3;    //数据段
		unsigned CNT		: 1;	//后续数据标识
        unsigned SourAddr   : 8;    //源地址
        unsigned DestAddr   : 8;    //目标地址
        unsigned Cmd        : 8;    //命令
		unsigned PTP        : 1;    //PTP
        unsigned reserve    : 3;    //对齐
    }Bits;

}Pcs_THIRD_CAN_ID;//PCS协议

typedef union{
    u32 All;
    
    struct{
        uint16_t LowWord;
        uint16_t HighWord;
    }Words;
    
    struct{
        unsigned DataSeg    : 3;    //数据段
		unsigned CNT		: 1;	//后续数据标识
        unsigned SourAddr   : 8;    //源地址
        unsigned DestAddr   : 8;    //目标地址
        unsigned PTP        : 1;    //PTP
        unsigned Cmd        : 8;    //命令
        unsigned reserve    : 3;    //对齐
    }Bits;

}Ups_THIRD_CAN_ID;//Ups协议


typedef union{
    u8 All;

    struct{
        unsigned BattOverVolt		: 1;    //电池过压告警
		unsigned BattUnderVolt		: 1;    //电池欠压告警
		unsigned BattChgCurrOver	: 1;    //电池充电过流告警
		unsigned BattDisCurrOver	: 1;    //电池过压告警
		unsigned Reserve			: 4;	//预留
    }Bits;

}BMS_ALARM;

typedef struct 
{
	u32 SendIntevalTim;
	u8  RcvFlag;
	u8  SendCnt;
	
	u32	InvCommDetectT;//逆变器心跳检测时间

	u8  CmdUpsOffAlylize;	//发送使能,只能发送一个回合关机命令,否则UPS会一直无条件关机
	u8  CmdUpsOffFlag;	//发送标志,发送10次后就要清零
	u8  CmdUpsOffCnt;
	u8  CmdUpsOffUpsAddr;
	
	u8 AlarmStatus;	//旧协议告警位
	BMS_ALARM BmsAlarm;		//新协议新增告警位
	
	uint16_t StopChgAndDis;	//上传禁充禁放标志位	bit0:禁放，bit1:禁充

	u8 SCUPcsOfflineCnt;
	u8 SCUPcsOfflineFlg;
	
}THIRD_CTX_T;

extern THIRD_CTX_T g_ThirdCtx; //应用上下文

typedef struct 
{
	u16 SysChgCurrPos;
	u16 SysChgCurrNeg;
	u16 SysDisCurrPos;
	u16 SysDisCurrNeg;
	
	u16 SysSocAvg;		
	u16 SysSohAvg;	
	
	u16 CellMaxVolt;
	u16 CellMaxPack;	//最高单体所在PACK
	u16 CellMaxPackNum; //最高单体编号
	u16 CellMinVolt;
	u16 CellMinPack;	//最低单体所在PACK
	u16 CellMinPackNum; //最低单体编号
	
	s16 CellMaxTemp;
	u16 TempMaxPack;   	//最高温度单体所在PACK
	u16 TempMaxPackNum; //最高温度单体编号
	s16 CellMinTemp;
	u16 TempMinPack;   	//最低温度单体所在PACK
	u16 TempMinPackNum; //最低温度单体编号
	
	u16 ChgLimitVoltPos;
	u16 ChgLimitVoltNeg;
	u16 ChgLimitCurrPos;
	u16 ChgLimitCurrNeg;	
	
	u16 DisLimitVoltPos;
	u16 DisLimitVoltNeg;
	u16 DisLimitCurrPos;
	u16 DisLimitCurrNeg;	
	
	BAT_SYS_STA	Alarm;
	
	u16 DisAndChgCurrPos;
	u16 DisAndChgCurrNeg;	
} THIRD_PARALLEL_DATA_T;
extern THIRD_PARALLEL_DATA_T g_ParallelData; //应用上下文

void THIRD_Init(void);
//发送函数
bool THIRD_SendPcs(u8 Cmd, u8 Ptp, u8 DestAddr, u8 SourAddr, u8 Cnt, u8 DSeg);
bool THIRD_SendUps(u8 Cmd, u8 Ptp, u8 DestAddr, u8 SourAddr, u8 Cnt, u8 DSeg);

void CheckPcsComm(void);
void THIRD_CycleDeal(void);//CAN3周期数据和发送处理
void Pcs_THIRD_Analyse(void);//CAN3接收解析并发送
void Ups_THIRD_Analyse(void);//CAN3接收解析并发送
//CAN3任务函数
extern void THIRD_Process(void);

//并机电池通信在线数量计算
u8 fnParallelOnlineNum(void);
//并机电池可放电在线数量
u8 fnParallelCanDisBatNum(void);
//并机电池可充电在线数量
u8 fnParallelCanChgBatNum(void);
//并机电池总放电电流
uint16_t fnParallelBatTotalDisCurr(void);
//并机电池总充电电流
uint16_t fnParallelBatTotalChgCurr(void);
//并联电池不可以减少并机个数并继续放电
bool fnParallelBattContinueDis(void);
//并联电池电池过压告警
bool fnParallelBatCellOverVolt(void);
//并联电池欠压告警
bool fnParallelBatCellUnderVolt(void);
//并联电池充电过流告警
bool fnParallelBatChgOverCurr(void);
//并联电池充电过流告警
bool fnParallelBatDisOverCurr(void);
//并机可放电电池柜不能再继续放电
bool fnParallelCanDisBatCantDis(void);
//并联电池任一不能充电
bool fnParallelAnyBatCantChg(void);
//并联电池任一不能放电
bool fnParallelAnyBatCantDis(void);
//并联电池任一转锁定
bool fnParallelAnyBatToLock(void);

bool fnParallel_F_Dis_Status(void);
void fnParallel_F_Dis_Set(void);
bool fnParallel_F_Chg_Status(void);
void fnParallel_F_Chg_Set(void);

bool fnParallel_UV_P_Status(void);
void fnParallel_UV_P_Set(void);

#endif

