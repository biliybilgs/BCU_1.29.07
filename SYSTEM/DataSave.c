
//#include <includes.h>
//#include    <stdio.h>
//#include    <stdlib.h>
#include    <string.h>
#include "main.h"  
#include "DataSave.h"	 
#include "..\spi_gpio.h"
#include "iic.h"
#include "rtc.h"
#include "Alarm.h"

const u8 DEFAULT_SERVER_IP[]={1,202,254,6};
const u16 DEFAULT_SERVER_IP_PORT=8211;
const u8 DEFAULT_GATEWAY[]={192,168,0,254};
const u8 DEFAULT_LOCAL_IP[]={192,168,0,253};
const u8 DEFAULT_NETMASK[]={255,255,255,0};
const u16 DEFAULT_LOCAL_IP_PORT=1000;
const u8 DEFAULT_CRGNO[]={0x01,0x02,0x01,0x51,0x02,0x6A,0x01,0x00};
const u8 DEFAULT_PHONE1[]={0x34,0x30,0x30,0x36,0x36,0x39,0x39,0x32,0x34,0x36};
const u8 DEFAULT_PHONE2[]={0x31,0x33,0x33,0x30,0x31,0x39,0x38,0x38,0x33,0x30,0x33};


u8 tmpParaData[TERM_PARA_SIZE];


const unsigned char cbyaAlmStr[ALM_ARY_LENGTH] = 
{
	//优先级设定
	1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 
	11,	12, 13, 14,	15, 16, 17, 18, 19, 142,
	21,	22, 23, 24, 25, 26, 27, 28, 29, 30,
	31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 

	41,144,43, 96, 97, 148,149,150,151,90, 
	91,92, 93, 94, 95, 96, 163,164,165,166,
	101,102,144,145,142,143,162,161,46,45,
    167,50	
};

