// 全局宏定义
#ifndef _COMMON_DEFINE_H_
#define _COMMON_DEFINE_H_

#define 	SYS_I		0 //一代系统
#define		SYS_II		1 //二代系统

#define		BAT_TEMP_SENSOR_NUM		6  //一代系统温度传感器个数
#define		SYS_II_TEMP_SENSOR_NUM		8  //二代系统温度传感器个数

#define		BAT_CELL_NUM_S1			0 //定义特殊包1电芯个数	
#define		BAT_CELL_NUM_S2			0  //定义特殊包2电芯个数

//电芯soc校准表类型
#define		BAT_CAL_SHEET_50AH //陕煤50Ah电芯表
//#define		BAT_CAL_SHEET_40AH //陕煤40Ah电芯表

#define		BAT_FIRE_PTC_EN	//气凝胶消防使能

#define		BREAKER_ENABLE	//（有触点的）断路器功能使能

//控制板EPO输入直接接出来
#define ALONE_EPO

//空调应用环境(该环境下,在检测到高温或低温时，都需要开启风机，进行热量循环)
#define 		AIR_CONDITIONER	

#define		BAT_SINGLE_TYPE	//定义电池为单边类型
//can2 与第三方的通讯协议
#define		CAN2_COMM_PCS	1 //定义PCS通信协议
#define		CAN2_COMM_UPS	0 //定义UPS通信协议
#define		CAN2_COMM_PN	0 //定义pai neng(派能)通信协议
	
//包间均衡使能
#define BALANCE_BETWEEN_PACK_EN


//一个电池包上两个风机，第二个风机用的加热口，BCU给风机信号时，加热也给信号，才能第二个风机同时转。
//#define HEAT_AS_FAN	//

//定义霍尔等级600A
#define		BATT_CURR_100A	0
#define		BATT_CURR_200A	1
#define		BATT_CURR_300A	0
#define		BATT_CURR_400A	0
#define		BATT_CURR_600A	0

#define		BOARD_V02		0	//控制板版本号
#define		BOARD_V03		1	//

//#define OS_MODE

typedef enum {FALSE = 0, TRUE = !FALSE} bool;
typedef	unsigned char BOOL;

#ifndef NULL
#define NULL 0////((void *)0)
#endif

 
#endif
