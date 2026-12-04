#ifndef __CANCOMM_H_
#define __CANCOMM_H_ 

#ifdef  __cplusplus
extern  "C" {
#endif

#include "stm32f10x.h"
#include "CommonDefine.h"
#include "Global.h"
	
//KOYOE_CANBUS CMD
#define KOYOE_CMD_SYS_DATA       			0x18FAD0  //100ms
#define KOYOE_CMD_SYS_DATA2       			0x18FAD2  //100ms
#define KOYOE_CMD_SYS_CURR_LIMIT      		0x18FAD4  //1000ms
#define KOYOE_CMD_FAULT_DATA       			0x18FAD5  //100ms
#define KOYOE_CMD_CELL_TEMP_DATA       		0x18FAD6  //1000ms
#define KOYOE_CMD_CELL_VOLT_DATA       		0x18FAD7  //1000ms
#define KOYOE_CMD_ALARM_DATA      			0x18FAD9  //500ms
#define KOYOE_CMD_BMS_VAR_DATA       		0x18FADF  //5000ms

//MEGAREVO_CANBUS CMD
#define MEGAREVO_CMD_SYS_CURR_LIMIT       	0x1F000300  //500ms
#define MEGAREVO_CMD_SYS_DATA       		0x1F000301  //500ms
#define MEGAREVO_CMD_CELL_DATA     			0x1F000302  //500ms
#define MEGAREVO_CMD_ALARM_DATA       		0x1F000303  //500ms
#define MEGAREVO_CMD_POWER_LIMIT       		0x1F000304  //500ms

//科耀CAN通信标识符结构
typedef union{
    u32 All;
    
    struct{
        uint16_t LowWord;
        uint16_t HighWord;
    }Words;
    
    struct{
        unsigned SourAddr   : 8;    //源地址
        unsigned Cmd	    : 24;    //命令
    }Bits;

}KOYOE_CANBUS_ID;

__packed union  TABLE1
{
	u8 All;
	__packed struct{
		unsigned Reserve1  			    :2;	
		unsigned BmsChgSta				:2;	//BMS充电状态
		unsigned Reserve2				:2;	
		unsigned BmsAlmLevel			:2;	//BMS告警/故障等级
	}Bit;
};
__packed union  TABLE2
{
	u8 All;
	__packed struct{
		unsigned Reserve1  			    :4;	
		unsigned BmsWorkSta				:4;	//BMS工作状态
	}Bit;
};
__packed union  TABLE3
{
	u8 All;
	__packed struct{
		unsigned BattType				:4;	//BMS充电状态
		unsigned Reserve1				:4;	
	}Bit;
};
__packed union  TABLE4
{
	u8 All;
	__packed struct{
		unsigned BatVoltFault  			:2;	//电池总压故障
		unsigned CellVoltFault			:2;	//单体电压故障
		unsigned BatTempFault			:2;	//电池温度异常
		unsigned SocFault				:2;	//电池SOC异常
	}Bit;
};
__packed union  TABLE5
{
	u8 All;
	__packed struct{
		unsigned SocRateAbnormal  		:2;	//电池SOC跳变异常
		unsigned Reserve1  			    :2;	
		unsigned DisCurrFault			:2;	//放电电流故障
		unsigned ChgCurrFault			:2;	//充电电流故障
	}Bit;
};

__packed union  TABLE6
{
	u8 All;
	__packed struct{
		unsigned InsulationFault  		:2;	//绝缘故障状态
		unsigned BMUComErrFault			:2;	//BMU通讯故障
		unsigned Reserve2				:2;	
		unsigned PackConsistence		:2;	//电池包一致性故障状态
	}Bit;
};

__packed union  TABLE7
{
	u8 All;
	__packed struct{
		unsigned Reserve1				:8;	
	}Bit;
};

__packed union  TABLE8
{
	u8 All;
	__packed struct{
		unsigned OverChgFault  			:2;	//电池过充故障
		unsigned Reserve1				:2;	//BMU通讯故障
		unsigned PosPoleRelayFault 		:2;	//正极继电器故障
		unsigned NegPoleRelayFault 		:2;	//负极继电器故障
	}Bit;
};

__packed union  TABLE9
{
	u8 All;
	__packed struct{
		unsigned Reserve1  			    :2;	//电池过充故障
		unsigned Reserve2				:2;	//BMU通讯故障
		unsigned PosPoleRelayFault 		:2;	//正极继电器故障
		unsigned NegPoleRelayFault 		:2;	//负极继电器故障
	}Bit;
};

__packed union  TABLE10
{
	u8 All;
	__packed struct{
		unsigned BatVoltAlm  			:2;	//电池总压报警
		unsigned CellVoltAlm			:2;	//单体电压报警
		unsigned BatTempAlm				:2;	//电池温度报警
		unsigned SocAlm					:2;	//电池SOC报警
	}Bit;
};

__packed union  TABLE11
{
	u8 All;
	__packed struct{
		unsigned Reserve1  				:2;	//
		unsigned Reserve2 			    :2;	
		unsigned DisCurrAlm   			:2;	//放电电流告警
		unsigned ChgCurrAlm   			:2;	//充电电流告警
	}Bit;
};

__packed union  TABLE12
{
	u8 All;
	__packed struct{
		unsigned InsulationAlm  		:2;	//绝缘故障状态
		unsigned BMUComErrAlm			:2;	//BMU通讯故障
		unsigned CellvoltDifAlm			:2;	//单体压差过大报警
		unsigned CellTempDifAlm			:2;	//单体温差异常报警
	}Bit;
};


__packed typedef struct{
	union  TABLE1		table1;
	union  TABLE2		table2;
	union  TABLE3		table3;
	union  TABLE4		table4;
	union  TABLE5		table5;
	union  TABLE6		table6;
	union  TABLE7		table7;
	union  TABLE8		table8;
	union  TABLE9		table9;
	union  TABLE10		table10;
	union  TABLE11		table11;
	union  TABLE12		table12;
}KOYOE_STA;

typedef struct{
	u32 CycleDealTim;
	u32 CycleSendTim;
	u32 Dly500msCnt;
	u32 Dly1000msCnt;
	u32 Dly5000msCnt;
}KOYOE_Tim;

typedef struct{
	u16 AlarmLevel;
	u16 RemainChgCap;
	u16 RemainDisCap;
	u32 CycleTime;
}MEGAREVO_DATA;

void CanComm_Init(void);
void KOYOE_CycleDealData(void);
void KOYOE_CycleSendProc(void);
void CanSendDeal(void);
void MEGAREVO_CycleDealData(void);
void MEGAREVO_CycleSendProc(void);
#endif