const PARARANGE ParaMinMax[MAX_PARA_CNT] =
{
	//Min, Max, Default
	{0, 99, 17},  //year
	{1, 12, 11},  //month
	{1, 31, 21},  //day
	{0, 23, 12},  //hour
	{0, 59, 0},   //minute
	{0, 59, 0},   //second

	{0, 2, 0},	//PARAM_LANG
	{1, 254,1}, //PARAM_SYS_ID
	{0, 3, 1},	//BAUD_RATE;	//RS485通信波特率
	{100, 500, 125},	//canBaud;	//CAN通信波特率
	
	{1, 16,  1}, //PARALL_STA_ID//电池柜组数
	{0, 1, 0},   //PARAM_WORK_MODE
	{1, 16, 1},  //PARAM_BMS_NUM
	
	{0, 4, 0},  //PARAM_IN1
	{0, 1, 0},  //PARAM_IN1S
	{0, 4, 0},  //PARAM_IN2
	{0, 1, 0},  //PARAM_IN2S
	
	{0, 5, 5},  //PARAM_OUT1
	{0, 1, 0},  //PARAM_OUT1S
	{0, 5, 5},  //PARAM_OUT2
	{0, 1, 0},  //PARAM_OUT2S	

	{3300, 3650, 3530},  //battOV_F;//battery over voltage, Forbid Charge
	{3300, 3800, 3600},  //battOV_A;//battery over voltage, alarm
	{3300, 3650, 3550},  //battOV_P;//battery over voltage, protect
	{3300, 3800, 3700},  //battOV_H;//battery over voltage, 
	
	{2200, 3400, 2800},  //battUV_F;//battery uvder voltage, Forbid Disharge-默认值调整为2900
	{2200, 3300, 2900},  //battUV_A;//battery uvder voltage, alarm
	{2200, 3300, 2700},  //battUV_P;//battery uvder voltage, protect
	{2200, 3300, 2500},  //battUV_H;//battery uvder voltage, 
	
	{3300, 3650, 3580},  //cellOV_F;//cell over voltage, Forbid Charge
	{3300, 3650, 3500},  //cellOV_A;//cell over voltage, alarm
	{3300, 3650, 3600},  //cellOV_P;//cell over voltage, protect
	{3300, 3800, 3750},  //cellOV_H;//cell over voltage, 
	
	{2400, 3400, 2800},  //cellUV_F;//cell uvder voltage, Forbid Disharge
	{2400, 3300, 2850},  //cellUV_A;//cell uvder voltage, alarm
	{2400, 3300, 2500},  //cellUV_P;//cell uvder voltage, protect
	{2400, 3300, 2400},  //cellUV_H;//cell uvder voltage, 
	{0, 1, 1},  //balChgEn;	//balance charge enable
	{0, 1, 1},  //balDischgEn;//balance discharge enable
	
	{0, 5000,50},  /////{0, 500, 200},  //cellUnbal;	//cell unbalance voltage.
	{0, 500, 200},  //cellUnbal_A;	//cell unbalance alarm
	{0, 500, 200},  //cellUnbal_P;	//cell unbalance protect
	
	{1000, 5000,2000},  //moduleUnbal;	//module unbalance voltage.//mV
	{1000, 5000,2000},  //moduleUnbal_A;	//module unbalance alarm
	{1000, 5000,2000},  //moduleUnbal_P;	//module unbalance protect
	
	{0, 20000, 10000},  //PosNegUnbal;	//Pos and Neg unbalance voltage.
	{0, 20000, 10000},  //PosNegUnbal_A;	//Pos and Neg unbalance alarm
	{0, 20000, 10000},  //PosNegUnbal_P;	//Pos and Neg unbalance protect
		
	{3300, 3650, 3450},	 // PARAM_FLOAT_VOLT 
	{3300, 3650, 3580},	 // PARAM_EQUAL_VOLT 

	{0, 60, 10},   		// PARAM_CURR_LIMIT_C
	{0, 60, 11},     	// PARAM_OVER_CURR_C
	{0, 100, 12},		// PARAM_OVER_CURR_P1_C
	{0, 100, 15},  		// PARAM_OVER_CURR_P2_C
	{0, 100, 20},  		// PARAM_OVER_CURR_P3_C
						// 充放电默认1C
	{0, 100, 10},  		// PARAM_CURR_LIMIT_DC	
	{0, 100, 11},  		// PARAM_OVER_CURR_DC
	{0, 100, 12},  		// PARAM_OVER_CURR_P1_DC
	{0, 100, 15},  		// PARAM_OVER_CURR_P2_DC
	{0, 100, 18},  		// PARAM_OVER_CURR_P3_DC	
	
	{10, 65, 35},	//OVER_TEMP_START_FUN_C;//充电过温 风机
	{10, 65, 40},	//OVER_TEMP_F_C;		//充电过温 降额
	{10, 65, 45},	//OVER_TEMP_C;			//充电过温 报警
	{10, 65, 50},	//OVER_TEMP_P_C;		//充电过温 保护
	
	{-20, 30, 10},	//UNDER_TEMP_START_HEAD_C;	//充电低温 加热
	{-20, 30, 10},	//UNDER_TEMP_F_C;			//充电低温 降额
	{-20, 30, 5},	//UNDER_TEMP_C;				//充电低温 报警
	{-20, 30, 0},	//UNDER_TEMP_P_C;			//充电低温 保护
	
	{1,  35, 10},	//OVER_TEMP_START_FUN_DC;	//放电过温 风机//改 用于包间温度差报警
	{10, 65, 45},	//OVER_TEMP_F_DC;			//放电过温 降额
	{10, 65, 50},	//OVER_TEMP_DC;				//放电过温 报警
	{10, 65, 55},	//OVER_TEMP_P_DC;			//放电过温 保护
	
	{-20, 30, 0},	//UNDER_TEMP_START_HEAT_DC;	//放电低温 加热
	{-20, 30, -5},	//UNDER_TEMP_F_DC;			//放电低温 降额
	{-20, 30, -10},	//UNDER_TEMP_DC;			//放电低温 报警
	{-20, 30, -15},	//UNDER_TEMP_P_DC;			//放电低温 保护
	
	{0, 100, 100},	//TempUnbal_A;
	{0, 100, 100},	//TempUnbal_P;
	{0, 100, 50},	//TEMP_DIFFER_VALUE;
	
	{5, 95, 90},	//SOC_TooHigh;//
	{5, 50, 20},	//SOC_TOO_LOW;
	
	{0, 1, 0},	//insulation_A;//绝缘监测异常告警
	{0, 1, 0},	//insulation_P;//绝缘监测异常保护
	
	{0, 1000, 100},	//BAT_AH;
	{1, 5000, 768},	//0.1KWH BAT_KWH;
	
	{5, 16, 16},	//CellNum;//
	{1, 20, 15},	//packNum;//
	
	{0, 1, 0},	//sysConfigMode;	//系统配置模式
	{10, 800, 200},	//hallRange;		//电流霍尔量程
	{0, 0xFFFF, 0},	//relayPointEn;	//接触器触点使能
	{0, 1, 1},	//breakerPointEn;	//断路器触点使能
	{0, 1, 0},	//fanManCtl;		//风机手动控制
	{0, 1, 0},	//heatManCtl;		//加热手动使能
	{0, 10, 0},	//canProtocol;	//CAN协议选择

	{0, 0xFFFF, 0},	//RemoteOffCtrl	//远程控制，bit0,1-关机，0-无效;//0x458-1112
	{0, 0xFFFF, 0},	//FactoryReset  //恢复出厂
	{0, 0xFFFF, 0},	//ResetCtrl       //复位命令
	{0, 0xFFFF, 0},	//testIO;	//用于测试输出IO//0x45B-1115,测试IO用
	{0, 1, 0},      //CenterLine  //0：不带中线； 1：带中线
	{60, 150, 100}, //FuseTempHAlm //保险温度过高报警
	{0, 2, 0},      //RS485_Parity //校验位
	{0, 1, 0},      //RS485_Stop_Bits //停止位
	{0, 1, 0},      //CanHallEn //can霍尔使能
	{0, 1, 0},      //InsMonitorEn //绝缘监测使能
	{0, 0xFFFF, 0}, //TurnOnOutput;     //闭合电池输出
	{0, 0xFFFF, 0}, //TurnOffOutput;     //断开电池输出
	{0, 1, 0},      //EpoStatus //epo信号状态
	{0, 1, 0},      //PcsConsumePower //Pcs耗电
	{0, 1, 0},      //PackVoltDiffCheckEn //包间压差检测
	{0, 1, 0},
	{0,100,70},     //POW_CONN_TEMP_A
	{0,100,80},		//POW_CONN_TEMP_F，禁充禁放
	{0,100,90},		//POW_CONN_TEMP_P
	{60,1000,200},	//H2_Concentration_A
	{110,1000,500},	//H2_Concentration_P
	{0, 1, 0},		//氢气传感器使能，有的氢气传感器需要使能，没有就设置0 否则会报氢气传感器通信中断，添加新参数，在此处后面添加
	{0, 1, 0},      // 当前设备  0  ： GRES-I   1 : GRES-II
	{0, 0xFFFF, 0}, //Verify;		//校验

};

