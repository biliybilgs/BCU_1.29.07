#ifndef _TASK_BMSPACK_H
#define _TASK_BMSPACK_H 

#ifdef  __cplusplus
extern  "C" {
#endif


#include "stm32f10x.h"
#include "CommonDefine.h"
#include "Global.h"


#define CAN_PACK_BPS    	125000 //125K  250000 //250K  

//2选1, CAN1 frame format, 0:standard; 1:extened
//#define CAN1_FRAME_FORMAT		CAN_FRAME_FORMAT_STD		   //标准帧 0	 
#define CAN1_FRAME_FORMAT	CAN_FRAME_FORMAT_EFF		    //扩展帧 1	 

#define ADDR_BCU		        0x40	   //BCU地址	
#define ADDR_BROADCAST		    0xFF	   //广播的目的地址	

//CAN 协议优先权说明
#define CAN_PRI_CTRL	0x00 //	遥控	控制指令
#define CAN_PRI_PARA	0x01 //	遥调	参数调试指令
#define CAN_PRI_STA		0x02 //	遥信	状态查询指令
#define CAN_PRI_DATA	0x03 //	遥测	数据查询指令，允许主动上报

//R为帧类型，R为1时表示该帧为应答帧，R为0时表示该帧为下询帧。
#define CAN_RR_REQ	0 //
#define CAN_RR_RES 1 //



#define COMM_MODULE_ERR_CNT		20		//模块通讯故障门槛值
	
#define PACK_SEND_INTERVAL  	300  //500


#define PACK_BAL_FAIL_MAX_CNT	3	//均衡失败最大次数，超过它，就关闭该包的均衡功能
#define PACK_BAL_PAUSE_MAX_CNT	3	//均衡暂停最大次数，超过它，就暂停该包的均衡充功能

#define PACK_BAL_INTERVAL   	  3800     //均衡间隔修改为3800ms(与1200ms回落时间合计5s) lsy20261130
#define PACK_BAL_INTERVAL_2   	3800     //均衡间隔修改为3800ms(与1200ms回落时间合计5s，不再区分高低端段) lsy20261130
#define PACK_SYNC_SAMP_TOUT  	  1000     //同步采样超时时间
#define PACK_BAL_CHG_TOUT  		  15000    //均衡充保持时间修改为15s lsy20261130
#define PACK_BAL_DISCHG_TOUT  	15000    //均衡放保持时间修改为15s lsy20261130
#define PACK_BAL_CMD_TOUT  		  1200     //均衡命令生效超时时间
#define PACK_BAL_V_DROP_TIM  	  1200     //单体电压回落时间

#define PACK_BAL_CMD_CHG			0x1	//均衡充命令
#define PACK_BAL_CMD_DISCHG			0x2	//均衡放命令
#define PACK_BAL_CMD_CHG_STOP		0x3	//均衡充 停止命令
#define PACK_BAL_CMD_DISCHG_STOP	0x4	//均衡放 停止命令


//balance process
#define PACK_BAL_IDEL				0x0		//空闲
#define PACK_BAL_START_SAMP			0x1		//开始同步采样
#define PACK_BAL_WAIT_SAMP			0x2		//等待同步采样完成
#define PACK_BAL_JUDGE				0x3		//均衡判断
#define PACK_BAL_WAIT_CHG_F			0x4		//等待均充标志
#define PACK_BAL_CHG_KEEP			0x5		//均充保持
#define PACK_BAL_WAIT_DISCHG_F		0x6		//等待均放标志
#define PACK_BAL_DISCHG_KEEP		0x7		//均放保持
#define PACK_BAL_WAIT_DISCHG_F_CLR	0x8		//等待均放标志清零
#define PACK_BAL_WAIT_CHG_F_CLR		0x9		//等待均充标志清零
#define PACK_BAL_WAIT_VOLT_DROP		0xA		//等待均充标志清零

#define CAN_HALL_REPORT_CYCLE       20  //20ms
#define CAN_HALL_COMM_ERR_CNT       (30000/CAN_HALL_REPORT_CYCLE)       //30s

typedef enum
{
	//控制指令
	CTRL_SOFT_RESET 	= 0x00, //复位命令
	CTRL_ON_OFF 		= 0x01, //开关机命令(55:开机,AA:关机)
	CTRL_BALANCE		= 0x02,	//下发均衡控制
	CTRL_FAN_HEAT	 	= 0x03, //风机/加热使能控制
	
	//参数调试指令
	SET_ADDR 			= 0x00, //设置PACK地址
	SET_PARA 			= 0x01, //设置PACK基础参数
	
	//状态查询指令
	QUERY_STA 			= 0x00, //查询BMU状态数据
	QUERY_ALARM			= 0x01, //查询BMU告警数据
	
	//数据查询指令，允许主动上报
	QUERY_DATA_BASIC	= 0x00, //查询BMU基本数据
	QUERY_DATA_EX		= 0x01, //查询BMU扩展数据
	QUERY_LIMIT			= 0x02, //查询充放电电压电流限制
	QUERY_PARA			= 0x03, //查询BMU参数信息
	QUERY_VER			= 0x04, //查询BMU软件版本号
	QUERY_ADDR			= 0x05, //查询BMU地址
	QUERY_DATA_DEBUG	= 0x06, //查询BMU调试数据
	
}PACK_CMD;

typedef enum
{
	ON_CMD = 0xAA,
	OFF_CMD = 0x55,
}ON_OFF_CTRL;

typedef union
{
	uint8_t Buf[8];
	struct{
		uint16_t Word1;
		uint16_t Word2;
		uint16_t Word3;
		uint16_t Word4;
	}Words;

	struct{
		uint8_t Byte1;
		uint8_t Byte2;
		uint8_t Byte3;
		uint8_t Byte4;
		uint8_t Byte5;
		uint8_t Byte6;
		uint8_t Byte7;
		uint8_t Byte8;
	}Bytes;
}TCANDATA;

//CAN通信标识符结构
typedef union{
    uint32_t All;
    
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
        unsigned PTP        : 1;    //
        unsigned reserve    : 3;    //对齐
    }Bits;
}TCANID;

