//SST25VF020B--2Mbit=262144byte,寄存器个数=262144,寄存器地址范围0x000000--0x03FFFF,每个扇区0x1000bit->4096个字节,共64个扇区
//由于SST25VF020B擦除需要按照扇区擦除,也就是说最小擦除区域为0x1000bit->4096个字节->256条告警,
//因此做告警时使用两个以上扇区,做报警存储时,预留一个扇区做缓冲,当最后一个扇区存储满后才可删除第一个扇区的数据

#ifndef _DATA_SAVE_H
#define _DATA_SAVE_H

#ifdef  __cplusplus
extern  "C" {
#endif

//#include "config.h"	 
#include "Global.h"

enum
{
	RW_READ,
	RW_WRITE,
};
																																
#define	UN_VALID_DATA             0x0

#define TERM_PARA_SIZE	         sizeof(TERMINAL_PARA_T)  //
#define ALM_RECORD_SIZE		     sizeof(ALARM_RECORD_T)   //

//////////////////////////DEV_ADDR_0	数据
//aa1507start
#define PROG_CAP_OFFSET		0x00
#define PROG_CAP_SIZE		0x04

#define	EE_CAL				0x55AAA2A3//0xA5A5A5A5

//系统参数(0x000000-0x000FFF)
#define	TERM_PARA_OFFSET	(PROG_CAP_OFFSET + PROG_CAP_SIZE) 
#define	TERM_PARA_ALL_SIZE	TERM_PARA_SIZE   //

#define	ADDR_EE_ADJ			0x001000   	//校准参数(0x001000-0x001FFF)
#define ADDR_EE_DEV_INFO	0x002000   	//其他参数(0x002000-0x002FFF)
#define ADDR_EE_OTHER		0x003000   	//其他参数(0x003000-0x003FFF)
#define	EVENTS_PTR_ADDR		0x004000	//历史事件记录指针(0x003000-0x003FFF)	
#define	POWER_DATA			0x005000	//保存SOC信息、电量信息、充放电次数

/********************************************************************
*
* 一个扇区作为缓冲区,告警存储过程中,该扇区数据,无意义时,才能擦除
* 实际最大能存储的记录条数最大只有15个扇区的数量
*
*********************************************************************/

#define	TOTAL_EVENT_NUM	        	(256 * 16)	//历史记录总存储数量
#define	MAX_EVENT_NUM	        	(256 * 15)	//历史记录最大限制数量-限制数量不应高于此值

#define	EVENTS_EEPROM_ADDR_01	  	0x010000	//历史告警
#define	EVENTS_EEPROM_ADDR_02	  	0x011000	//历史告警
#define	EVENTS_EEPROM_ADDR_03	  	0x012000	//历史告警
#define	EVENTS_EEPROM_ADDR_04	  	0x013000	//历史告警
#define	EVENTS_EEPROM_ADDR_05	  	0x014000	//历史告警
#define	EVENTS_EEPROM_ADDR_06	  	0x015000	//历史告警
#define	EVENTS_EEPROM_ADDR_07	  	0x016000	//历史告警
#define	EVENTS_EEPROM_ADDR_08	  	0x017000	//历史告警
#define	EVENTS_EEPROM_ADDR_09	  	0x018000	//历史告警
#define	EVENTS_EEPROM_ADDR_10	  	0x019000	//历史告警
#define	EVENTS_EEPROM_ADDR_11	  	0x01A000	//历史告警
#define	EVENTS_EEPROM_ADDR_12	  	0x01B000	//历史告警
#define	EVENTS_EEPROM_ADDR_13	  	0x01C000	//历史告警
#define	EVENTS_EEPROM_ADDR_14	  	0x01D000	//历史告警
#define	EVENTS_EEPROM_ADDR_15	  	0x01E000	//历史告警
#define	EVENTS_EEPROM_ADDR_16	  	0x01F000	//历史告警-缓冲

#define	SECTOR_DIFF_NUM				0x1000	//扇区偏移量

/********************************************************************
*
* 电量信息地址定义明示
*
*********************************************************************/
#define	PR_SOC				0x005000	//SOC(2个字节-u16)
#define	PR_SOH				0x005002	//SOH(2个字节-u16)
#define	PR_CHG_CNT			0x005004	//总充电次数(2个字节-u16)
#define	PR_DIS_CNT			0x005006	//总放电次数(2个字节-u16)
#define	PR_CHG_POWER		0x005008	//总充电电量(4个字节-u32)
#define	PR_DIS_POWER		0x00500C	//总放电电量(4个字节-u32)
#define	PR_VERIFY			0x005010	//校验

//////////////////////////DEV_ADDR_1	数据
#define	PARAM_VALID_FLAG_OFFSET    0x00
#define	PARAM_VALID_FLAG_SIZE      0x04
#define	PARAM_VALID_FLAG           0xA5A5A5A8  // 该值不可以修改0xA5A5A5A8 60KW

//////////////////////////END

typedef struct{	
	signed int Min;
	signed int Max;
	signed int Default;
}PARARANGE;

//访问控制参数
extern u8 AccessTermPara(u8 rw, void * para, void *data, u16 len);


//清告警记录
extern void ClrAlmRecord(void);

	
extern void InitData(void);

extern u32 CalConfigParaSum(u8 *data);
void InitFactSet(void);

//===============================================================//
//参数
#define	PARAM_YEAR				0
#define	PARAM_MON				1
#define	PARAM_DAY				2
#define	PARAM_HOUR				3
#define	PARAM_MIN				4
#define	PARAM_SEC				5

#define	PARAM_LANG				6   //语言 （中、英）
#define	PARAM_SYS_ID			7
#define PARAM_RS485_RATE 		8    //波特率设置
#define PARAM_CAN_RATE 			9    //CAN波特率设置

#define PARAM_GROUP_NUM 		10
#define	PARAM_WORK_MODE			11
#define	PARAM_BMS_NUM			12

#define	PARAM_IN1				13
#define	PARAM_IN1S	  			14
#define	PARAM_IN2				15
#define	PARAM_IN2S	  			16

#define	PARAM_OUT1				17
#define	PARAM_OUT1S				18
#define	PARAM_OUT2				19
#define	PARAM_OUT2S				20

#define	PARAM_BATT_OV_F			21//battery over voltage, Forbid Charge
#define	PARAM_BATT_OV_A			22//battery over voltage, alarm
#define	PARAM_BATT_OV_P			23//battery over voltage, protect
#define	PARAM_BATT_OV_H			24//battery over voltage,

#define	PARAM_BATT_UV_F			25//battery uvder voltage, Forbid Charge	
#define	PARAM_BATT_UV_A			26//battery uvder voltage, alarm	
#define	PARAM_BATT_UV_P			27//battery uvder voltage, protect	
#define	PARAM_BATT_UV_H			28//battery uvder voltage,	
	
#define	PARAM_CELL_OV_F			29//cell over voltage, Forbid Charge
#define	PARAM_CELL_OV_A			30//cell over voltage, alarm
#define	PARAM_CELL_OV_P			31//cell over voltage, protect
#define	PARAM_CELL_OV_H			32//cell over voltage, 

#define	PARAM_CELL_UV_F			33//cell uvder voltage, Forbid Charge	
#define	PARAM_CELL_UV_A			34//cell uvder voltage, alarm	
#define	PARAM_CELL_UV_P			35//cell uvder voltage, protect	
#define	PARAM_CELL_UV_H			36//cell uvder voltage, 

#define	PARAM_BAL_CHG_EN	    37//balance charge enable
#define	PARAM_BAL_DISCHG_EN	    38//balance discharge enable

#define	PARAM_CELL_UNBAL	    39//cell unbalance voltage.
#define	PARAM_CELL_UNBAL_A	    40//cell unbalance alarm
#define	PARAM_CELL_UNBAL_P	    41//cell unbalance protect

#define	PARAM_MODULE_UNBAL	    42//module unbalance voltage.
#define	PARAM_MODULE_UNBAL_A	43//module unbalance alarm
#define	PARAM_MODULE_UNBAL_P	44//module unbalance protect

#define	PARAM_POS_NEG_UNBAL	    45//Pos and Neg unbalance voltage.
#define	PARAM_POS_NEG_UNBAL_A	46//Pos and Neg unbalance alarm
#define	PARAM_POS_NEG_UNBAL_P	47//Pos and Neg unbalance protect

#define PARAM_FLOAT_VOLT		48//浮充电压
#define PARAM_EQUAL_VOLT		49//均充电压

#define PARAM_CURR_LIMIT_C 		50	
#define PARAM_OVER_CURR_C 		51//充电过流预警
#define PARAM_OVER_CURR_P1_C 	52//充电过流保护1级
#define PARAM_OVER_CURR_P2_C 	53//充电过流保护2级
#define PARAM_OVER_CURR_P3_C 	54//充电过流保护3级

#define PARAM_CURR_LIMIT_DC		55//
#define PARAM_OVER_CURR_DC 		56//放电过流预警
#define PARAM_OVER_CURR_P1_DC   57//放电过流保护1级
#define PARAM_OVER_CURR_P2_DC 	58//放电过流保护2级
#define PARAM_OVER_CURR_P3_DC 	59//放电过流保护2级

#define PARAM_OVER_TEMP_START_FUN_C	60//充电过温启动风机
#define PARAM_OVER_TEMP_F_C		61//充电过温禁止充电
#define PARAM_OVER_TEMP_C		62//充电过温 报警
#define PARAM_OVER_TEMP_P_C		63//充电过温 保护

#define PARAM_UNDER_TEMP_START_HEAD_C 64//充电低温启动加热
#define PARAM_UNDER_TEMP_F_C	65//
#define PARAM_UNDER_TEMP_C		66//
#define PARAM_UNDER_TEMP_P_C	67//

#define PARAM_OVER_TEMP_START_FUN_DC	68//放电过温启动风机
#define PARAM_OVER_TEMP_F_DC	69//
#define PARAM_OVER_TEMP_DC		70//
#define PARAM_OVER_TEMP_P_DC	71//

#define PARAM_UNDER_TEMP_START_HEAD_DC 72//放电低温启动加热
#define PARAM_UNDER_TEMP_F_DC	73//
#define PARAM_UNDER_TEMP_DC		74//
#define PARAM_UNDER_TEMP_P_DC	75//

#define PARAM_TEMP_UNBAL_A		76//
#define PARAM_TEMP_UNBAL_P		77//
#define PARAM_TEMP_DIFFER_VALUE	78//

#define PARAM_SOC_TOO_HIGH		79//
#define PARAM_SOC_TOO_LOW		80//

#define PARAM_INSULATION_A		81//绝缘监测异常告警
#define PARAM_INSULATION_p		82//绝缘监测异常保护

#define PARAM_BAT_AH			83//
#define PARAM_BAT_KWH			84//

#define PARAM_PACK_CELL_NUM		85//
#define PARAM_PACK_NUM			86//

#define PARAM_SYS_CONFIG_MODE	87//系统配置模式
#define PARAM_HALL_RANGE		88//电流霍尔量程
#define PARAM_RELAY_POINT_EN	89//接触器触点使能
#define PARAM_BREAKER_POINT_EN	90//断路器触点使能
#define PARAM_FAN_MAN_CTRL		91//风机手动控制
#define PARAM_HEAT_MAN_CTRL		92//加热手动使能
#define PARAM_CAN_PROTOCOL		93//CAN协议选择

#define PARAM_REMOTE_CTRL		94//远程控制，bit0,1-关机，0-无效;//0x458-1112
#define PARAM_FACTORY_RESET	    95//恢复出厂设置
#define PARAM_RESET_CTRL		96//复位
#define PARAM_TEST_OUTIO		97//用于测试输出IO//0x45B-1115,测试IO用
#define PARAM_CENTER_LINE		98//中线
#define PARAM_FUSE_TEMP_H_ALM	99//保险温度高报警
#define PARAM_PARITY		    100//校验位
#define PARAM_STOP_BITS			101//停止位

#define PARAM_CAN_HALL_EN		102//CAN霍尔使能
#define PARAM_INS_MON_EN		103//绝缘监测使能

#define PARAM_TURN_ON_OUTPUT	104//闭合电池输出
#define PARAM_TURN_OFF_OUTPUT	105//断开电池输出

#define PARAM_EPO_STATUS		106//
#define PARAM_PCS_CONSUME_POWER	    107//
#define PARAM_PACK_VOLT_DIFF_CHECK	    108//

#define PARAM_CLR_ALM	    	109//

#define PARAM_POW_CONN_TEMP_A	    110//
#define PARAM_POW_CONN_TEMP_F	    111//
#define PARAM_POW_CONN_TEMP_P	    112//

#define PARAM_H2_CONCENTYA_A		113
#define PARAM_H2_CONCENTYA_P		114
#define PARAM_H2_MONITOR_EN			115
#define PARAM_CURRENT_DEVICE		116 // 当前设备选择


#define PARAM_VERIFY			117// 

#define MAX_PARA_CNT       		(PARAM_VERIFY + 1)


//====================================================================
//AD 校准参数列表

#define PARA_ADJ_VOLT_POS			0 //+总电压校准参数
#define PARA_ADJ_VOLT_NEG			1 //-总电压校准参数
#define PARA_ADJ_CHG_CURR_POS		2 //+充电电流校准参数
#define PARA_ADJ_CHG_CURR_NEG		3 //-充电电流校准参数
#define PARA_ADJ_DISCHG_CURR_POS	4 //+放电电流校准参数
#define PARA_ADJ_DISCHG_CURR_NEG	5 //-放电电流校准参数
#define PARA_ADJ_CURR_ZERO_POS		6 //
#define PARA_ADJ_CURR_ZERO_NEG		7 //

#define PARA_ADJ_INSULATION_POS		8 //绝缘采样+校准
#define PARA_ADJ_INSULATION__NEG	9 //绝缘采样-校准

#define PARA_ADJ_TEMP1				10 //温度1校准参数
#define PARA_ADJ_TEMP2				11 //温度2校准参数

#define PARA_ADJ_SOC				12 //SOC校准
#define PARA_ADJ_SOH				13 //SOH校准

#define MAX_PARA_ADJ_CNT       		(PARA_ADJ_SOH + 1)

	
//====================================================================
//Alarm NO. for display 报警列表
//提示
#define   CAN_ALARM_OFFSET			  64

#define	  BAT_CELL_VOLT_OK   				0		//单体电压恢复正常
#define	  BAT_CELL_UNDER_VOLT_P1_OK   		1      	//单体欠压保护恢复
#define	  BAT_CELL_OVER_VOLT_P_OK   		2      	//单体过压保护恢复

#define   CHARGE_START              		3       //充电开始
#define   CHARGE_STOP		          		4       //充电停止
#define   CHARGE_OVER_TEMP_P_OK				5		//充电过温保护恢复
#define   CHARGE_UNDER_TEMP_P_OK		  	6       //充电低温保护恢复
#define   DISCHARGE_OVER_TEMP_P_OK			7       //放电过温保护恢复
#define   DISCHARGE_UNDER_TEMP_P_OK			8       //放电低温保护恢复

#define   DISCHARGE_CURR_OK		        	9       //放电电流恢复正常
#define   DISCHARGE_OVER_CURR_P1_OK			10      //放电过流保护1级恢复
#define   DISCHARGE_OVER_CURR_P2_OK			11      //放电过流保护2级恢复

#define   CHARGE_CURR_OK		          	12      //充电电流恢复正常
#define   CHARGE_OVER_CURR_P1_OK		  	13      //充电过流保护1级恢复
#define   CHARGE_OVER_CURR_P2_OK		  	14      //充电过流保护2级恢复
#define   CHARGE_OVER_CURR_P3_OK		  	15      //充电过流保护3级恢复

#define   BAT_VOLT_OK		              	16      //电池电压恢复正常
#define   BAT_OVER_VOLT_P_OK		      	17      //电池过压保护恢复

#define   SYS_START							18      //系统启动
#define   SYS_STOP							19      //系统停止
#define   SD_CARD_STA		     		  	20      //SD卡状态

#define   DISCHG_START              		21      //放电开始
#define   DISCHG_STOP		          		22      //放电停止

#define   BAT_SOC_OK            		  	23      //SOC恢复正常
#define   BMU_COMM_OK            		  	24      //#xxBSU通信恢复正常
#define   BREAKER_ON            		  	25      //#XX断路器闭合
#define   BAT_SOC_TOO_LOW					26      //S0C过低

//告警
#define   BAT_CELL_OVER_VOLT          27      //单体过压
#define   BAT_CELL_UNDER_VOLT         28      //单体欠压
#define   CHARGE_OVER_TEMP            29      //充电过温预警
#define   CHARGE_UNDER_TEMP           30      //充电低温预警

#define   DISCHARGE_OVER_TEMP         31      //放电过温预警
#define   DISCHARGE_UNDER_TEMP        32      //放电低温预警

#define   DISCHARGE_OVER_CURR         33      //放电过流预警
#define   CHARGE_OVER_CURR            34      //充电过流预警
#define   BAT_OVER_VOLT               35      //总过压预警
#define   BAT_UNDER_VOLT              36      //总欠压预警
#define   BREAKER_OFF				  37      //#XX断路器断开
#define   BALANCE_CHG_FAIL			  38      //均衡充电失败

#define   POS_PACK_VOLT_UNBALANCE     39      //正组电池包电压不均衡
#define   NEG_PACK_VOLT_UNBALANCE     40      //负组电池包电压不均衡



//故障
#define   BSU_COMM_FAIL               41      //#xxBSU通信中断
#define   BAT_CELL_OVER_VOLT_P        42      //单体过压保护
#define   BAT_CELL_UNDER_VOLT_P1      43      //单体欠压保护1级
#define   CELL_NUM_SET_ERR            44      //电芯数设置错误

#define   CHARGE_OVER_TEMP_P          45      //充电过温保护
#define   CHARGE_UNDER_TEMP_P         46      //充电低温保护

#define   DISCHARGE_OVER_TEMP_P       47      //放电过温保护
#define   DISCHARGE_UNDER_TEMP_P      48      //放电低温保护

#define   DISCHARGE_OVER_CURR_P1      49      //放电过流保护1级
#define   DISCHARGE_OVER_CURR_P2      50      //放电过流保护2级
#define   CHARGE_OVER_CURR_P1         51      //充电过流保护1级
#define   CHARGE_OVER_CURR_P2         52      //充电过流保护2级
#define   CHARGE_OVER_CURR_P3         53      //充电过流保护3级

#define   BAT_OVER_VOLT_P             54      //总过压保护
#define   BAT_UNDER_VOLT_P            55      //总欠压保护

#define   CHARGE_CONTACTOR_FAULT      56      //#XX充电直流接触器故障
#define   DISCHARGE_CONTACTOR_FAULT   57      //#XX放电直流接触器故障 
#define   EPO_OFF   				  58      //EPO关机
#define   FIRE_PROTECTION			  59      //消防保护
#define   PARALLEL_COMM_ERR		  	  60      //并机通信异常
#define   PARALLEL_ADDR_CONFLICT      61      //并机地址冲突   
#define   INSULATION                  62      //绝缘检测  //预留
#define   H2_PROTECTION               63      //氢气检测  
#define   PACK_FAN_FAULT			  64      //电池包风机故障
#define   PACK_FUSE_TEMP_H		  	  65      //电池包保险温度报警阈值
#define   CAN_HALL_COMM_ERR		  	  66      //Can霍尔通信异常
#define   CAN_HALL_DATA_INVALID		  67      //Can霍尔数据失效
#define   INS_COMM_ERR		  		  68      // 绝缘监测仪通信中断
#define   INS_DATA_INVALID		  	  69      //绝缘监测仪数据失效
#define   INS_PCT		  	          70      //电池绝缘故障
#define   TAMP_SAMP_FAULT		  	  71      //温度采样故障
#define   SOC_CALIBRATED	  	  	  72      //soc已校准 //提示
#define   SOC_NEED_CALIBRATION	  	  73      //soc需校准 //提示
#define   REQUEST_SHUTDOWN			  74    //上报关机
#define   POW_CONN_TEMP_OVER_ALM	  75    //极柱过温告警
#define   POW_CONN_TEMP_OVER_F		  76    //极柱过温禁充禁放
#define   POW_CONN_TEMP_OVER_P		  77    //极柱过温保护
#define   H2_DEV_COMM_FAULT		 	  78    //氢气传感器通信中断
#define   H2_ALARM					  79    //氢气浓度告警


#define   ALM_ARY_LENGTH			  80
/********************************************************

		报警优先级设定方式：
			1、报警优先级越大，其数值显示越高，范围1~255。
			2、优先级分为三段：
			//	a、提示信息：1~70		no beep
			//	b、普通报警：71~140		beep_4_4
			//	c、关键报警：141~255	beep_coontinue
********************************************************/

#define		NONE_ALARM		0
#define		SYS_HINT		1
#define		WEAK_ALARM		71
#define		KEY_ALARM		141
#define		All_ALARM_HINT	255

extern const u8 cbyaAlmStr[ALM_ARY_LENGTH];

extern const PARARANGE ParaMinMax[MAX_PARA_CNT];
extern const PARARANGE AdjMinMax[MAX_PARA_ADJ_CNT];
//BCD-BCD = BCD
extern void CalendarToHex8(struct tm CurrentTime, uint8_t outTime[]);


void InitFactSetPara(void);

void fnSaveSysPara(void);

void InitTerminalParaAdj(TERMINAL_PARA_T *TerminalPara);
void fnSaveAdjDat(void);

void fnDataSave(void);
void fnSavePowerData(void);
void fnReadPowerData(void);

u8 DATA_ParaValidDetect(TERMINAL_PARA_T *Para);//基本参数 有效性判断
u8 DATA_AdjValidDetect(TERMINAL_PARA_T *TerminalPara);//校准参数 有效性判断
	

#ifdef  __cplusplus
}
#endif
#endif