const PARARANGE AdjMinMax[MAX_PARA_ADJ_CNT] =
{
    {0, 200, 50},	//+总电压校准参数
    {0, 200, 50},	//-总电压校准参数
    {0, 200, 50},	//+充电电流校准参数
    {0, 200, 50},	//-充电电流校准参数
    {0, 200, 50},	//+放电电流校准参数
    {0, 200, 50},	//-放电电流校准参数
    {0, 200, 50},	//+电流零点校准
    {0, 200, 50},	//-电流零点校准
	
    {0, 200, 50},	//绝缘采样+校准
	{0, 200, 50},	//绝缘采样-校准
	
    {0, 200, 50},	//温度1校准参数
	{0, 200, 50},	//温度2校准参数
	
    {0, 100, 50},	//SOC校准
	{0, 100, 50},	//SOH校准
};

//访问终端参数
u8 AccessTermPara(u8 rw, void * para, void *data, u16 len)
{
	u16 offset=0;
	u16 Location;	

	offset = (u8*)data - (u8*)para;
////	Location = TERM_PARA_OFFSET + offset;
	if(para == (&g_Para.adj)) {
		Location = ADDR_EE_ADJ + offset;
	} else {
		Location = TERM_PARA_OFFSET + offset;
	}
	if(rw == RW_READ)
	{
#ifdef DATA_SAVE_DEVICE_SPI
		
		SST25_ReadFast(Location, (u8*)data, len);
		
		return TRUE;
#endif
#ifdef DATA_SAVE_DEVICE_IIC
		if(Eeprom_Read((u8*)data, DEV_ADDR_0, Location, len) != TRUE)
		{
			Eeprom_Read((u8*)data, DEV_ADDR_0, Location, len);
		}
		else
		{
			return TRUE;
		}
#endif

	}
	else if(rw == RW_WRITE)
	{
#ifdef DATA_SAVE_DEVICE_SPI
		if((Location >= TERM_PARA_OFFSET) && (Location < ADDR_EE_ADJ)) 
		{
			g_Data.Flags.SysParaChg = 1;
		} 
		else if((Location >= ADDR_EE_ADJ)&&(Location < ADDR_EE_DEV_INFO)) 
		{
			g_Data.Flags.AdjParaChg = 1;
		} 
		else if((Location >= ADDR_EE_DEV_INFO)&&(Location < ADDR_EE_OTHER)) 
		{
			g_Data.Flags.OtherParaChg = 1;
		}

		return TRUE;
#endif
#ifdef DATA_SAVE_DEVICE_IIC
		if(Eeprom_Write((u8*)data, DEV_ADDR_0, Location, len) == TRUE)
		{
			if(Eeprom_Read(tmpParaData, DEV_ADDR_0, Location, len) == TRUE)
		 	{
			   if(memcmp(tmpParaData, data, len) == 0)
			   {
			   		return TRUE;
			   }	
				 else
				 {
						return FALSE;
				 }
			}
		}	
#endif
	}
 	return FALSE;
}

