#ifndef __GLOBAL_H
#define __GLOBAL_H

#ifdef __cplusplus
 extern "C" {
#endif

#include "stm32f10x.h"
#include "time.h"
#include "CommonDefine.h"

#define CHECK_DLY_10MS	10

#define INIT_ALARM_DLY_3S	(3000/CHECK_DLY_10MS)
#define INIT_ALARM_DLY_10S  (15000/CHECK_DLY_10MS)

typedef union{
	u8	time[8];////time[7];//改为8，u16对齐
	struct{
		u16 Year;
		u8	Mon;
		u8	Day;
		u8	Hour;
		u8	Min;
		u8	Sec;
	}S;
}TIME;

typedef	enum
{
	BEEP_DISABLE = 0,
	BEEP_ENABLE,
}BEEP_CTRL;

typedef	enum
{
	BEEP_NONE = 0,
	BEEP_SLOW = 1,
	BEEP_QUICK = 2,
	BEEP_CONTINUE = 3,
}BEEP_TYPE;

typedef	enum
{
	SCU_PCS = 0,	
	SCU_UPS = 1,
	KOYOE_PCS = 2,
	MEGAREVO = 3,
}CANPROTOCOL;

//======================== 参数 =========================

//网络参数
typedef struct
{
	u8 ServerIp[4]; //中心服务器地址
	u16 ServerPort;//中心服务器端口
	u8 LocalIp[4];//本地IP
	u8 NetMask[4];//子网掩码
	u8 NetGateWay[4]; //网关	
	u8 Mac[6];
}TERM_NET_PARA_T;

//终端自身配置参数
typedef struct
{
	u32 	Valid;
	u32		StartupTimes;//启动次数
	u32 	SysRuntime;//系统持续运行时间
	u8		LastStartupTime[8];//最近一次启动时间
	
	int16_t LANG;     		//语言
	int16_t SYS_ID;	     	//站地址//在内存中地址: 0x2000232E
	int16_t RS485_RATE;		//RS485通信波特率
	int16_t CAN_RATE;		//CAN通信波特率*1000
	
	int16_t PARALL_STA_ID;
	int16_t WORK_MODE;
	int16_t BMS_NUM;
	
	int16_t   IN1;
	int16_t   IN1S;
	int16_t   IN2;
	int16_t   IN2S;
	
	int16_t   OUT1;
	int16_t   OUT1S;
	int16_t   OUT2;
	int16_t   OUT2S;
	
	s16 battOV_F;//battery over voltage, Forbid Charge//0x2000234a
	s16 battOV_A;//battery over voltage, alarm
	s16 battOV_P;//battery over voltage, protect
	s16 battOV_H;//battery over voltage, 
	
	s16 battUV_F;//battery uvder voltage, Forbid Charge
	s16 battUV_A;//battery uvder voltage, alarm
	s16 battUV_P;//battery uvder voltage, protect
	s16 battUV_H;//battery uvder voltage, 
	
	s16 cellOV_F;//cell over voltage, Forbid Charge//0x2000235a
	s16 cellOV_A;//cell over voltage, alarm
	s16 cellOV_P;//cell over voltage, protect
	s16 cellOV_H;//cell over voltage, 
	
	s16 cellUV_F;//cell uvder voltage, Forbid Charge
	s16 cellUV_A;//cell uvder voltage, alarm
	s16 cellUV_P;//cell uvder voltage, protect
	s16 cellUV_H;//cell uvder voltage, 
	
	u16 balChgEn;	//balance charge enable
	u16 balDischgEn;//balance discharge enable
	
	s16	cellUnbal;	//cell unbalance voltage.
	s16	cellUnbal_A;	//cell unbalance alarm
	s16	cellUnbal_P;	//cell unbalance protect
	
	s16	moduleUnbal;	//module unbalance voltage.
	s16	moduleUnbal_A;	//module unbalance alarm
	s16	moduleUnbal_P;	//module unbalance protect
	
	s16	PosNegUnbal;	//Pos and Neg unbalance voltage.
	s16	PosNegUnbal_A;	//Pos and Neg unbalance alarm
	s16	PosNegUnbal_P;	//Pos and Neg unbalance protect
	
	int16_t	FLOAT_VOLT;
	int16_t	EQUAL_VOLT;
	
	int16_t	CURR_LIMIT_C;
	int16_t	OVER_CURR_C;
	int16_t	OVER_CURR_P1_C;
	int16_t	OVER_CURR_P2_C;
	int16_t	OVER_CURR_P3_C;
	
	int16_t	CURR_LIMIT_DC;
	int16_t	OVER_CURR_DC;
	int16_t	OVER_CURR_P1_DC;
	int16_t	OVER_CURR_P2_DC;
	int16_t	OVER_CURR_P3_DC;
	
	int16_t	OVER_TEMP_START_FUN_C;	//充电过温 风机
	int16_t	OVER_TEMP_F_C;			//充电过温 降额
	int16_t	OVER_TEMP_C;			//充电过温 报警
	int16_t	OVER_TEMP_P_C;			//充电过温 保护
	
	int16_t	UNDER_TEMP_START_HEAD_C;//充电低温 加热
	int16_t	UNDER_TEMP_F_C;			//充电低温 降额
	int16_t	UNDER_TEMP_C;			//充电低温 报警
	int16_t	UNDER_TEMP_P_C;			//充电低温 保护
	
	int16_t	OVER_TEMP_START_FUN_DC;	//放电过温 风机
	int16_t	OVER_TEMP_F_DC;			//放电过温 降额
	int16_t	OVER_TEMP_DC;			//放电过温 报警
	int16_t	OVER_TEMP_P_DC;			//放电过温 保护
	
	int16_t	UNDER_TEMP_START_HEAT_DC;	//放电低温 加热
	int16_t	UNDER_TEMP_F_DC;			//放电低温 降额
	int16_t	UNDER_TEMP_DC;				//放电低温 报警
	int16_t	UNDER_TEMP_P_DC;			//放电低温 保护
	
	s16 TempUnbal_A;
	s16 TempUnbal_P;
	int16_t	TEMP_DIFFER_VALUE;
	
	s16 SOC_TooHigh;//
	int16_t	SOC_TOO_LOW;
	
	s16 insulation_A;//绝缘监测异常告警
	s16 insulation_P;//绝缘监测异常保护
	
	int16_t	BAT_AH;
	int16_t	BAT_KWH;
	
	s16	CellNum;//
	s16	packNum;//
	
	s16	sysConfigMode;	//系统配置模式
	s16	Hall;		//电流霍尔量程
	u16	TestModeEn;	//调试模式使能
	s16	breakerPointEn;	//断路器触点使能
	s16	fanManCtrl;		//风机手动控制
	s16	heatManCtrl;	//加热手动使能
	s16	canProtocol;	//CAN协议选择//0x457-1111
	u16 RemoteCtrl;		//远程控制，bit0-1, 0-无效，1-关机，2-开机;//0x458-1112
	u16 FactoryReset;	//恢复出厂设置，0xAA55有效//0x459-1113
	u16 ResetCtrl;		//复位控制，0xAA55, 有效
	u16 testIO;		//用于测试输出IO//0x45B-1115,测试IO用
	s16 CenterLine;     //中线  0：不带中线 1：带中线
	s16 FuseTempHAlm;   //保险温度告警阈值
	s16 RS485_Parity;		//校验位	
	s16 RS485_Stop_Bits;		//停止位		
	s16 CanHallEn;           //can霍尔使能
	s16 InsMonitorEn;     //绝缘监测使能
	u16 TurnOnOutput;     //闭合电池输出
	u16 TurnOffOutput;     //断开电池输出
	s16 EpoStatus;     //epo信号状态
	s16 PcsConsumeP_Manual; //Pcs耗电 0：没有pcs功耗；1：有pcs功耗
	s16 PackVoltDiffCheckEn;
	s16 ClrAlarm;			//清除报警(蜂鸣器)//
	s16 POW_CONN_TEMP_A;   	//	动力插件告警
	s16 POW_CONN_TEMP_F;	//	动力错误
	s16 POW_CONN_TEMP_P;    //动力保护
	s16 H2_Concentration_A; //氢气告警
	s16 H2_Concentration_P;//	氢气保护
	s16 H2MonitorEn;       // 氢气使能
	s16 Current_Device;    // 当前设备 是GRES-I ,GRES-II
	u16 Verify;			//校验
}TERM_CONFIG_PARA_T; 

//校准参数
typedef struct{ 							
	u16 VOLT_POS;     		//+总电压校准参数
	u16 VOLT_NEG;     		//-总电压校准参数
	u16 CHGCURR_POS;		//+充电电流校准参数
	u16 CHGCURR_NEG;  		//-充电电流校准参数
	u16 DISCHGCURR_POS;  	//+放电电流校准参数
	u16 DISCHGCURR_NEG;	 	//-放电电流校准参数
	u16 CURR_ZERO_POS;		//+电流零点校准
	u16 CURR_ZERO_NEG;		//-电流零点校准
	
	u16 InsulationPos;//绝缘采样+校准
	u16 InsulationNeg;//绝缘采样-校准
	
	u16 TEMP1;   				//温度1校准参数
	u16 TEMP2;   				//温度2校准参数
	u16 soc;//SOC校准
	u16 soh;//SOH校准
	
	u16 Verify;//校验
}TERM_ADJ_PARA;

typedef struct 
{
////	TERM_NET_PARA_T			NetPara;  //终端网络参数
	TERM_CONFIG_PARA_T 		basic;//配置参数
	TERM_ADJ_PARA 	     	adj;//采样校准参数
	
}TERMINAL_PARA_T; //终端参数 	

#define PAGE_ALM_SHOW_MAX 8
#define PAGE_ALM_SAVE_MAX 16

typedef struct{
 	TIME	Time;				//发生时间
	u8	AlmNo;  			//编号
	u8	AlmRem1;
	
	u16	AlmRem2;
	u16	AlmRem3;
	
	u16	AlmCode;   			//告警唯一编号 
}ALARM_RECORD_T;

//当前告警显示
typedef struct{
    u8 FreshFlag;
    u8 SaveCnt;  //当前页总共报警条数
	u8 FreshCnt; //刷新的报警条数
	u8 reserve;
    ALARM_RECORD_T Alarm[PAGE_ALM_SAVE_MAX];
}T_CURALARM;

//历史告警显示
typedef struct{
    u8 	FreshFlag;
    u16 Page;      //当前所处页
    u8 	ShowCnt;   //当前页总共报警条数
	u8 	LastShowCnt;   //当前页总共报警条数
	u8 	FreshCnt;  //刷新的报警条数

    u8   NextPage;
	u8   reserve;
    u16  ReadPosi;  //表示当前读到的EE位置

    ALARM_RECORD_T Alarm[PAGE_ALM_SHOW_MAX];
}T_HISALARM;

//gbBattSta
#define POWERON_MODE			0x00		//上电
#define STANDBY_MODE			0x01		
#define ALONE_MODE 				0x02		
#define CHARGE_MODE 			0x03		
#define DISCHG_MODE 			0x04		
#define WAIT_CHG_MODE	 		0x05		
#define WAIT_DIS_MODE			0x06		
#define LOCK_MODE 				0x07
#define TEST_MODE				0x08

//gbBmsOffReason
#define COMMAND_OFF				1
#define MANUAL_OFF				2
#define EOP_OFF 				3
#define POWERON_ERR_OFF			4
#define CELL_VOLT_UNDER_OFF 	5
#define BATT_VOLT_UNDER_OFF 	6
#define DIS_CURR_OVER_OFF 		7
#define CHG_CURR_OVER_OFF		8
#define DISC_TEMP_UNDER_OFF 	9
#define DISC_TEMP_OVER_OFF 		10
#define CHG_CONNECT_ERR_OFF		11
#define	DISC_CONNECT_ERR_OFF	12
#define	CHG_VOLT_OVER_OFF		13
#define	PER_DISCHG_ERR_OFF		14
#define	FIRE_PCT_OFF			15
#define	COMM_ERR_OFF			16
#define	CELL_CHANGE_RATE_OFF	17 //电芯变化率异常
#define CHG_ABLE_NO_COMM_OFF	18	//充电等待时，无光储模块心跳
#define	CELL_HIGH_PROTECT		19 //单体高压保护
#define	PARLL_PROTECT			20	//并联模式下检测到有系统转锁定
#define	REMOTE_OFF				21	//远程关机(485)
#define	RESET_OFF				22	//远程复位(485)
#define	BMU_CELL_NUM_ERR_OFF	23 //BMU电芯数版本不一致
#define	CELL_NUM_SET_ERR_OFF	24 //电芯数参数设置错误
#define CURR_ZERO_SAMP_ERR		25 //电流零点采样错误
#define CAN_HALL_COMM_ERR_OFF   26 //can霍尔通信异常
#define INS_PCT_OFF             27 //绝缘故障
#define TAMP_SAMP_FAULT_OFF     28 //温度采样故障
#define PACK_UNBAL_OFF     		29 //
#define FREQUENT_CHG_OVERCURR_OFF   30 //频繁充电过流
#define FREQUENT_DIS_OVERCURR_OFF   31 //频繁充电过流
#define	BMU_MAJOR_VER_ERR_OFF	32 //BMU硬件版本不一致
#define	H2_PROTECT				33 //氢气保护
#define	POWCONN_TEMP_OVER_PROTECT	34 //动力插件保护

//充、放电开始原因
#define START_FROM_ALONE			1 //从静止转 充、放电
#define START_FROM_WAIT_CHG			2 //从充电等待转 充电
#define START_FROM_WAIT_DISCHG		3 //从放电等待转 放电
#define START_FROM_WAIT_DISCHG_POS	4 //从+放电等待转 放电
#define START_FROM_WAIT_DISCHG_NEG	5 //从-放电等待转 放电
#define START_FROM_WAIT_CHG_POS		6 //从+充电等待转 充电
#define START_FROM_WAIT_CHG_NEG		7 //从-充电等待转 充电
#define START_FROM_ALONE_POS		8 //从+静止转 放电
#define START_FROM_ALONE_NEG		9 //从-静止转 放电

//充、放电停止原因
#define END_CURR_ZERO		0 //电流太小，转静置
#define END_CELL_VOLT		1 //到达单体截止电压
#define END_BATT_VOLT		2 //到达总电压截止电压
#define END_OC				3 //过流
#define END_OT				4 //过温
#define END_UT				5 //欠温
#define END_CELL_ABNORMAL	6 //电芯异常，短时间内电压骤降
#define END_COMM_ERR		7 //通讯异常
#define END_TIME_OUT		8 //均冲时间到/浮充时间到
#define END_PCS_OFF			9 //上报PCS关机
#define END_SOC_LOW			10 //SOC过低
#define END_PARALL_CANNT_DIS	11
#define END_REMOTE_FORCE_OFF	12 //远程控制关闭输出

//脱扣动作步骤
#define TRIP_IDLE			0x00	//空闲	
#define TRIP_KEEP			0x01	//脱扣保持最小时间
#define TRIP_FEED_DETECT	0x02	//脱扣反馈信号检测
#define TRIP_INTERVAL 		0x03	//脱扣动作间隔时间
#define TRIP_END 			0x04	//脱扣结束

//EPO关机告警 原因
#define EPO_EPO				    0 //EPO 信号
#define EPO_REMOTE_OFF		1 //远程关机(485)
#define EPO_RESET			    2 //复位(485)
#define VER_ERR			      3 //版本不一致

//断路器脱扣原因
#define B_MANUAL_CONTROL       	 			0  //手动操作
#define POS_CONTACTOR_ON_FAULT       	 	1  //正边接触器吸合故障
#define POS_CONTACTOR_OFF_FAULT          	2  //正边接触器断开故障
#define NEG_CONTACTOR_ON_FAULT       	 	3  //负边接触器吸合故障
#define NEG_CONTACTOR_OFF_FAULT          	4  //负边接触器断开故障
#define B_WAIT_DIS_CHG_CONNECT_ERR          5  //放电等待状态下充电接触器未断开或仍有充电电流
#define B_FIRE_PCT_OFF                      6  //消防保护
#define B_CELL_HIGH_PROTECT                 7  //单体高压保护
#define B_EPO      			                8  //EPO
#define B_LOCK_DISC_CONNECT_ERR          	9  //锁定状态下断放电接触器未成功仍有大于0.05C的放电电流
#define B_LOCK_CHG_CONNECT_ERR          	10 //锁定状态下断充电接触器未成功仍有大于0.05C的放电电流

//上报关机原因
#define CELL_UV_REQ_OFF 	1
#define BATT_UV_REQ_OFF		2
#define OT_ALM_REQ_OFF		3
#define UT_ALM_REQ_OFF		4
#define OC_P1_REQ_OFF		5
#define OC_P2_REQ_OFF		6
#define OC_P3_REQ_OFF		7

__packed typedef union {
	u16 All;
	__packed struct{
		unsigned    FanEnSta			:1;
		unsigned	HeatEnSta			:1;
		unsigned	Fire_Abnormal		:1;
		unsigned	RelayZL				:1;
		unsigned	FanFault			:1;
		unsigned	StaRsvd				:11;
	}Bits;
}PackSta;

//每个电池包数据
__packed typedef struct{
	u16 CellVolt[16];    //常规采样，16节单体电压  （1位整数，3位小数）
    int16_t  Temp[8];    //温度  （2位整数，1位小数）//Temp[0]~Temp[5]为电芯温度 Temp[6]、Temp[7] 为极柱温度
	u16 BalStaChg;  	  //均衡充电 状态，1:开启，0:正常关闭 或 异常关闭
	u16 BalStaChg2;  	  //均衡充电 状态，1:开启，0:正常关闭 或 充到截止电压关闭	
	u16 BalStaDischg;     //均衡放电 状态，1:开启 0:关闭，
	u16 BalStaDischg2;    //均衡放电 状态，1:开启 0:关闭 或 放到截止电压关闭
	PackSta	OtherSta;
	u16 SoftVersion;  //软件版本
	int16_t FuseTemp[2];
	int16_t FuseTempR[2];	
	
	u16 DebugDat[8];	
	u16 CellVoltR[16];    //同步采样，16节单体电压  （1位整数，3位小数）
    int16_t  TempR[8];    //温度  （2位整数，1位小数）
	u8  OnOffSta;        //开关机状态
	u8  DisAndChgSta;    //充放电状态
	u8  AlmSta;          //告警状态
	u8  WorkSta;         //工作状态		
	u16 SyncSampRcvFlag;//低6位分别代表QUERY_DATA_BASIC的6个数据段，1：接收成功。
	u16 BalFailCnt;//均衡启动失败计数器。
	u16 BalPauseCnt;//均衡暂停计数器，当电池包过均充电压后，+1，>3后，暂停均充；当平均电压<3.32V，清零。	
	int16_t  EnvTemp;
	int16_t  EnvTempR;
	u8  EnvTempInvalid;
	u8 TempInvalid[8];  //1:温度值有效；0：无效
	u8 TempInvalidAlm[8];
}BAT_PACK_DAT;

__packed union  VOLT_STA
{
	uint32_t All;
	__packed struct{
		
		unsigned Bat_OV_F_Chg	:1;	//总过压禁充battery over voltage Forbid charge		//用于通知第三方
		unsigned Bat_OV_A		:1;	//总过压告警battery over voltage alarm				//预留
		unsigned Bat_OV_P		:1;	//总过压保护battery over voltage protect//用于结束充电
		unsigned Bat_HV_P		:1;	//总高压保护battery high voltage protect				//电池充电过压故障-脱扣+告警
		unsigned Bat_UV_F_Dis	:1;	//总欠压禁放battery under voltage Forbid discharge	//用于通知第三方
		unsigned Bat_UV_A		:1;	//总欠压预警battery under voltage alarm
		unsigned Bat_UV_P		:1;	//总欠压保护battery under voltage protect//用于结束放电
		unsigned Bat_LV_P		:1;	//总低压保护battery lower voltage protect			//总低压自杀

		unsigned Cell_OV_F_Chg	:1;	//单体过压禁充 cell over voltage Forbid charge	//用于通知第三方
		unsigned Cell_OV_A		:1;	//单体过压告警 cell over voltage alarm			//保留
		unsigned Cell_OV_P		:1;	//单体过压保护 cell over voltage protect		//用于结束充电
		unsigned Cell_HV_P		:1;	//单体高压保护 cell high voltage protect 			//电芯充电过压故障-脱扣+告警
		unsigned Cell_UV_F_Dis	:1;	//单体欠压禁放 cell under voltage Forbid discharge//用于通知第三方
		unsigned Cell_UV_A		:1;	//单体欠压预警 cell under voltage alarm			//保留
		unsigned Cell_UV_P		:1;	//单体欠压保护 cell under voltage protect		//用于结束放电
		unsigned Cell_LV_P		:1;	//单体低压保护 celllower voltage protect 屏上显示  单体欠压警告（编号）
		
		unsigned CellUnbalance			:1;	//单体电压不均衡-均衡
		unsigned CellUnbalanceAlarm		:1;	//单体电压不均衡-告警
		unsigned CellUnbalancePct		:1;	//单体电压不均衡-保护

		unsigned ModUnbalance			:1;	//模组电压不均衡-均衡
		unsigned ModUnbalanceAlarm		:1;	//模组电压不均衡-告警
		unsigned ModUnbalancePct		:1;	//模组电压不均衡-保护
		
		unsigned PNUnbalance			:1;	//正负电压不均衡-均衡
		unsigned PNUnbalanceAlarm		:1;	//正负电压不均衡-告警
		unsigned PNUnbalancePct			:1;	//正负电压不均衡-保护
		
		unsigned BCUVoltSensorErr		:1;	//BCU电压传感器异常
		unsigned BMUVoltSensorErr		:1;	//BMU电压传感器异常

		unsigned Bat_OV_P_NEG			:1;	//总过压保护,负边
		unsigned Cell_OV_P_NEG			:1;	//单体过压保护,负边
		unsigned CellRatePct			:1;	//电芯变化率保护，电芯变化率比平均单体变化率差异大于（5%），认为电芯出现异常，不再充放电
		unsigned CellNumErr				:1;	//补位
		unsigned Reserve				:1;	//补位
	}Bit;
};

__packed union  CURR_STA
{
	uint32_t All;
	__packed struct{
		unsigned Chg_OC_Limit		:1;	//充电限流
		unsigned Chg_OC_A			  :1;	//充电过流告警
		unsigned Chg_OC_P1			:1;	//充电过流保护L1
		unsigned Chg_OC_P2			:1;	//充电过流保护L2
		unsigned Chg_OC_P3			:1;	//充电过流保护L3
		
		unsigned Dis_OC_Limit		:1;	//放电限流
		unsigned Dis_OC_A			:1;	//放电过流告警
		unsigned Dis_OC_P1			:1;	//放电过流保护L1
		unsigned Dis_OC_P2			:1;	//放电过流保护L2
		unsigned Dis_OC_P3			:1;	//放电过流保护L3
		unsigned BCU_CurrSensorErr	:1;	//BCU电流传感器异常
		unsigned Reserve			:21;//补位
	}Bit;
};

__packed union  TEMP_STA
{
	uint32_t All;
	__packed struct{

		unsigned ChgOverTempStartFan	:1;	//充电过温启动风机
		unsigned ChgOverTempDerating	:1;	//充电过温降额
		unsigned ChgOverTempAlarm		:1;	//充电过温告警
		unsigned ChgOverTempP			:1;	//充电过温保护
		unsigned ChgUnderTempHeat		:1;	//充电低温启动加热
		unsigned ChgUnderTempDerating	:1;	//充电低温降额
		unsigned ChgUnderTempAlarm		:1;	//充电低温告警
		unsigned ChgUnderTempP			:1;	//充电低温保护 
		
		unsigned DisOverTempStartFan	:1;	//放电过温启动风机
		unsigned DisOverTempDerating	:1;	//放电过温降额
		unsigned DisOverTempAlarm		:1;	//放电过温告警
		unsigned DisOverTempP			:1;	//放电过温保护
		unsigned DisUnderTempHeat		:1;	//放电低温启动加热
		unsigned DisUnderTempDerating	:1;	//放电低温降额
		unsigned DisUnderTempAlarm		:1;	//放电低温告警
		unsigned DisUnderTempP			:1;	//放电低温保护
	
		unsigned TempDiffAlarm			:1;	//温度不均衡告警
		unsigned TempnbalancePct		:1;	//温度不均衡保护
		unsigned BMUTempSensorErr		:1;	//BMU温度传感器异常
		unsigned WindPassT_DiffAlarm	:1;	//风道温度差告警
		unsigned DisOverTempEarlyWarn   :1; //过温预警
		unsigned DisUnderTempEarlyWarn  :1; //过温预警
		unsigned PowConnTempOverAlm		:1; //动力插件过温告警
		unsigned PowConnTempOverF		:1; //动力插件过温禁充禁放
		
		unsigned PowConnTempOverP		:1; //动力插件过温保护

		unsigned Reserve				:7;//补位

	}Bit;
};

__packed union  OTHER_STA
{
	uint32_t All;
	__packed struct{

		unsigned SOCTooHighAlm			  	:1;	//SOC过高告警            0
		unsigned SOCTooLowAlm						:1;	//SOC过低告警            1
		unsigned BMUCommErr							:1;	//模块通信异常						2
		unsigned CAN2CommErr						:1;	//外部通信连接异常       3
		unsigned RlyErr									:1;	//继电器粘连 						4
		unsigned Fire_Abnormal					:1;	//气凝胶使能	            5
		unsigned PreDisOutAbnormal			:1;	//预放电输出异常         6
		unsigned InsulationErrorAlm			:1;	//设备绝缘异常告警       7
		
		unsigned InsulationErrorPct			:1;	//设备绝缘异常保护       8
		unsigned WorkOnOff							:1;	//开关机									9
		unsigned FileReady							:1;	//1：文件就绪           10
		unsigned SysFanState						:1;	//1：风机状态		        11
		unsigned CallHallCommFault		  :1; //canhall通信中断       12
		unsigned CallHallDataInvalid	  :1; //canhall数据无效       13
		unsigned CannotChg				      :1; //禁止充电              14
		unsigned InsCommFault			      :1; //绝缘通信中断           15
		
		unsigned InsDataInvalid			    :1; //绝缘通信数据无效       16
		unsigned InsPct                 :1; //绝缘保护               17
		unsigned TampSampFault          :1; //温度采样故障            18
		unsigned CannotDisChg						:3; //禁止放电		              19 20  21
		unsigned H2CommFault						:1; //氢气传感器通信中断 				22
		unsigned H2Alarm								:1; //氢气告警           		 23
		
		
		unsigned H2Protect							:1; //氢气保护     					24
		unsigned WaterImmersionAla			:1; //水浸告警              25
		unsigned WaterImmersionPro			:1; //水浸保护	              26
		unsigned ParallCommOnlineAlm    :1; //并机通信异常           27 
		unsigned ParallAddOnlineAlm     :1; //并机地址冲突           28 
		unsigned Reserve								:3;//补位                   29 30 31 
		

	}Bit;
};

__packed typedef struct{
	union  VOLT_STA		VoltSta;
	union  CURR_STA		CurrSta;
	union  TEMP_STA		TempSta;
	union  OTHER_STA	OtherSta;	
}BAT_SYS_STA;

__packed union IN_RELAY_STU
{
	uint32_t 	All;

	
	__packed struct{
													
		unsigned SwitchOn				:1; //万转开状态
		unsigned SwitchOff				:1; //万转关状态
		
		unsigned BreakerOn				:1; //断路器闭合
		unsigned BreakerOff				:1; //断路器断开
		
		unsigned ChgRelayPosOn			:1; //充电接触器+开状态
		unsigned ChgRelayPosOff			:1; //充电接触器+关状态
		
		unsigned ChgRelayNegOn			:1; //充电接触器-开状态
		unsigned ChgRelayNegOff			:1; //充电接触器-关状态
		
		unsigned DisRelayPosOn			:1; //放电接触器+开状态
		unsigned DisRelayPosOff			:1; //放电接触器+关状态
		
		unsigned DisRelayNegOn			:1; //放电接触器-开状态
		unsigned DisRelayNegOff			:1; //放电接触器-关状态
		
		unsigned InRelay01				:1; //输入干接点1状态
		unsigned InRelay02				:1; //输入干接点2状态
	}Bit;
};
__packed union OUT_RELAY_STU
{
	uint32_t 	All;

	__packed struct{
		unsigned Switch				:1; //万转开状态
		

	}Bit;
};
__packed typedef struct{

	union  IN_RELAY_STU		InRelayStu;
	union  OUT_RELAY_STU	OutRelayStu;
}RELAY_STU;
	
__packed union RUN_STU
{
	uint32_t 	All;

	
	__packed struct{
													
		unsigned EPOOff				:1; //EPO关机标志
		unsigned ManualOn			:1; //手动开机标志
		unsigned ManualOff			:1; //手动关机标志
		unsigned FANStart			:1; //风机启动标志
		unsigned BMSReady			:1; //BMS就绪标志
		unsigned RequestForceChg	:1; //请求强充
		unsigned RequestEquleCHG	:1; //请求均充
		unsigned ForceChgCtrl		:1; //强充控制
		unsigned ForceDisCtrl		:1; //强放控制

	}Bit;
};

__packed typedef struct{
	u16 VoltPos;    	//+总电压(3位整数，1位小数)（采样）
	u16 VoltNeg;    	//-总电压
	
    u16 CoreVoltPos;  	//+总内电压(3位整数，1位小数)(自己计算)
	u16 CoreVoltNeg;  	//-总内电压	
	
	int16_t DisAndChgCurrPos;//0.1A，正:放电；负：充电。
	int16_t DisAndChgCurrNeg;
	
	u16 SocPos;   		//+SOC(自己计算)		
	u16 SohPos;   		//+SOH(自己计算)
	
	u16 gbBattSta;		//0:上电; 1:自检; 2:静置; 3:充电; 4:放电; 5:待充电; 6:待放电; 7:锁定
	u16 WorkSta;        //0:未定义，1:开机，2:关机
	u16 AlarmSta;       //0:未定义; 1:正常; 2:告警; 3:故障
	
	int16_t Temp[2];      //2个系统温度备用 (2位整数，1位小数)  （采样）
	u16 CanntChgEn;	//禁止充电使能.0x55:禁止，其他无效
	u16 CanntDisEn; //禁止放电使能
	
	u16 PackVolt[20];   //电池包电压=16节单体电压之和	
	
	u16 ChgLimitVoltPos;		//  （3位整数，1位小数）
	u16 ChgLimitVoltNeg;		//  （3位整数，1位小数）		
	u16 ChgLimitCurrPos;		//  （3位整数，1位小数）
	u16 ChgLimitCurrNeg;		//  （3位整数，1位小数）
	
    u16 DisLimitVoltPos;	//  （3位整数，1位小数）放电最低电压
	u16 DisLimitVoltNeg;	//  （3位整数，1位小数）		
	u16 DisLimitCurrPos;	//  （3位整数，1位小数）放电最大电压
	u16 DisLimitCurrNeg;	//  （3位整数，1位小数）

	u16 CellMax;			//单体最高电压
	u16 CellMaxPack;	//最高单体所在PACK
	u16 CellMaxPackNum;//最高单体编号
	u16 CellMin;			//单体最低电压	
	u16 CellMinPack;	//最低单体所在PACK
	u16 CellMinPackNum;//最低单体编号
	
	int16_t  BatMaxTemp;       	//电池最高温度(自己计算)    
	u16 MaxTempInPack;   	//最高温度单体所在PACK
	u16 MaxTempInPackNum;   //最高温度单体编号
	int16_t  BatMinTemp;       	//电池最高温度(自己计算) 	
	u16 MinTempInPack;   	//最低温度单体所在PACK
	u16 MinTempInPackNum;   //最低温度单体编号 //54

	u16 PackMaxVolt;
	u16 PackMaxVoltNum;
	u16 PackMinVolt;
	u16 PackMinVoltNum;

	u16 PackMaxTemp;
	u16 PackMaxTempNum;
	u16 PackMinTemp;
	u16 PackMinTempNum;

	u16 ChgCntToday;		//当日充电次数//63
	u16 DisCntToday;		//当日放电次数
	u16 ChgCntTotal;		//总充电次数
	u16 DisCntTotal;		//总放电次数

	u16 ChgPowerToday;	 //67
	u16 DisPowerToday;	
	u32 ChgPowerTotal;	//69//总充电电量
	u32 DisPowerTotal;		//总放电电量

//	u16 VoltPosGnd;		//去掉,将总充电、放电电量信息改为u32
//	u16 VoltNegGnd;

	u16 InsResPos;	//73//绝缘电阻
	u16 InsResNeg;

	u16 NominalVolt;	//系统标称电压
	u16 CellQty;	//CellSeriesNum;//电芯个数

	int16_t ChgCurrPos; 		//+总充电电流 //77
	int16_t ChgCurrNeg; 		//-总充电电流
	int16_t DisChgCurrPos;  	//+总放电电流
	int16_t DisChgCurrNeg;  	//-总放电电流

	int16_t CurrZeroPos; 		//电流零点
	int16_t CurrZeroNeg;  		//电流零点

	u16 CellAvgVolt;	//0.001V,总单体平均电压//83
	u16 CellAvgVoltPos;	//0.001V,单体平均电压+
	u16 CellAvgVoltNeg;	//0.001V,单体平均电压-

	u16 EstimateDisTime;   		//放电时长估算 //86
	
	//次高 次低 正边
	u16 CellMaxPos2		;//单体最高电压 次高//87
	u16 CellMaxPackPos2	;//最高单体所在PACK
	u16 CellMaxPackNumPos2	;//最高单体编号
	u16 CellMinPos2		;//单体最低电压	
	u16 CellMinPackPos2	;//最低单体所在PACK
	u16 CellMinPackNumPos2	;//最低单体编号
	
	//次高 次低 负边
	u16 CellMaxNeg2		;//负边单体最高电压 次高//93
	u16 CellMaxPackNeg2	;//最高单体所在PACK
	u16 CellMaxPackNumNeg2	;//最高单体编号
	
	u16 CellMinNeg2		;//负边单体最低电压
	u16 CellMinPackNeg2	;//最低单体所在PACK
	u16 CellMinPackNumNeg2	;//最低单体编号
	
	//次次高
	u16 CellMax3		;//单体最高电压 次次高 //99
	u16 CellMaxPack3	;//最高单体所在PACK
	u16 CellMaxPackNum3	;//最高单体编号
	u16 CellMin3		;//单体最低电压
	u16 CellMinPack3	;//最低单体所在PACK
	u16 CellMinPackNum3	;//最低单体编号
	
	//最高 最低 正边
	u16 CellMaxPos		;//正边单体最高电压//105
	u16 CellMaxPackPos	;//最高单体所在PACK，从1开始
	u16 CellMaxPackNumPos	;//最高单体编号，从1开始
	
	u16 CellMinPos		;//正边单体最低电压
	u16 CellMinPackPos	;//最低单体所在PACK
	u16 CellMinPackNumPos	;//最低单体编号
	//最高 最低 负边
	u16 CellMaxNeg		;//负边单体最高电压
	u16 CellMaxPackNeg	;//最高单体所在PACK
	u16 CellMaxPackNumNeg	;//最高单体编号
	
	u16 CellMinNeg		;//负边单体最低电压
	u16 CellMinPackNeg	;//最低单体所在PACK
	u16 CellMinPackNumNeg	;//最低单体编号
	
	s16 Temp3Max;//电池包中温度探头3的最大值 //117
	s16 Temp3Min;//电池包中温度探头3的最大值  
	
	u16 DevVer;  		//软件版本号
//	u16 Reserve01[1];   		//预留

	unsigned long long	glExiAlmList;//120

	BAT_SYS_STA	BattCheckSta; //124
	BAT_SYS_STA	BattAlarmSta; //132
	
	u32 PackCommErrChk;//140
	u32 PackCommErrAlm;//142
	
	RELAY_STU		RelayStu;//144
	union RUN_STU	RunStu;  //148

	u16 Reserve02[37];   		//预留//150

	u16 BmsCell_HV_Num;		//电芯高压报警的电芯编号	//187
	u16 BmsCell_LV_Num;		//电芯低压报警的电芯编号
	
	u16 BmsChg_OT_Num;		//充电过温预警点编号	
	u16 BmsChg_UT_Num;		//充电低温预警点编号
	u16 BmsChg_OT_P_Num;	//充电过温保护点编号	
	u16 BmsChg_UT_P_Num;	//充电低温保护点编号	
	
	u16 BmsDis_OT_Num;		//放电过温预警点编号	
	u16 BmsDis_UT_Num;		//放电低温预警点编号
	u16 BmsDis_OT_P_Num;	//放电过温保护点编号	
	u16 BmsDis_UT_P_Num;	//放电低温保护点编号
	
	u16 PowConnOT_A_Num;
	u16 PowConnOT_F_Num;
	u16 PowConnOT_P_Num;
	
	u16 BmsAloneReason;	//197
	u16 BmsChgReason;		//充电开始原因	
	u16 BmsDisReason;		//放电开始原因
	u16 BmsWaitChgReason;	
	u16 BmsWaitDisReason;	
	u16 BmsLockReason;	
	u16 BmsChgEndReason;	//充电结束原因	
	u16 BmsDisEndReason;	//放电结束原因
	u16 BmsTripReason;
	u16 BmsReqOffReason;
	
	u16 CannotChgReason;
	u16 CannotDisReason;

	u16	ModeSwichCnt;//205
	u16  ModeSwichChk[8];
	
	u8 EstimateSOC;   		//预估SOC值

	u16 DisAndChgSta;	//0：静置，1：充电，2：放电
	
	u16 RelaySta;       //输入干接点状态//address: D8/216
	
	u16 CmdOffPCSFlag;  //下发pcs关机命令
	u16 Test[3];
	u16 Test2[10];   //  230
                                      
	u16  Can2CommPcs;    //PCS通信协议   //231
	u16  Can2CommUps;    //UPS通信协议   //232
	
	u32 ShutdownTime;   //关机时间       //233 234    
	u32 PowerOnTime;   //开机时间        //235 236
	
	u16 DevVer1;  //版本号          //237
	u16 DevVer2;  //版本号
	u16 DevVer3;  //版本号
	
	u32 PackFanFaultChk;     //240
	u32 PackFanFaultAlm;     //242

	u32 PackFuseTempHChk;     //244
	u32 PackFuseTempHAlm;     //246
	u32 glExiAlmList2;
	
	s16 EnvTempAvg; //环境温度平均值;

	float f_ChgCurrPos; 		//+总充电电流//0.01A
	float f_ChgCurrNeg; 		//-总充电电流//0.01A
	float f_DisChgCurrPos;  	//+总放电电流//0.01A
	float f_DisChgCurrNeg;  	//-总放电电流//0.01A
	
	float gCurrentValueData;
	
	u16 EarlyWarnDisLimitCurr;
	s16 BatTempAvg; //电池温度平均值
	u32 BalFailPack; //bit0~bit19, 1:均衡失败，0：均衡正常
	u32 AdSocTime;//记录校准Soc时的时间
	
	s16 PowConnTempMax; //动力插件最高温度
	s16 PowConnTempMaxPackNum; //动力插件最高温度
	s16 PowConnTempMaxCellNum; //动力插件最高温度
	u16 H2Data[4];
	u16 aaa[10];
	u16 testcnt;
	u16 soctest[10];
}BMS_SYS_DAT;

__packed typedef struct
{	
	u32 BeepStyle				:8;
	
	u32 BeepEn					:1;
	u32 InRlyBreakerTrip		:1;		//输入干接点脱扣
	u32 ManualStartFlag			:1;
	u32 ManualStopFlag			:1;

	u32 InRelayEpoStop			:1;
	u32 ChgRlyCtrlPos		    :1;	   //0: 断开 1:闭合
	u32 ChgRlyCtrlNeg	    	:1;	   //0: 断开 1:闭合
	u32 DischgRlyCtrlPos	    :1;	   //0: 断开 1:闭合
	
	u32 DischgRlyCtrlNeg	    :1;	   //0: 断开 1:闭合
	u32 PreDisChgContactCtrl	:1;	   //0: 断开 1:闭合
	u32 AdjParaChg				:1; 	//AD校准参数更改标志位
	u32 SysParaChg				:1; 	//系统参数更改标志位
	
	u32 OtherParaChg			:1; 	//其他参数更改标志位
	u32 EnergyDataChg			:1; 	//电量更改保存标志位
	u32 BrkTripDis				:1; 	//断路器脱扣动作禁止标志
	u32 RemoteSysOff			:1; 	//远程关机(485)
	
	u32 RemoteSysOn				:1; 	//远程开机(485)
	u32 SystemOff				:1;	//系统下电标志
	u32 NotChg					:1;	//非充电状态标志，用于充电需求计算
	u32 Reset					:1; //复位标志
	
	u32 SohCal					:2;	//soh计算标志，0：空闲；1：放电开始，初始化；2:放电结束，计算soh
	u32 NeedAdSocFlg			:1; //已经7天未自动校准soc，需要做满充或满放校准soc标志       
	//u32 Rsvd					:1;	//保留 
	u32 ManualOffLatched :1;   //万转关机请求锁存，初始化时清零  lsy20261114
	//BMS_MANUAL_SWITCH_OFF    当前经过消抖的 OFF 输入状态，松手后允许清除
	//ManualOffLatched         本次运行期间已经接收到有效万转关机请求，一旦置位就保持
	
	u16  InitAlarmDly;
	u8 	PowerDown;     
	
	u32 FanEn ;	//Bit0-31代表pack1-32，1有效 风机启动
	u32 HeatEn ;//Bit0-31代表pack1-32，1有效 加热启动
	
	u32 BalFanEn ;	//Bit0-31代表pack1-32，1有效 风机启动//通过风机，进行包间均衡。
	
	u8   OverTempStartFan[2];     //过温启动风机
	
	u8  CanntDisKeep;
	
	u8  SysFanStartup;
	u8  SocValid;   //SOC无效标志
 
	u8 SocCalcEn;
	u8 InsFlg;
	u8 PcsConcumeP_Auto; //通过与pcs通讯自适应有无pcs功耗 1:有pcs功耗；0：没有
	u8 ChgOverCurrCnt;
	u8 DisOverCurrCnt;
	u8 SysModel;
	u8 BatTempSensorNum;
}TFLAGS;

//InRelayDat.RelaySta
#define		CHG_CONTACT1_STA				0x0001	//充电接触器+信号
#define		CHG_CONTACT2_STA				0x0002	//充电接触器-信号
#define		DIS_CHG_CONTACT1_STA			0x0004	//放电接触器+信号
#define		DIS_CHG_CONTACT2_STA			0x0008	//放电接触器-信号

#define		BMS_BREAKER_SWITCH				0x0010	//断路器 辅助触点
#define		BMS_MANUAL_SWITCH_OFF			0x0020	//万转关
#define		BMS_MANUAL_SWITCH_ON 			0x0040	//万转开
#define		IN_EPO							0x0080	//EPO

#define		IN_FIRE							0x0100	//FIRE
#define		IN_ISO							0x0200
#define		IN_RLY1_STA						0x0400	//输入干接点1
#define		IN_RLY2_STA						0x0800	//输入干接点2

#define		IN_BAL_OV						0x1000	//BAL_OV 均衡母线过压



//====================== 升级程序   ========================
typedef struct{
	u32 StartAdr;
	u32 EndAdr;
	u32 BaseAdress;
	u32 LastBaseAdress;
	u32 sendFrameSubCnt;
	u32 data_index;
	u32 data_index2;
	u32 data_size;	
	u32 fileLen;
	u32 fileLen2;
	u32 dataSegCnt;
	u8 sendStep;	
	u8 Buf[1024];    //更新Pack程序所用数据区
	u8 Enable;
}UPDATE_PRO_DAT;
//====================== 升级程序   ========================

typedef struct{
	
	TIME					SysTime;     	//系统时间
	
	BMS_SYS_DAT  			Sys;      		//BMS数据	
	BAT_PACK_DAT  			Pack[20];   	//电池包数据//BAT_PACK_NUM

	TFLAGS  				Flags;			//
	
	T_CURALARM      		gCurAlm;        //当前告警
	T_HISALARM     			gHisAlm; 		//历史告警	
	
	UPDATE_PRO_DAT          UpdateProDat;   //用于程序升级
}TERMINAL_DATA_T;

//控制信息(结构体按字节对齐,方便通信时使用)
__packed typedef struct{
	
	u32 BalChg[3]		; //均衡充电，bit0-bit16 对应cell 0 - cell 16
	u32 BalDischg[3]	; //均衡放电，bit0-bit16 对应cell 0 - cell 16
	
	u16 BalChgPackNum[3]; 	//均衡充 电池包号
	u16 BalDischgPackNum[3];//均衡放 电池包号
	
	u16 CmdBal[3];	//下发的均衡命令标志.1:均充；2:均放；3:关闭均充；4:关闭均放: 其他：无效
	
	u16 CmdSyncSamp		:1; //下发同步采样命令
	u16 BalPowEn		:1; //均衡电源使能 0：关闭；1：开启
	u16 Rvsd			:14;//
	
	u16 BalPowStartDly;//均衡电源开启，延时
}DEVICE_CTRL;
extern DEVICE_CTRL  g_Ctrl;

extern TERMINAL_DATA_T	g_Data;//终端数据
extern TERMINAL_PARA_T	g_Para;//终端参数


 extern u8 BMS_Switch_Off;
 

#define SET_LIMIT_TO(Var,Max,Min) {(Var)=((Var)>=(Max))?(Max):(Var);(Var)=((Var)<=(Min))?(Min):(Var);}
#define SET_ROUND_TO(Var,Max,Min)			{(Var)=((Var)>=(Max))?(Var-Max):(Var);(Var)=((Var)<(Min))?(Var+Max):(Var);}
#define Abs(a) 								((a>=0)? a:-a)
#define Max2(a,b)							((a>=b)? a:b)
#define Max3(a,b,c)							((a>=b)? ((a>=c)?a:c):((b>=c)?b:c))
#define Min2(a,b)							((a<=b)? a:b)
#define Min3(a,b,c)							((a<=b)? ((a<=c)?a:c):((b<=c)?b:c))
#define Between(Var,Max,Min)				((Var>=Min) ? ((Var<=Max)?1:0):0)

#ifdef __cplusplus
}
#endif

#endif