//CAN通信标识符结构
typedef union{
    u32 All;
    
    struct{
        u16 LowWord;
        u16 HighWord;
    }Words;
    
    struct{
        u32 Seg		: 4; //数据段
		u32 CmdAux	: 4; //auxiliary cmd
        u32 Dst  	: 8; //目的地址
        u32 Src  	: 7; //源地址	
        u32 RR      : 1; //R为1时 为应答帧，R为0时 为下询帧
        u32 Cmd     : 3; //命令	
        u32 Pri		: 2; //优先级，从最高0设置到最低3
        u32 Rsvd	: 3; //对齐
    }Bits;
}CAN_ID_PACK_t;



//======================= 程序升级 ======================
typedef enum
{
	OnlineCheck = 0x01,
	EraseFlash = 0x03,
	SetBaudRate = 0x04,
	BlockWriteInfo = 0x05,
	WriteBlockFlash = 0x06,
	BlockReadInfo = 0x07,
	ReadBlockFlash = 0x08,
	ExcuteApp = 0x09,
	CmdFaild = 0x00,
	CmdSuccess = 0x0A,
}UPDATE_PRO_CMD;

//
typedef struct 
{
	uint8_t DestAddr;
    uint8_t SourAddr;
    uint8_t Cmd; 
}UPDATE_PRO_CANID;

typedef struct 
{
	uint8_t AskPackAddr;
	uint8_t ParallReportStep;
	
	uint32_t SendTout;//发送给模块can数据计时用
	uint32_t ParallelCommTime;
	uint8_t CommErrCnt[20];
	uint8_t ReadSoftVer[20];
}PACK_CTX;

extern PACK_CTX g_Pack; //应用上下文

typedef struct 
{
	u32 u32Time;
	u16 CommErrCnt;
	s8 CommFlg;  //-1:通讯异常
	s8 DataValid;  // -1:数据无效
}CAN_HALL_COMM;
extern CAN_HALL_COMM CanHall;

//初始化
void PACK_Init(void);

void PACK_Comm(void);//pack communication process

//模块-发送数据
int PACK_Send(u8 Cmd, u8 CmdAux, u8 Dst, u8 Src, u8 Pri, u8 DSeg, u8 RR);
void AnalyseBmsPackRcv(void);//模块-解析数据
void ClearBmsPackDat(void);//模块-清除模块数据
void BmsPackSendPro(void);//模块-周期发送数据查询数据

void PACK_BalCtrl(void);
void PACK_BalBetweenPacks(void);	//包间均衡判断
void CheckCanHallComm(void);

extern u32 g_BalTimeChg[16][16];	//每颗电芯累计均充时间(秒) lsy20261130
extern u32 g_BalTimeDis[16][16];	//每颗电芯累计均放时间(秒) lsy20261130
void PACK_BalTimeStat(void);		//每颗电芯均充均放时间统计函数 lsy20261130

#ifdef  __cplusplus
}
#endif
#endif