//基本参数 有效性判断
//return: 0 正确；1 有非法参数
u8 DATA_ParaValidDetect(TERMINAL_PARA_T *Para)
{
//	struct tm time;
	u8 i=0, Flag=0;
	s16 * iptr;

	//运行参数
	iptr = &Para->basic.LANG;	
	for(i=0; i<(MAX_PARA_CNT-6-1); i++)//-1:是去掉最后一个Verify
	{
		if((*iptr > ParaMinMax[PARAM_LANG+i].Max)||(*iptr < ParaMinMax[PARAM_LANG+i].Min)) 
		{
			*iptr = ParaMinMax[PARAM_LANG+i].Default;
			g_Data.Sys.Test[1] = i;
			Flag = 1;
		}
		*iptr++;
	}
	return Flag;
}


//校准参数 有效性判断
//return: 0 正确；1 有非法参数
u8 DATA_AdjValidDetect(TERMINAL_PARA_T *TerminalPara)
{
	u8 i=0, Flag=0;
	u16 * uptr;

	//校准参数
	uptr = &TerminalPara->adj.VOLT_POS;	
	for(i=0; i<MAX_PARA_ADJ_CNT; i++)
	{
		if((*uptr > AdjMinMax[i].Max) || (*uptr < AdjMinMax[i].Min))
		{
			*uptr = AdjMinMax[i].Default;
			g_Data.Sys.Test[2] = i;
			Flag = 1;
		}
		*uptr++;
	}
	return Flag;
}

void InitTerminalPara(TERMINAL_PARA_T *TerminalPara)
{
	struct tm time;
	u8 i;
	s16 * iptr;

	TerminalPara->basic.StartupTimes = 0;
	TerminalPara->basic.SysRuntime = 0;
	time = Time_GetCalendarTime();
	CalendarToHex8(time, TerminalPara->basic.LastStartupTime);//最近一次启动时间
	
	//运行参数
	iptr = &TerminalPara->basic.LANG;	
	for(i=0; i<MAX_PARA_CNT-6; i++)
	{
		*iptr++ = ParaMinMax[PARAM_LANG+i].Default;
	}
}

//初始化校准参数
void InitTerminalParaAdj(TERMINAL_PARA_T *TerminalPara)
{
	u8 i;
	u16 * uptr;

	//校准参数
	uptr = &TerminalPara->adj.VOLT_POS;	
	for(i=0; i<MAX_PARA_ADJ_CNT; i++)
	{
		*uptr++ = AdjMinMax[i].Default;
	}
}

u32 CalConfigParaSum(u8 *data)
{
	u32 Sum = 0;
	u16 i;
	u8 *ptr;
	
	ptr = data;
	
	for(i=0; i<8; i++)
	{
		Sum += *ptr++;
	}
	return Sum;
}

//所有参数恢复出厂设置
void InitFactSet()
{
	// 终端参数
	//memset(&g_Para, UN_VALID_DATA, sizeof(g_Para));
	InitTerminalPara(&g_Para);		//初始化参数
	fnSaveSysPara();
	
	InitTerminalParaAdj(&g_Para);	//初始化校准参数
	fnSaveAdjDat();
}


//终端参数恢复出厂设置
void InitFactSetPara(void)
{
	// 终端参数
	//memset(&g_Para, UN_VALID_DATA, sizeof(g_Para));
	InitTerminalPara(&g_Para);		//初始化参数
	fnSaveSysPara();
}

//==========================================================================================================
// void InitData(void)
// 描述：数据存储初始化 
// 参数： data 待操作的数据对象
// 返回： 成功 TRUE 失败 FALSE
//===========================================================================================================
void InitData(void)
{	
	u8 i;
	struct tm tim;
	u32 tmp32;

	tmp32 = tmp32;////
	#ifdef DATA_SAVE_DEVICE_SPI
		InitSST25VF_GPIO();		//引脚初始化
	#endif
	#ifdef DATA_SAVE_DEVICE_IIC
		IIC_Init();
	#endif
	
	//系统数据
	memset(&g_Data, 0, sizeof(g_Data));
//	g_Data.Sys.PackMinVolt = 0xFF;
	g_Ctrl.BalPowEn 		= 0;//禁能均衡电源
	g_Ctrl.BalPowStartDly	= 0;//
	g_Data.Flags.BatTempSensorNum = BAT_TEMP_SENSOR_NUM;
	//读取系统设置参数
	for(i=0; i<5; i++)
	{
		if(AccessTermPara(RW_READ, &g_Para.basic, &g_Para.basic, sizeof(TERM_CONFIG_PARA_T)) == TRUE)
		{
			break;
		}
	}
	AccessTermPara(RW_READ, &g_Para.adj, &g_Para.adj, sizeof(TERM_ADJ_PARA));
	
	//数据有效性判断,如果检测到异常
	if(DATA_ParaValidDetect(&g_Para))
	{	
		//如果出现数据异常
		fnSaveSysPara();
	}
	if(DATA_AdjValidDetect(&g_Para))
	{
		//如果出现数据异常
		fnSaveAdjDat();
	}
	
	if(g_Para.basic.Valid != EE_CAL)
	{
		g_Para.basic.Valid = EE_CAL;
		
		InitFactSet();//恢复出厂设置
	}
	
	g_Para.basic.StartupTimes++;
	g_Para.basic.SysRuntime = 0;
	
	tim = Time_GetCalendarTime();
	CalendarToHex8(tim, g_Para.basic.LastStartupTime);//最近一次启动时间
	
	fnReadHistoryPara();	//读取历史告警参数指针
	
	fnReadPowerData();		//读取充放电次数、电量、SOC、SOH信息
}

void CalendarToHex8(struct tm CurrentTime,u8 outTime[])
{	
  	u8 len =0 ;
	outTime[len++]  = CurrentTime.tm_year & 0xff;
	outTime[len++]  = (CurrentTime.tm_year >>8)& 0xff;
	outTime[len++]  = CurrentTime.tm_mon;
	outTime[len++]  = CurrentTime.tm_mday;
	outTime[len++]  = CurrentTime.tm_hour;
	outTime[len++]  = CurrentTime.tm_min;
	outTime[len++]  = CurrentTime.tm_sec;
	outTime[len++]  = 0xff;
}


//系统参数保存
void fnSaveSysPara(void)
{
	uint8_t byI, *pbDes;
	uint16_t biSum=0;
	uint16_t byH=0,byL=0;

  	pbDes = (u8 *)&g_Para.basic;
	for(byI = 0; byI <((sizeof(TERM_CONFIG_PARA_T)>>1)-1);byI++)
	{
		byL = *pbDes++;
		byH = *pbDes++;
		
		biSum += (byH << 8) + byL;	
	}
	g_Para.basic.Verify = biSum;
	
	SST25_Erase_4K(TERM_PARA_OFFSET);	//先进行4K扇区擦除
		
	pbDes = (u8 *)&g_Para.basic;
	SST25_WriteAAI(TERM_PARA_OFFSET, (u8*)pbDes, sizeof(TERM_CONFIG_PARA_T));
}

//ADJ校准参数保存
void fnSaveAdjDat(void)
{
	u8 byI, *pbDes;
	u16 biSum=0;
	u16 byH,byL;

  	pbDes = (u8 *)&g_Para.adj;
	for(byI = 0; byI <((sizeof(TERM_ADJ_PARA) >> 1)-1);byI++)
	{
		byL = *pbDes++;
		byH = *pbDes++;
		
		biSum += (byH << 8) + byL;	
	}
	g_Para.adj.Verify = biSum;
	
	SST25_Erase_4K(ADDR_EE_ADJ);	//先进行4K扇区擦除
		
	pbDes = (u8 *)&g_Para.adj;
	SST25_WriteAAI(ADDR_EE_ADJ, (u8*)pbDes, sizeof(TERM_ADJ_PARA));
}

//电量信息保存
void fnSavePowerData(void)
{
	uint8_t byI, *pbDes;
	uint16_t biSum=0;
	uint16_t byH=0,byL=0;
	uint16_t tempBuf[14];

	tempBuf[0] = g_Data.Sys.SocPos;
	tempBuf[1] = g_Data.Sys.SohPos;
	tempBuf[2] = g_Data.Sys.ChgCntTotal;
	tempBuf[3] = g_Data.Sys.DisCntTotal;
	tempBuf[4] = g_Data.Sys.ChgPowerTotal & 0xFFFF;
	tempBuf[5] = g_Data.Sys.ChgPowerTotal >> 16;
	tempBuf[6] = g_Data.Sys.DisPowerTotal & 0xFFFF;
	tempBuf[7] = g_Data.Sys.DisPowerTotal >> 16;
	tempBuf[8] = RTC->CNTL;
	tempBuf[9] = RTC->CNTH;
	tempBuf[10] = g_Data.Sys.AdSocTime & 0xFFFF;
	tempBuf[11] = g_Data.Sys.AdSocTime >> 16;
	tempBuf[12] = g_Data.Flags.NeedAdSocFlg;
	
  	pbDes = (u8 *)&tempBuf;
	for(byI = 0; byI < 13;byI ++)	//13个数据,计算累加和
	{
		byL = *pbDes++;
		byH = *pbDes++;
		
		biSum += (byH << 8) + byL;	
	}
	
	tempBuf[13] = biSum;	//校验和
	
	SST25_Erase_4K(POWER_DATA);	//先进行4K扇区擦除
	
	pbDes = (u8 *)&tempBuf;
	SST25_WriteAAI(POWER_DATA, (u8*)pbDes, sizeof(tempBuf));
}

//电量信息读取
void fnReadPowerData(void)
{
	uint8_t byI, *pbDes;
	uint16_t biSum=0;
	uint16_t byH=0,byL=0;
	uint16_t tempBuf[14];
	u16 i;
	
	for(i=0; i<2; i++) 
	{
		SST25_ReadFast(POWER_DATA, (u8*)tempBuf, 14*2);	//14个数据,28个寄存器
		
		pbDes = (u8 *)&tempBuf;
		biSum = 0;
		for(byI = 0; byI < 13;byI ++)	//13个数据,计算累加和
		{
			byL = *pbDes++;
			byH = *pbDes++;
			
			biSum += (byH << 8) + byL;	
		}
		
		//数据校验
		if(biSum == tempBuf[13])
		{
			if(tempBuf[0] <= 100){
				g_Data.Flags.SocValid = 1;
			}
			//校验成功
			g_Data.Sys.SocPos = tempBuf[0];
			g_Data.Sys.SohPos = tempBuf[1];
			g_Data.Sys.ChgCntTotal = tempBuf[2];
			g_Data.Sys.DisCntTotal = tempBuf[3];
			g_Data.Sys.ChgPowerTotal = ((uint32_t)tempBuf[5] << 16) + tempBuf[4];
			g_Data.Sys.DisPowerTotal = ((uint32_t)tempBuf[7] << 16) + tempBuf[6];
			g_Data.Sys.ShutdownTime = ((uint32_t)tempBuf[9] << 16) + tempBuf[8];
			g_Data.Sys.AdSocTime = ((uint32_t)tempBuf[11] << 16) + tempBuf[10];
			g_Data.Flags.NeedAdSocFlg = tempBuf[12];

			break;
		}else
		{
			if(i == 0) {
				continue;//
			}
			
			if(tempBuf[0] <= 100)
			{
				g_Data.Flags.SocValid = 1;
				g_Data.Sys.SocPos = tempBuf[0];
			}else{
				g_Data.Flags.SocValid = 0;
			}
			//校验失败
			g_Data.Sys.SohPos = 100;
			g_Data.Sys.ChgCntTotal = 0;
			g_Data.Sys.DisCntTotal = 0;
			g_Data.Sys.ChgPowerTotal = 0;
			g_Data.Sys.DisPowerTotal = 0;
			g_Data.Sys.ShutdownTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
			g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
			g_Data.Flags.NeedAdSocFlg = 0;
			//校验成功
	//		g_Data.Sys.SocPos = tempBuf[0];
	//		g_Data.Sys.SohPos = tempBuf[1];
	//		g_Data.Sys.ChgCntTotal = tempBuf[2];
	//		g_Data.Sys.DisCntTotal = tempBuf[3];
	//		g_Data.Sys.ChgPowerTotal = ((uint32_t)tempBuf[5] << 16) + tempBuf[4];
	//		g_Data.Sys.DisPowerTotal = 999;////((uint32_t)tempBuf[7] << 16) + tempBuf[6];
		}
	}
}


void fnDataSave(void)
{
	if(g_Data.Flags.AdjParaChg)
	{
		g_Data.Flags.AdjParaChg = 0;
		fnSaveAdjDat();
	}
	
	if(g_Data.Flags.SysParaChg)
	{
		g_Data.Flags.SysParaChg = 0;
		fnSaveSysPara();
	}
	
	if(g_Data.Flags.EnergyDataChg)
	{
		g_Data.Flags.EnergyDataChg = 0;
		fnSavePowerData();
	}	
}
