/**********************************************************************************************************
*  文件名： TaskTouch.c
*  描述：   触摸屏（充电机监控程序）处理任务
**********************************************************************************************************/

////#include <includes.h>	 
#include "Touch.h"
#include "CommonDefine.h"
#include "timer.h"
#include "uart.h"
#include "rtc.h"
#include "main.h"
////#include "DataSave.h"
#include "gpio.h" 
#include "Global.h"
////#include "upProtocol.h"
#include "Parallel.h"
#include <stdlib.h>
#include <string.h>
#include "Alarm.h"
#include "Third.h"
#include "BmsCtrl.h"
#include "modbus.h"
//#include <math.h>
u16 testcnt = 0;

RTIME	EditTime;

TOUCH_CTX    	g_TouchCtx;
TOUCH_RX_QUEUE 	g_TouchRxQueue;
TOUCH_TX_QUEUE	g_TouchTxQueue;

u16 BsuId=0,StatuId=0,SampleId=0;
u8 TmpDat[20];
u8 CodeNo[10];
u8 DisBuf[60];
//char* ptr = (char*)DisBuf;
u16 giDisBuf[30];
extern u8 s_PcsConsumption;

 u8 CtrlSoftVer[12] =
{
		"V1.29.07    "	
};

const u8* InputDataHint_E[4] = 
{
	"                                ",
	"  Data is invalid, input again  ",
	"         Setup Success          ",
    " Password is error, input again ",    
};

const u8* InputDataHint_C[4] = 
{
	"                                ",
	"      数据无效，请重新输入      ",
	"            设置成功            ",
    "      密码错误，请重新输入      ",    
};

u16 UnicodeInputDataHint_R[4][32] = 
{
	{0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
	 0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,
	 0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000,0x0000},//-
	{0x1D04,0x3504,0x3204,0x3504,0x4004,0x3D04,0x4B04,0x3504,0x2000,0x3404,
	 0x3004,0x3D04,0x3D04,0x4B04,0x3504,0x2C00,0x2000,0x3F04,0x3E04,0x3204,
	 0x4204,0x3E04,0x4004,0x3804,0x4204,0x3504,0x2000,0x3204,0x3204,0x3E04,0x3404},//数据无效，请重新输入-Неверные данные, повторите ввод
	{0x1D04,0x3004,0x4104,0x4204,0x4004,0x3E04,0x3904,0x3A04,0x3004,0x2000,
	 0x3204,0x4B04,0x3F04,0x3E04,0x3B04,0x3D04,0x3504,0x3D04,0x3004},		//设置成功-Настройка выполнена
	{0x3E04,0x4804,0x3804,0x3104,0x3A04,0x3004,0x2000,0x3F04,0x3004,0x4004,
	 0x3E04,0x3B04,0x4F04,0x2C00,0x2000,0x3F04,0x3E04,0x3204,0x4204,0x3E04,
	 0x4004,0x3804,0x4204,0x3504,0x2000,0x3204,0x3204,0x3E04,0x3404}		//密码错误，请重新输入-ошибка пароля, повторите ввод
};


u16 UnicodeSysStaTab[8][8] = 
{
	{0x0441,0x0442,0x043E,0x044F,0x0442,0x044C,0x0020,0x0020},		//静置-стоять
	{0x0441,0x0442,0x043E,0x044F,0x0442,0x044C,0x0020,0x0020},		//静置-стоять	
	{0x0437,0x0430,0x0440,0x044F,0x0434,0x0020,0x0020,0x0020},		//充电-заряд
	{0x0440,0x0430,0x0437,0x0440,0x044F,0x0434,0x0020,0x0020},		//放电-разряд
	{0x0434,0x0430,0x043C,0x043E,0x043A,0x0020,0x0020,0x0020},		//锁定-замок
	{0x0436,0x0434,0x0020,0x0437,0x0430,0x0440,0x0020,0x0020},		//充电等待-жд зар
	{0x0436,0x0434,0x0020,0x0440,0x0430,0x0437,0x0020,0x0020},		//放电等待-жд раз
	{0x043D,0x0430,0x0447,0x0430,0x043B,0x043E,0x0020,0x0020}		  //启动-начало
};

const u8* SysSta[3][10] = 
{	
	{	//英文
		"          ",
		"Standalone",
	    "Charge    ",
	    "Discharge ", 
	    "Lock      ",
		"Wait Chg  ",
		"Wait Dis  ",
		"Checking  ",		
	},
	{	//俄文
		"          ",
		"          ",
		"          ",
		"          ",
		"          ",
		"          ",
		"          ",
		"          ",	
	},
	{	//中文
		"          ",		
		" 静置     ",
	    " 充电     ",  	    
	    " 放电     ", 
		" 锁定     ",
		" 充电等待 ",
		" 放电等待 ",
		"开机自检中",
		" 调试     "
 	}, 
};

u16 UnicodeWorkStaTab[3][6] = 
{
	{0,0,0,0,0,0},		//待优化
	{0x0441,0x0442,0x0430,0x0440,0x0442,0x0020},		//启动-старт
	{0x0441,0x0442,0x043E,0x043F,0x0020,0x0020}			//停止-стоп
};

const u8* WorkSta[3][3] = 
{	
	{
		"      ",
		"Start ",
		"Stop  ",
	},
	{	//俄文
		"      ",
		"      ",
		"      ",
	},
	{
		"      ",
		" 开机 ",
		" 关机 ",
 	}, 
};

u16 UnicodeFaultStaTab[4][6] = 
{
	{0,0,0,0,0,0},		//待优化
	{0x043D,0x043E,0x0440,0x043C,0x0430,0x043B},		//正常-нормал
	{0x0442,0x0440,0x0435,0x0432,0x043E,0x0433},		//告警-тревог
	{0x043E,0x0448,0x0438,0x0431,0x043A,0x0430}			//故障-ошибка
};

const u8* FaultSta[3][4] = 
{	
	{
		"      ",
		"Normal",
		"Alarm ",
		"Fault ",
	},
	{	//俄文
		"      ",
		"      ",
		"      ",
		"      ",
	},
	{
		"      ",
		" 正常 ",
		" 告警 ",
		" 故障 ",
 	}, 
};

//Unicode的标号
u16 UnicodeNumberTab[20][4] = 
{
	{0x0028,0x0030,0x0030,0x0029},		//(00)
	{0x0028,0x0030,0x0031,0x0029},		//(01)
	{0x0028,0x0030,0x0032,0x0029},		//(02)
	{0x0028,0x0030,0x0033,0x0029},		//(03)
	{0x0028,0x0030,0x0034,0x0029},		//(04)
	{0x0028,0x0030,0x0035,0x0029},		//(05)
	{0x0028,0x0030,0x0036,0x0029},		//(06)
	{0x0028,0x0030,0x0037,0x0029},		//(07)
	{0x0028,0x0030,0x0038,0x0029},		//(08)
	{0x0028,0x0030,0x0039,0x0029},		//(09)
	{0x0028,0x0031,0x0030,0x0029},		//(10)
	{0x0028,0x0031,0x0031,0x0029},		//(11)
	{0x0028,0x0031,0x0032,0x0029},		//(12)
	{0x0028,0x0031,0x0033,0x0029},		//(13)
	{0x0028,0x0031,0x0034,0x0029},		//(14)
	{0x0028,0x0031,0x0035,0x0029},		//(15)
	{0x0028,0x0031,0x0036,0x0029},		//(16)
	{0x0028,0x0031,0x0037,0x0029},		//(17)
	{0x0028,0x0031,0x0038,0x0029},		//(18)
	{0x0028,0x0031,0x0039,0x0029},		//(19)
};

//序号字符
const u8* AlmStr_Order[PAGE_ALM_SHOW_MAX] =
{
	"001 ",   
	"002 ",
    "003 ",
    "004 ",
    "005 ",
    "006 ",
    "007 ",
    "008 ",
};

//序号LAB量
const unsigned int CurAlmLab_Order[PAGE_ALM_SHOW_MAX] =
{
	0x1300,
	0x1320,
	0x1340,
	0x1360,
	0x1380,
	0x13A0,
	0x13C0,
	0x13E0,
};

const u16 CurAlmLab_Order1[PAGE_ALM_SHOW_MAX] =
{
	0x130C,
	0x132C,
	0x134C,
	0x136C,
	0x138C,
	0x13AC,
	0x13CC,
	0x13EC,
};


//历史告警向量地址
//序号LAB量
const unsigned int HisAlmLab_Order[PAGE_ALM_SHOW_MAX] =
{
	0x1400,
	0x1420,
	0x1440,
	0x1460,
	0x1480,
	0x14A0,
	0x14C0,
	0x14E0,
};

const u16 HisAlmLab_Order1[PAGE_ALM_SHOW_MAX] =
{
	0x140C,
	0x142C,
	0x144C,
	0x146C,
	0x148C,
	0x14AC,
	0x14CC,
	0x14EC,
};

u16 UnicodeTabAlarm[ALM_ARY_LENGTH][20]=
{
	{0x0055,0x044D,0x043B,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体电压恢复正常		Uэл - норма
	{0x0055,0x044D,0x043B,0x002D,0x043D,0x0438,0x0437,0x043A,0x043E,0x0020,0x0443,0x0440,0x0020,0x004C,0x0031,0x002D,0x006F,0x006B,0x0020,0x0020},	//单体欠压1级恢复		Uэл - низко ур L1 - ОК
	{0x0055,0x044D,0x043B,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020},	//单体过压保护恢复		Uэл - высок ур P - ОК
		
	{0x041D,0x0430,0x0447,0x0430,0x0442,0x044C,0x0020,0x0437,0x0430,0x0440,0x044F,0x0434,0x043A,0x0443,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电开始				Начать зарядку      //带编号
	{0x0421,0x0442,0x043E,0x043F,0x0020,0x0437,0x0430,0x0440,0x044F,0x0434,0x043A,0x0443,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电停止				Cтоп зарядку  //带编号
	
//	{0x0054,0x0437,0x0430,0x0440,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电温度恢复正常		Tзар - норма
//	{0x0054,0x0440,0x0430,0x0437,0x0440,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//放电温度恢复正常		Tразр - норма
	{0x0054,0x0437,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电过温保护恢复		Tзар -высок - ОК
	{0x0054,0x0437,0x0430,0x0440,0x002D,0x043D,0x0438,0x0437,0x043A,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电低温保护恢复		Tзар -низк - ОК
	{0x0054,0x0440,0x0430,0x0437,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//放电过温保护恢复		Tразр - высок - ОК
	{0x0054,0x0440,0x0430,0x0437,0x0440,0x002D,0x043D,0x0438,0x0437,0x043A,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//放电低温保护恢复		Tразр - низк - ОК
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//放电电流恢复正常		Iраз - норма
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0031,0x002D,0x006F,0x006B,0x0020},	//放电过流保护1级恢复		Iраз - высок ур P1 - ОК
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0032,0x002D,0x006F,0x006B,0x0020},	//放电过流保护2级恢复		Iраз - высок ур P2 - ОК
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电电流恢复正常		Iзар - норма
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0031,0x002D,0x006F,0x006B,0x0020},	//充电过流保护1级恢复		Iзар - высок ур P1 - ОК
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0032,0x002D,0x006F,0x006B,0x0020},	//充电过流保护2级恢复		Iзар - высок ур P2 - ОК
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0033,0x002D,0x006F,0x006B,0x0020},	//充电过流保护3级恢复		Iзар - высок ур P3 - ОК
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x043D,0x043E,0x0440,0x043C,0x0430,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电电压恢复正常		Uзар - норма
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x002D,0x006F,0x006B,0x0020,0x0020},	//充电过压保护恢复		Uзар - высок ур P - ОК
	{0x0421,0x0442,0x0430,0x0440,0x0442,0x0020,0x0441,0x0438,0x0441,0x0442,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//系统启动		Старт сист    //带编号
	{0x0421,0x0442,0x043E,0x043F,0x0020,0x0441,0x0438,0x0441,0x0442,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//系统停止		Cтоп сист     //带编号
	{0x0441,0x043E,0x0441,0x0442,0x043E,0x044F,0x043D,0x0438,0x0435,0x0020,0x043A,0x0430,0x0440,0x0442,0x044B,0x0020,0x0020,0x0020,0x0020,0x0020},	//SD卡状态		 состояние карты//带编号//单体电压均衡		Выравн Uэл
	{0x041D,0x0430,0x0447,0x0430,0x0442,0x044C,0x0020,0x0440,0x0430,0x0437,0x0440,0x044F,0x0434,0x043A,0x0443,0x0020,0x0020,0x0020,0x0020,0x0020},	//开始放电       Начать разрядку   //带编号
	{0x0421,0x0442,0x043E,0x043F,0x0020,0x0440,0x0430,0x0437,0x0440,0x044F,0x0434,0x043A,0x0443,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//停止放电       Cтоп разрядку     //带编号
//	{0x0055,0x002B,0x0441,0x0438,0x0441,0x002D,0x0431,0x0430,0x043B,0x0430,0x043D,0x0441,0x0438,0x0440,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//正组电池包电压均衡		U+сис - балансир
//	{0x0055,0x002D,0x0441,0x0438,0x0441,0x002D,0x0431,0x0430,0x043B,0x0430,0x043D,0x0441,0x0438,0x0440,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//负组电池包电压均衡		U-сис - балансир
	{0x0417,0x0410,0x0420,0x0020,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//SOC恢复正常		ЗАР ОК
	{0x0421,0x0432,0x044F,0x0437,0x044C,0x0020,0x0042,0x004D,0x0055,0x002D,0x006F,0x006B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//BMU通信正常		Связь BMU - ОК
	{0x0420,0x0443,0x0431,0x0438,0x043B,0x0020,0x0412,0x041A,0x043B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//断路器闭合		Рубил ВКЛ
	{0x0417,0x0410,0x0420,0x0020,0x043D,0x0438,0x0437,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//断路器断开		Рубил ОТКЛ
	{0x0055,0x044D,0x043B,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体过压		Uэл - высок		//带编号
	{0x0055,0x044D,0x043B,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体欠压		Uэл - низк		//带编号
	{0x0054,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//过温预警		T - высок  		//带编号
	{0x0054,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//低温预警		T - низк   		//带编号
	{0x0054,0x0440,0x0430,0x0437,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//温度升至放电预警值	Траз - высок //带编号
	{0x0054,0x0440,0x0430,0x0437,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//温度降至放电预警值	Траз - низк  //带编号
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//放电过流预警	Iраз - высок
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电过流预警	Iзар - высок
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电过压预警	Uзар - высок
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电欠压预警	Uзар - низк	
	{0x0420,0x0443,0x0431,0x0438,0x043B,0x0020,0x043E,0x0422,0x041A,0x043B,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//S0C过低	ЗАР низк
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0412,0x044B,0x0430,0x0430,0x0432,0x043D,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//均衡故障	Ошибка Выравн
//	{0x0055,0x044D,0x043B,0x002D,0x043D,0x0435,0x0431,0x0430,0x043B,0x0430,0x043D,0x0441,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体电压不均衡	Uэл - небаланс
	{0x0055,0x002B,0x0441,0x0438,0x0441,0x002D,0x043D,0x0435,0x0431,0x0430,0x043B,0x0430,0x043D,0x0441,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//正组电池包电压不均衡	U+сис - небаланс
	{0x0055,0x002D,0x0441,0x0438,0x0441,0x002D,0x043D,0x0435,0x0431,0x0430,0x043B,0x0430,0x043D,0x0441,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//负组电池包电压不均衡	U-сис - небаланс
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0441,0x0432,0x044F,0x0437,0x044C,0x0020,0x0042,0x004D,0x0055,0x0020,0x0020,0x0020,0x0020},	//BMU通信中断		Ошибка связи BMU
	{0x0055,0x044D,0x043B,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体过压保护		Uэл - высок ур P
	{0x0055,0x044D,0x043B,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0443,0x0440,0x0020,0x004C,0x0031,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体欠压1级		Uэл - низк ур L1
	{0x0055,0x044D,0x043B,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0443,0x0440,0x0020,0x004C,0x0032,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//单体欠压2级		Uэл - низк ур L2
	{0x0054,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//过温保护		T - высок ур P  //带编号
	{0x0054,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//低温保护		T - никз ур P   //带编号
	{0x0054,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//过温保护		T - высок ур P  //带编号
	{0x0054,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//低温保护		T - никз ур P   //带编号
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0031,0x0020,0x0020,0x0020,0x0020},	//放电过流保护1级		Iраз - высок ур P1
	{0x0049,0x0440,0x0430,0x044D,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0032,0x0020,0x0020,0x0020,0x0020},	//放电过流保护2级		Iраз - высок ур P2
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0031,0x0020,0x0020,0x0020,0x0020},	//充电过流保护1级		Iзар - высок ур P1
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0032,0x0020,0x0020,0x0020,0x0020},	//充电过流保护2级		Iзар - высок ур P2
	{0x0049,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0033,0x0020,0x0020,0x0020,0x0020},	//充电过流保护3级		Iзар - высок ур P3
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电过压保护		Uзар - высок ур P
	{0x0055,0x044D,0x0430,0x0440,0x002D,0x043D,0x0438,0x0437,0x043A,0x0020,0x0443,0x0440,0x0020,0x0050,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//充电欠压保护		Uзар - никз ур P
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x043A,0x043E,0x043D,0x0442,0x0430,0x043A,0x0442,0x0020,0x0437,0x0430,0x0440,0x0020,0x0020},	//充电DC接触器故障		Ошибка контакт зар
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x043A,0x043E,0x043D,0x0442,0x0430,0x043A,0x0442,0x0020,0x0440,0x0430,0x0437,0x0020,0x0020},	//放电DC接触器故障		Ошибка контакт раз
	{0x041E,0x0442,0x043A,0x043B,0x0020,0x042D,0x041F,0x041E,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//EPO关机		Откл ЭПО
	{0x041E,0x0433,0x043D,0x0435,0x0443,0x0448,0x0438,0x0442,0x0435,0x043B,0x044C,0x0020,0x0422,0x0440,0x0435,0x043E,0x0433,0x0430,0x0020,0x0020},	//灭火器警报 		Огнетушитель Tревога
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0441,0x0432,0x044F,0x0437,0x044C,0x0020,0x0042,0x0043,0x0055,0x0020,0x0020,0x0020,0x0020},	//BCU通信中断-并机		Ошибка связи BCU //带编号
	{0x041A,0x043E,0x043D,0x0444,0x043B,0x0438,0x043A,0x0442,0x0020,0x0430,0x0434,0x0440,0x0435,0x0441,0x043E,0x0432,0x0020,0x0020,0x0020,0x0020},	//并机地址冲突  Конфликт адресов
	{0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},
	{0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},
	{0x041E,0x0442,0x043A,0x0430,0x044D,0x0020,0x0432,0x0435,0x043D,0x0442,0x0438,0x043B,0x044F,0x0442,0x043E,0x0440,0x0430,0x0020,0x0020,0x0020},	//风机故障 Отказ вентилятора
	{0x0054,0x002D,0x0432,0x044B,0x0441,0x043E,0x043A,0x0020,0x0443,0x0440,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},	//过温保护		T - высок ур P  //带编号
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0441,0x0432,0x044F,0x0437,0x044C,0x0020,0x0425,0x043E,0x043B,0x043B,0x0430,0x0020,0x0020},	//CAN霍尔通信中断		Ошибка связи Холла  
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0434,0x0430,0x043D,0x043D,0x044B,0x0445,0x0020,0x0425,0x043E,0x043B,0x043B,0x0430,0x0020},	//CAN霍尔数据失效		Ошибка данных Холла
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0441,0x0432,0x044F,0x0437,0x044C,0x0020,0x0418,0x0418,0x0020,0x0020,0x0020,0x0020,0x0020},	//绝缘设备通信中断		Ошибка связи ИИ
	{0x041E,0x0448,0x0438,0x0431,0x043A,0x0430,0x0020,0x0434,0x0430,0x043D,0x043D,0x044B,0x0445,0x0020,0x0418,0x0418,0x0020,0x0020,0x0020,0x0020},	//CAN霍尔数据失效		Ошибка данных ИИ
	{0x041E,0x0442,0x043A,0x0430,0x0437,0x0020,0x0438,0x0437,0x043E,0x043B,0x0020,0x044F,0x0446,0x0438,0x0438,0x0020,0x0020,0x0020,0x0020,0x0020},  //绝缘故障		Отказ изоляции
	{0x041E,0x0442,0x043A,0x0430,0x0437,0x0020,0x0054,0x0020,0x0434,0x0438,0x0441,0x043A,0x0440,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020,0x0020},  //温度采样故障		Отказ T дискр.
  {0x0053,0x004F,0x0043,0x0020,0x043E,0x0442,0x043A,0x0430,0x043B,0x0438,0x0431,0x0440,0x043E,0x0432,0x0430,0x043D,0x0020,0x0020,0x0020,0x0020},  // SOC已校准的俄文名称，末尾四字符用于当前页面编号 lsy20261114


};

//历史记录名称-中文
const u8* AlmStr_Name_C[ALM_ARY_LENGTH] =  
{
	  " 单体电压恢复正常     ",
    " 单体欠压保护恢复     ",
    " 单体过压保护恢复     ",
    " 充电开始             ",//带编号
    " 充电停止             ",//带编号
    " 充电过温保护恢复     ",
    " 充电低温保护恢复     ",
    " 放电过温保护恢复     ",
    " 放电低温保护恢复     ",
    " 放电电流恢复正常     ",
    " 放电过流保护1级恢复  ",
    " 放电过流保护2级恢复  ",
    " 充电电流恢复正常     ",
    " 充电过流保护1级恢复  ",
    " 充电过流保护2级恢复  ",
    " 充电过流保护3级恢复  ",
    " 电池电压告警恢复正常 ",
    " 电池电压保护恢复正常 ",
    " 系统启动             ",//带编号
    " 系统停止             ",//带编号
    " SD卡状态	           ",//带编号

	  " 放电开始             ",//带编号
	  " 放电停止             ",//带编号
 
    " SOC恢复正常          ",
    " BMU通信正常          ",
    " 断路器闭合           ",
    " SOC过低告警          ",
    
    " 单体过压告警         ",//带编号
    " 单体欠压告警         ",//带编号
    " 充电过温预警         ",//带编号
    " 充电低温预警         ",//带编号
    " 放电过温预警         ",//带编号
    " 放电低温预警         ",//带编号
    " 放电过流预警         ",
    " 充电过流预警         ",
    " 电池总过压预警       ",
    " 电池总欠压预警       ",
    " 断路器断开           ",//带编号   
    " 均衡失败             ",//带编号  

	" 正组电池包电压不均衡 ",
	" 负组电池包电压不均衡 ",

    " BMU通信中断          ",//带编号
    " 单体过压保护         ",     
    " 单体欠压保护         ",     
    " 电芯数设置错误       ",     
    " 充电过温 保护        ",//带编号
    " 充电低温 保护        ",//带编号        
    " 放电过温 保护        ",//带编号
    " 放电低温 保护        ",//带编号
    " 放电过流保护1级      ",    
    " 放电过流保护2级      ", 
    " 充电过流保护1级      ", 
    " 充电过流保护2级      ",             
    " 充电过流保护3级      ",     
    " 电池过压保护         ",     
    " 电池欠压保护         ",       
    " 充电接触器故障       ",//带编号  
    " 放电接触器故障       ",//带编号   
    " EPO关机              ",
	" 消防保护关机         ", 
	" 并机通信异常         ",//带编号	
	" 并机地址冲突         ",
	"                      ",
	" 氢气保护             ",
	" 电池包风机故障       ",//带编号
	" 保险温度高           ",//带编号
	" CAN霍尔通信中断      ",
	" CAN霍尔数据失效      ",
	" 绝缘监测仪通信中断   ",
	" 绝缘监测仪数据失效   ",
	" 电池绝缘故障         ",
	" 温度采样异常         ",//带编号
	" SOC已校准			   ",
	" SOC需校准			   ",
	" 请求停机             ",
	" 极柱过温告警		   ",
	" 极柱过温禁充禁放     ",
	" 极柱过温保护         ",
	" 氢气传感器通信中断   ",
	" 氢气浓度告警         ",
};

//历史记录名称-英文
const u8* AlmStr_Name_E[ALM_ARY_LENGTH] =  
{
	" Cell Volt Ok         ",
    " Cell Under Volt-P Ok ",
    " Cell Over Volt-P Ok  ",
    " Chg Start            ",//带编号
    " Chg Stop             ",//带编号
    " Chg Over Temp Ok     ",
    " Chg Under Temp Ok    ",
    " Dis Uver Temp Ok     ",
    " Dis Under Temp Ok    ",
    " Dis Curr Ok          ",
    " Dis Over Curr-P1 Ok  ",
    " Dis Over Curr-P2 Ok  ",
    " Chg Curr Ok          ",
    " Chg Over Curr-P1 Ok  ",
    " Chg Over Curr-P2 Ok  ",
    " Chg Over Curr-P3 Ok  ",
    " Batt Volt Ok         ",
    " Batt Over Volt-P Ok  ",
    " Sys Start            ",//带编号
    " Sys Stop             ",//带编号
    " SD Card status       ",//带编号
    
    " Dis Start            ",//带编号
    " Dis Stop             ",//带编号
       
    " SOC OK               ",
    " BMU Comm Ok          ",
    " Breaker On           ",
    " SOC Too Low          ",
    
    " Cell OV Alm          ",//带编号 
    " Cell UV Alm          ",//带编号 
    " Chg OT Alm           ",//带编号 
    " Chg UT Alm           ",//带编号 
    " Dis OT Alm           ",//带编号 
    " Dis UT Alm           ",//带编号 
    " Dis Over Curr Alm    ",
    " Chg Over Curr Alm    ",
    " Batt Over Volt Alm   ",
    " Batt Under Volt Alm  ",
    " Breaker Off          ",//带编号   
    " Balan fail           ",//带编号 
    
    " Pack+ Volt Unbalance ",    
    " Pack- Volt Unbalance ",  
       
    " BMU Comm Err         ",//带编号  
    
    " Cell Over Volt-P     ",     
    " Cell Under Volt-P    ",     
    " Cell Number Err      ",     
    " Chg OT-P             ",//带编号 
    " Chg UT-P             ",//带编号         
    " Dis OT-P             ",//带编号 
    " Dis UT-P             ",//带编号    
    " Dis Over Curr-P1     ",    
    " Dis Over Curr-P2     ", 
    " Chg Over Curr-P1     ", 
    " Chg Over Curr-P2     ",             
    " Chg Over Curr-P3     ",     
    " Batt Over Volt-P     ",   
    " Batt Under Volt-P    ",   
    " Chg Breaker Err      ",//带编号  
    " Dis Breaker Err      ",//带编号  
    " EPO Off              ",
    " Fire Protection      ",	
    " Parall Comm Err      ",//带编号 
    " Parall Addr Conflict ",
	"                      ",
	" H2 Protection        ",
    " Pack Fan Fault       ",//带编号
    " Fuse Temp High       ",//带编号 	
	" CAN Hall Comm Err    ",
	" CAN Hall Data INV    ",
	" Ins Comm Err         ",
	" Ins Data INV         ",
	" Insulation Fault     ",
	" T-Sample Err         ",//带编号
	" SOC Calibrated       ",
	" SOC Need Calibration ",
	" Request Off    	   ",
	" Pole Temp Over Alm   ",
	" Pole Temp Over-F     ",
	" Pole Temp Over Pct   ",
	" H2 Sensor Comm Err   ",
	" H2 Concentration Alm "
};

u8 Hex2Bcd(u8 Hex)
{
	u8 ret = 0,retTemp = 0;

	ret = Hex%10;
	retTemp = (Hex/10)<<4;	
	return ret + retTemp;
}

u16 Big2Small(u16 temp)						//edi-->用于通信16bit数据转换，高8位和低8位数据位置对调
{													//edi-->在接收通讯数据处理前；在数据发送前均需要该转换													    
	u16 tempdata=0;
	
	tempdata = (temp>>8)&0x00ff;
	tempdata = (((temp&0x00ff)<<8)+tempdata);

	return tempdata;
}
u32 Long2Small(u32 temp)						//edi-->用于通信16bit数据转换，高8位和低8位数据位置对调
{	
	u8 buf[4];											//edi-->在接收通讯数据处理前；在数据发送前均需要该转换													    
	u32 tempdata=0;
	buf[0] = temp & 0xFF;
	buf[1] = (temp >> 8) & 0xFF;
	buf[2] = (temp >> 16) & 0xFF;	
	buf[3] = (temp >> 24) & 0xFF;
	
	tempdata = ((u32)buf[0] << 24) + ((u32)buf[1] << 16) + ((u32)buf[2] << 8) + (u32)buf[3];
	return tempdata;
}

u16 TOUCH_ModbusCRC(u8 *data, u16 len)
{
	s16 i, j;
	u16 crc=0xFFFF, flag=0;

	for (i = 0; i < len; i++)
	{
		crc ^= data[i];
		for (j = 0; j < 8; j++)
		{
			flag = crc & 0x0001;
			crc >>= 1;
			if (flag)
			{
				crc ^= 0xA001;
			}
		}
	}
	return crc;
}

bool CalAndSnd(TOUCH_CTX* ctx, u8 lenth)
{
	u16 CRCValue = 0;
	u8  i;
	
	ctx->SndBuf[2] = lenth - 3;               // 填充数据长度
	CRCValue = TOUCH_ModbusCRC((ctx->SndBuf+3), ctx->SndBuf[2]); 
	memcpy(&ctx->SndBuf[lenth],&CRCValue,2);
	lenth += 2;
	ctx->SndBuf[2] += 2;
	
	for(i=0; i<lenth; i++)
	{
		//将要发送的数据放入发送队列
		g_TouchTxQueue.TxBuf[g_TouchTxQueue.Txin] = ctx->SndBuf[i];
		
		g_TouchTxQueue.Txin ++;
		if(g_TouchTxQueue.Txin >= TOUCH_TX_LEN){
			g_TouchTxQueue.Txin = 0;
		}
		
		if(g_TouchTxQueue.Txnums < TOUCH_TX_LEN)
		{
			g_TouchTxQueue.Txnums ++;				
		}
	}
	
	return TRUE;
}

/******************************************************************
*	函数名称:	WrLcdPage
*
*	功能描述:	页面切换
*
*	输入参数:	ctx->指向发送数据的指针,Num->页面编号
*
*	返回结果:	
*
*	其他:	
*
*****************************************************************/
bool WrLcdPage(TOUCH_CTX* ctx, u16 Num)						
{
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}
    
	ctx->SendLen = 0;
	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	
	ctx->SndBuf[ctx->SendLen++] = 0;	 //长度	
	ctx->SndBuf[ctx->SendLen++] = 0x82;  //指令	
	ctx->SndBuf[ctx->SendLen++] = 0x00;  //变量地址
	ctx->SndBuf[ctx->SendLen++] = 0x84;  //变量地址	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;  //启动一次页面处理
	ctx->SndBuf[ctx->SendLen++] = 0x01;  //页面切换
	
	Num = Big2Small(Num);         
	
	memcpy(&ctx->SndBuf[ctx->SendLen], (u8 *)&Num, sizeof(Num));
	
	ctx->SendLen += sizeof(Num);									
	
 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;
}

/******************************************************************
*	函数名称:	RdLcdPage
*
*	功能描述:	读取当前页面
*
*	输入参数:	ctx->指向发送数据的指针
*
*	返回结果:	
*
*	其他:	
*
*****************************************************************/
bool RdLcdPage(TOUCH_CTX* ctx)						
{
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}
    
	ctx->SendLen = 0;
	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  	//长度
	ctx->SndBuf[ctx->SendLen++] = CMD_READ_DATA; 	//命令->读取变量寄存器数据
	ctx->SndBuf[ctx->SendLen++] = 0x00; 	//变量寄存器地址	
	ctx->SndBuf[ctx->SendLen++] = SYS_PIC_NOW; 	//变量寄存器地址
	ctx->SndBuf[ctx->SendLen++] = 0x01; 	//								
															
 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;
}

/******************************************************************
*	函数名称:	RdLcdRTC
*
*	功能描述:	读取LCD时间
*
*	输入参数:	ctx->指向发送数据的指针
*
*	返回结果:	
*
*	其他:	
*
*****************************************************************/
bool RdLcdRTC(TOUCH_CTX* ctx)
{						
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;
	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  	  // length
	ctx->SndBuf[ctx->SendLen++] = CMD_READ_DATA;       // cmd
	ctx->SndBuf[ctx->SendLen++] = 0x00;       // time reg addr 	
	ctx->SndBuf[ctx->SendLen++] = SYS_RTC;       // time reg addr 
	ctx->SndBuf[ctx->SendLen++] = 0x04;       // YY:MM:DD:WW:HH:MM:SS:空

 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;
}


void Bcd2Dec(u8* Bcd,u8* Dec,u8 Num)
{
	u8 i;

	for(i=0; i<Num; i++)
	{
//		Dec[j++] = ((Bcd[i]>>4) * 10) + (Bcd[i]&0x0f);
		Dec[i] = Bcd[i];
	}
}

/******************************************************************
*	函数名称:	WrLcdRtc
*
*	功能描述:	写LCD时间日期-YY:MM:DD:WW:HH:MM:SS
*
*	输入参数:	ctx->指向发送数据的指针
*
*	返回结果:	true:数据发送成功 false:数据发送失败
*
*	其他:	5A A5 0C 83 9C 5A 16 10 10 01 12 30 39 BF E5   //RTC设置为:2016.10.10 12:30:58:39 
*
*****************************************************************/
bool WrLcdRtc(TOUCH_CTX* ctx, RTIME* time)				//Edi-->写LCD TIME_REG
{
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;

	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  	// length
	ctx->SndBuf[ctx->SendLen++] = 0x82; 	// cmd
	ctx->SndBuf[ctx->SendLen++] = 0x00; 	// 变量寄存器地址	
	ctx->SndBuf[ctx->SendLen++] = 0x9C; 	// 变量寄存器地址
	ctx->SndBuf[ctx->SendLen++] = 0x5A; 	//	启动RTC设置 
	ctx->SndBuf[ctx->SendLen++] = 0xA5; 	//	启动RTC设置  	
	ctx->SndBuf[ctx->SendLen++] = time->Year;
	ctx->SndBuf[ctx->SendLen++] = time->Mon;
	ctx->SndBuf[ctx->SendLen++] = time->Day;
	ctx->SndBuf[ctx->SendLen++] = time->Hour;
	ctx->SndBuf[ctx->SendLen++] = time->Min;
	ctx->SndBuf[ctx->SendLen++] = time->Sec;

 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;													//LCD的年月日时分秒地址固定
	
////	ctx->SendLen = 0;

////	ctx->SndBuf[ctx->SendLen++] = 0x5A;
////	ctx->SndBuf[ctx->SendLen++] = 0xA5;
////	ctx->SndBuf[ctx->SendLen++] = 0;	  	// length
////	ctx->SndBuf[ctx->SendLen++] = 0x80; 	// cmd
////	ctx->SndBuf[ctx->SendLen++] = 0x1F; 	// 
////	ctx->SndBuf[ctx->SendLen++] = 0x5A; 	// 
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Year);
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Mon);
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Day);
////	ctx->SndBuf[ctx->SendLen++] = 0x00;   //week 0:is ok
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Hour);
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Min);
////	ctx->SndBuf[ctx->SendLen++] = Hex2Bcd(time->Sec);

//// 	return CalAndSnd(ctx, ctx->SendLen);
}

/******************************************************************
*	函数名称:	CtrlLcdBeep
*
*	功能描述:	控制蜂鸣器
*
*	输入参数:	ctx->指向发送数据的指针,data->键码
*
*	返回结果:	true:数据发送成功 false:数据发送失败
*
*	其他:	
*
*****************************************************************/
bool CtrlLcdBeep(TOUCH_CTX* ctx, u8 data)				
{
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;
	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  	// length
	ctx->SndBuf[ctx->SendLen++] = 0x80;     // cmd
	ctx->SndBuf[ctx->SendLen++] = 0x02;     // 蜂鸣器寄存器
	ctx->SndBuf[ctx->SendLen++] = data;

 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;
}

/******************************************************************
*	函数名称:	KeyCodeCtrl
*
*	功能描述:	控制小键盘消失或使能
*
*	输入参数:	ctx->指向发送数据的指针,data->键码
*
*	返回结果:	true:数据发送成功 false:数据发送失败
*
*	其他:	
*
*****************************************************************/
bool KeyCodeCtrl(TOUCH_CTX* ctx, u8 data)    // ??????? 
{
//	if(ctx->SendFinishFlag)
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;
	
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  // length
	ctx->SndBuf[ctx->SendLen++] = 0x80; // cmd
	ctx->SndBuf[ctx->SendLen++] = 0x4F; // 存放用户自定义键码寄存器
	ctx->SndBuf[ctx->SendLen++] = data; // 触控控件的键码	

 	CalAndSnd(ctx, ctx->SendLen);
	
	return TRUE;
}

/******************************************************************
*	函数名称:	WrWord2LcdDataReg
*
*	功能描述:	将指针指向的数据块(1个或多个word)写入以addr为地址的数据寄存器
*
*	输入参数:	addr->寄存器地址起始位,buf->数据块指针,Num->字个数
*
*	返回结果:	true:数据发送成功 false:数据发送失败
*
*	其他:	
*
*****************************************************************/
bool WrWord2LcdDataReg(TOUCH_CTX* ctx, u16 addr, s16* buf, u8 Num)		
{
	u8 i;

//	if(ctx->SendFinishFlag) 
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;
	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  	// length
	ctx->SndBuf[ctx->SendLen++] = 0x82; 	// cmd
	addr = Big2Small(addr);
	
	ctx->SndBuf[ctx->SendLen++] = addr & 0xFF;
	ctx->SndBuf[ctx->SendLen++] = addr >> 8;

	for(i=0; i<Num; i++)
	{
		ctx->SndBuf[ctx->SendLen++] = (*buf) >> 8;
		ctx->SndBuf[ctx->SendLen++] = (*buf) & 0x00ff;
		buf++;
	}
		
    return CalAndSnd(ctx, ctx->SendLen);
}

/******************************************************************
*	函数名称:	WrText2LcdDataReg
*
*	功能描述:	将一个数据流tempbuf写入以addr为地址的数据寄存器,并在LCD上显示该数值
*
*	输入参数:	addr->寄存器地址起始位,tempbuf->数据流起始地址,Num->字节数
*
*	返回结果:	true:数据发送成功 false:数据发送失败
*
*	其他:	
*
*****************************************************************/
bool WrText2LcdDataReg(TOUCH_CTX* ctx, u16 addr, const u8* tempbuf,u8 Num)		
{
//	if(ctx->SendFinishFlag)	
//	{
//		sendfailcnt++;
//		return FALSE;
//	}

	ctx->SendLen = 0;

	ctx->SndBuf[ctx->SendLen++] = 0x5A;
	ctx->SndBuf[ctx->SendLen++] = 0xA5;
	ctx->SndBuf[ctx->SendLen++] = 0;	  // length
	ctx->SndBuf[ctx->SendLen++] = 0x82; // cmd
	addr = Big2Small(addr);
	memcpy(&ctx->SndBuf[ctx->SendLen], (u8 *)&addr, sizeof(addr));	//起始地址
	ctx->SendLen += sizeof(addr);
	memcpy(&ctx->SndBuf[ctx->SendLen], tempbuf, Num); //状态
	ctx->SendLen += Num;

 	CalAndSnd(ctx, ctx->SendLen);
	return TRUE;
}

void CopyInputASCII2Buf(u8 *Dest, u8 *Sour, u8 len)
{
	u8 *TmpPrt;

	memcpy(Dest, Sour, len); 
	TmpPrt = (u8 *)strchr((char *)Dest, 0xFF);////
	if(TmpPrt != NULL)
	{
	  *TmpPrt = 0;
	}		
}

/********************************************/
u8 ASCII2DEC(char *buf)
{
	u8 tmp[2];
	u8 i, TmpDat;
	u8 len;

	len = strlen(buf);

	for(i=0; i<len; i++)
	{
		tmp[i] = buf[i] - 0x30;
	}
	
	if(len == 2)
		TmpDat = tmp[0] * 10 + tmp[1];
	else
		TmpDat = tmp[0];
		
	return TmpDat;	
}

//查找字符串中'ch'的个数
int strcnt(u8* src, u8 ch)
{
    int i = 0, cnt = 0;
    
    while (src[i++])  //没到'\0'就继续
    {
        if (src[i] == ch) //相同则累计
            cnt++;
    }
    
    return cnt;
}

bool verifyInputDate(u8 year, u8 month, u8 day)
{
    bool bLeapYear;
    
    if( year < ParaMinMax[PARAM_YEAR].Min
        || year > ParaMinMax[PARAM_YEAR].Max
        || month < ParaMinMax[PARAM_MON].Min
        || month > ParaMinMax[PARAM_MON].Max
        || day < ParaMinMax[PARAM_DAY].Min
        || day > ParaMinMax[PARAM_DAY].Max )
    {
        return FALSE;
    }

    switch (month)
    {
        case 4:
        case 6:
        case 9:
        case 11:
            if (day > 30)
            {   // 4.6.9.11月天数不能大于30
                return FALSE;
            }
			break;
        case 2:  //平年28天、闰年29天
			if(   ( ((year+2017) % 4 == 0 ) && ((year+2017) % 100 != 0)) 
				||( (year+2017) % 400 == 0)
			  ) 
			{
				bLeapYear = TRUE;
			}else {
				bLeapYear = FALSE;
			}
            
            //闰年>29天或平年>28天
            if ((bLeapYear && (day > 29)) || (!bLeapYear && (day > 28)))
            {
                return FALSE;
            }
			break;
        default:
            break;
    }
    
    return TRUE;
}

BOOL verifyInputTime(u8 hour, u8 min, u8 sec)
{
  if( hour < ParaMinMax[PARAM_HOUR].Min
      || hour > ParaMinMax[PARAM_HOUR].Max
      || min < ParaMinMax[PARAM_MIN].Min
      || min > ParaMinMax[PARAM_MIN].Max
      || sec < ParaMinMax[PARAM_SEC].Min
      || sec > ParaMinMax[PARAM_SEC].Max )
  {
      return FALSE;
  }
  
  return TRUE;
}

//校验yy-mm-dd
bool checkInputDateValid(char* s)
{
	bool ret = FALSE;
  	u8 year;
  	u8 mon;
  	u8 day;
  	char *p;  
	char *buf = s; 
	u8 len=0;
	u8 chcnt=0;

	len = strlen(s);
	if(len < 6 || len > 8)
	{
	    return FALSE;
	}

	chcnt = strcnt((u8 *)buf, '-');
	if(chcnt != 2)
	{
		return FALSE;
	} 			

	if((p = strchr(buf,'-')) != NULL)
	{
    	*p = '\0';//手动将\n位置处的值变为0
		if(strlen(buf) > 2)
		{
			return FALSE;
		}
		year = ASCII2DEC(buf);
		buf = ++p;
	}
	 
	if((p = strchr(buf,'-')) != NULL)
	{
    	*p = '\0';//手动将\n位置处的值变为0
		if(strlen(buf) > 2)
		{
			return FALSE;
		}
		mon = ASCII2DEC(buf);
		buf = ++p;
	}
	
	if(strlen(buf) > 2)
	{
		return FALSE;
	} 

	day = ASCII2DEC(buf);

	ret = verifyInputDate(year, mon, day);

	if(ret == TRUE)
	{
		//设置时间
		EditTime.Year = year;
		EditTime.Mon = mon;
		EditTime.Day = day;
	}
	
	return ret;
}

//校验hh:mm:ss
BOOL checkInputTimeValid(char* s)
{
	BOOL ret = FALSE;
  	u8 hour;
  	u8 min;
  	u8 sec;
  	char *p;  
	char *buf = s; 
	u8 len=0;
	u8 chcnt=0;

	len = strlen(buf);
	if(len < 5 || len > 8)
	{
	    return FALSE;
	}

	chcnt = strcnt((u8 *)buf, ':');
	if(chcnt != 2)
	{
		return FALSE;
	} 			
	
	if((p = strchr(buf,':')) != NULL)
	{
    	*p = '\0';//手动将\n位置处的值变为0
		if(strlen(buf) > 2)
		{
			return FALSE;
		}
		hour = ASCII2DEC(buf);
		buf = ++p;
	}
	 
	if((p = strchr(buf,':')) != NULL)
	{
    	*p = '\0';//手动将\n位置处的值变为0
		if(strlen(buf) > 2)
		{
			return FALSE;
		}
		min = ASCII2DEC(buf);
		buf = ++p;
	}
	 
	if(strlen(buf) > 2)
	{
		return FALSE;
	}

	sec = ASCII2DEC(buf);

	ret = verifyInputTime(hour, min, sec);

	if(ret == TRUE)
	{
		//设置时间
		EditTime.Hour = hour;
		EditTime.Min = min;
		EditTime.Sec = sec;	
	}

	return ret;
}

void Hex2Ascii(u8 hex, u8 *ascii)
{
	*ascii++ = (hex / 10)+0x30;
	*ascii++ = (hex % 10)+0x30;
}

//??????
/* ????????A,
   ?????????B,
   ?????????C,
   ?????A?B?C????????6??,
   ??????????,???????????????
 */
u8 checkInputPsdValid(char *s)
{
    u8 mon, day, hour;
    u8 A, B, C;
    char psd[7] = {0};

	struct tm tim;
	RTIME rtim;

    if( (s[0] == '1') && (s[1] == '2') && (s[2] == '3') 
		&& (s[3] == '4') && (s[4] == '5') && (s[5] == '6') )
    {
		return 1;
    }

	tim = Time_GetCalendarTime();
	rtim.Year = (u8)(tim.tm_year - 2000);
	rtim.Mon = tim.tm_mon;
	rtim.Day =tim.tm_mday;
	rtim.Hour = tim.tm_hour;
	rtim.Min = tim.tm_min;
	rtim.Sec = tim.tm_sec;
	
   	mon = rtim.Mon;
    day = rtim.Day;
    hour = rtim.Hour;
		
    A = (mon * day) % 100;    //???? 
    B = (mon * hour) % 100;   //????   
    C = (day * hour) % 100;   //????
		
    Hex2Ascii(A, (u8 *)(&psd[0]) );////
	Hex2Ascii(B, (u8 *)(&psd[2]) );
	Hex2Ascii(C, (u8 *)(&psd[4]) );
				
    if(strcmp(s, psd) == 0)
    {
		return 2;
    }

    return 0;
}

void initTouchTime()
{
	struct tm tim;
	RTIME rtim;
	
	tim = Time_GetCalendarTime();
	rtim.Year = (u8)(tim.tm_year - 2000);
	rtim.Mon = tim.tm_mon;
	rtim.Day =tim.tm_mday;
	rtim.Hour = tim.tm_hour;
	rtim.Min = tim.tm_min;
	rtim.Sec = tim.tm_sec;
	//更新触摸屏时间
	WrLcdRtc(&g_TouchCtx, &rtim);	
}

//保存设置的时间
void Savesettime()
{		
	struct tm time;	

	//更新触摸屏时间
	WrLcdRtc(&g_TouchCtx, &EditTime);	 
	
	//更改系统时间
	g_Data.SysTime.S.Year = EditTime.Year + 2000;
	g_Data.SysTime.S.Mon = EditTime.Mon;
	g_Data.SysTime.S.Day = EditTime.Day;
	g_Data.SysTime.S.Hour = EditTime.Hour;
	g_Data.SysTime.S.Min = EditTime.Min;
	g_Data.SysTime.S.Sec = EditTime.Sec;
	time.tm_year = g_Data.SysTime.S.Year;
	time.tm_mon	= g_Data.SysTime.S.Mon;
	time.tm_mday = g_Data.SysTime.S.Day;
	time.tm_hour = g_Data.SysTime.S.Hour;
	time.tm_min = g_Data.SysTime.S.Min;
	time.tm_sec = g_Data.SysTime.S.Sec;
	Time_SetCalendarTime(time);	
}

// ==================== 协议处理结束 ============================================================================================
void initTouchCtx(void)
{
	memset(&g_TouchCtx, 0, sizeof(g_TouchCtx));
		
	g_TouchCtx.DispTime = Timer_GetMs();
	g_TouchCtx.LogStat = NOT_LOG_IN;
	
	if(g_Para.basic.LANG == ENGLISH)
	{
		g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
	}else if(g_Para.basic.LANG == RUSSIAN)
	{
		g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;
	}else if(g_Para.basic.LANG == CHINESE)
	{
		g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;	
	}

	WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
}


/******************************************************************
*	函数名称:	DealRdLcdRTC
*
*	功能描述:	处理接收到的RTC时间
*
*	输入参数:	5A A5 14 83 00 10 04 12 0B 10 05 0E 27 06 00  14 EB //
*
*	返回结果:	
*
*	其他:	
*
*****************************************************************/
//void DealRdLcdRTC(u8* buf)
//{	
//	u8* pTime;
//	u8 i;
//	
//	pTime = &RealTime.Year;
//	for(i=0;i<7; i++)
//	{
//		*pTime++ = *buf++;
//	}
//	EditTime = RealTime;
//}

void DealRdLcdRTC(u8* buf)
{		
	Bcd2Dec(buf, &EditTime.Year, 7);
}

void DealRdLcdCtrlReg(u8* buf)
{
	switch(buf[4])             
	{
////		case 0x20:      //当前时间
////			DealRdLcdRTC(&buf[6]);
////			break;
////		case 0x03:		//当前页面
////			g_TouchCtx.GetCurrentPageNum = ((u16)buf[6] << 8) + buf[7];			
////			if(g_TouchCtx.SetCurrentPageNum != g_TouchCtx.GetCurrentPageNum)
////			{
////				g_TouchCtx.LcdChangePage = 1;
////			}
////			break;
	}
}

void ChgCurrParaSet(int16_t CURR_LIMIT_C,int16_t OVER_CURR_C,int16_t OVER_CURR_P1_C,int16_t OVER_CURR_P2_C,int16_t OVER_CURR_P3_C)
{
	g_Para.basic.CURR_LIMIT_C = CURR_LIMIT_C;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_LIMIT_C, sizeof(g_Para.basic.CURR_LIMIT_C));
	g_Para.basic.OVER_CURR_C = OVER_CURR_C;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_C, sizeof(g_Para.basic.OVER_CURR_C));
	g_Para.basic.OVER_CURR_P1_C = OVER_CURR_P1_C;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P1_C, sizeof(g_Para.basic.OVER_CURR_P1_C));
	g_Para.basic.OVER_CURR_P2_C = OVER_CURR_P2_C;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P2_C, sizeof(g_Para.basic.OVER_CURR_P2_C));
	g_Para.basic.OVER_CURR_P3_C = OVER_CURR_P3_C;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P3_C, sizeof(g_Para.basic.OVER_CURR_P3_C));
					
	WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_LIMIT_C, &g_Para.basic.CURR_LIMIT_C, 5);

}

void DisCurrParaSet(int16_t CURR_LIMIT_DC,int16_t OVER_CURR_DC,int16_t OVER_CURR_P1_DC,int16_t OVER_CURR_P2_DC,int16_t OVER_CURR_P3_DC)
{
	g_Para.basic.CURR_LIMIT_DC = CURR_LIMIT_DC;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_LIMIT_DC, sizeof(g_Para.basic.CURR_LIMIT_DC));
	g_Para.basic.OVER_CURR_DC = OVER_CURR_DC;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_DC, sizeof(g_Para.basic.OVER_CURR_DC));
	g_Para.basic.OVER_CURR_P1_DC = OVER_CURR_P1_DC;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P1_DC, sizeof(g_Para.basic.OVER_CURR_P1_DC));
	g_Para.basic.OVER_CURR_P2_DC = OVER_CURR_P2_DC;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P2_DC, sizeof(g_Para.basic.OVER_CURR_P2_DC));
	g_Para.basic.OVER_CURR_P3_DC = OVER_CURR_P3_DC;
	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P3_DC, sizeof(g_Para.basic.OVER_CURR_P3_DC));
	
	WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_LIMIT_DC, &g_Para.basic.CURR_LIMIT_DC, 5);

}

void DealChgCurrPara(int16_t CURR_LIMIT_C)
{

	if(g_Para.basic.BAT_AH == 280)
	{
		if(CURR_LIMIT_C == 5)
		{
			ChgCurrParaSet(5,6,7,8,9);
		}			
	}else if(g_Para.basic.BAT_AH == 314){
		if(CURR_LIMIT_C == 6)
		{
			ChgCurrParaSet(6,7,8,9,10);
		}
	}else{
		if(CURR_LIMIT_C < 10)
		{
			ChgCurrParaSet(CURR_LIMIT_C,CURR_LIMIT_C+1,CURR_LIMIT_C+2,CURR_LIMIT_C+3,CURR_LIMIT_C+5);
		}else{
			ChgCurrParaSet(CURR_LIMIT_C,CURR_LIMIT_C+1,CURR_LIMIT_C+2,CURR_LIMIT_C+5,CURR_LIMIT_C+10);
		}
	}
}
void DealDisCurrPara(int16_t CURR_LIMIT_DC)
{
	
	if(g_Para.basic.BAT_AH == 280)
	{
		if(CURR_LIMIT_DC == 5)
		{
			DisCurrParaSet(5,6,7,8,9);
		}			
	}else if(g_Para.basic.BAT_AH == 314){
		if(CURR_LIMIT_DC == 6)
		{
			DisCurrParaSet(6,7,8,9,10);
		}			
	}else{
		if(CURR_LIMIT_DC < 10)
		{
			DisCurrParaSet(CURR_LIMIT_DC,CURR_LIMIT_DC+1,CURR_LIMIT_DC+2,CURR_LIMIT_DC+3,CURR_LIMIT_DC+5);
		}else{
			DisCurrParaSet(CURR_LIMIT_DC,CURR_LIMIT_DC+1,CURR_LIMIT_DC+2,CURR_LIMIT_DC+5,CURR_LIMIT_DC+8);
		}		
	}
}

void DealRdLcdDataReg(u8* buf)
{
	u8 length = 4;
	u16 TempAdd = 0;
	s16 GetSetValue = 0;
	u16 BigValue = 0;
	u8 TmpLen = 0;	
	u8 ret=FALSE;
	u8 lentemp;
    u8 returnnum = 0;
	
	struct tm tim;
	RTIME rtim;
	
	memset((u8 *)&TmpDat, 0, sizeof(TmpDat));

	memcpy((u8 *)&TempAdd, &buf[length], sizeof(TempAdd));
	length += sizeof(TempAdd);
	TempAdd = Big2Small(TempAdd);
	TmpLen = buf[length];
	TmpLen *= 2;
	length++;
	
	switch(TempAdd)		 //branches for each LCD btn action, according to the address of reg
	{
		case SYS_PIC_NOW:		//当前页面
			g_TouchCtx.GetCurrentPageNum = ((u16)buf[length] << 8) + buf[length+1];			
			if(g_TouchCtx.SetCurrentPageNum != g_TouchCtx.GetCurrentPageNum)
			{
				g_TouchCtx.LcdChangePage = 1;
			}
			break;
		case SYS_RTC:		//RTC 时间	
			DealRdLcdRTC(&buf[length]);
			tim.tm_year = EditTime.Year+2000;
			tim.tm_mon = EditTime.Mon;
			tim.tm_mday = EditTime.Day;
			tim.tm_hour = EditTime.Hour;
			tim.tm_min = EditTime.Min;
			tim.tm_sec = EditTime.Sec;
			Time_SetCalendarTime(tim);
			break;
		case BTN_SC_HOME:     //
			if(g_Para.basic.LANG == ENGLISH)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_E;		  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
				}				
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_R;							  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;					
				}				
			}else if(g_Para.basic.LANG == CHINESE)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_C;							  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;					
				}				
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_SC_ALARM:       //alarm
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
			
		case BTN_SC_CLR_BEEP:     //屏幕消音键
			g_Data.Flags.BeepEn = BEEP_DISABLE;
		break;
		
		case BTN_ADMIN_LOGIN:      //??
			memset(CodeNo,0,sizeof(CodeNo));
			
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_INPUT_PSD_E;			
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_INPUT_PSD_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_INPUT_PSD_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
			//清空密码
			memset((u8 *)&DisBuf, ' ', 6);
			WrText2LcdDataReg(&g_TouchCtx, LAB_ADMIN_INPUT_PSD, DisBuf, 6);
			//清空提示信息
			if(g_Para.basic.LANG == ENGLISH)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[0], 32);
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[0], 62);
			}else if(g_Para.basic.LANG == CHINESE)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[0], 32);
			}
			break;
		
		case BTN_ADMIN_INPUT_PSD:     //输入密码
			memset(CodeNo,0,sizeof(CodeNo));
		  	CopyInputASCII2Buf(CodeNo, &buf[length], TmpLen);
			//显示'*'号
			memset(&DisBuf, ' ', sizeof(DisBuf));
			memset(&DisBuf, '*', strlen((char *)CodeNo));
			WrText2LcdDataReg(&g_TouchCtx, LAB_ADMIN_INPUT_PSD, DisBuf, 6);
		break;
		case BTN_LOGIN_CANCEL:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_LOGIN_OK:
			lentemp = strlen((char *)CodeNo);
			if(lentemp != 6)   //密码错误
			{  
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[3], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[3], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[3], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;    //清空提示
			    return;
			}

			returnnum = checkInputPsdValid((char *)CodeNo);
			if(returnnum == 1 || returnnum == 2)    //密码正确
			{
				if(g_Para.basic.LANG == ENGLISH)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_E;
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_R;
				}else if(g_Para.basic.LANG == CHINESE)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_C;
				}
				//翻页
				WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
				g_TouchCtx.LogStat = ADMIN_LOGGED_IN;
			}else                //密码错误
            {
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[3], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[3], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[3], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
            }
			memset(CodeNo,0,sizeof(CodeNo));
		break;

		case BTN_RUN:      //运行
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_ALARM:    //告警
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_SET:     //设置
		case BTN_SET_PARA:
			tim = Time_GetCalendarTime();
			rtim.Year = (u8)(tim.tm_year - 2000);
			rtim.Mon = tim.tm_mon;
			rtim.Day =tim.tm_mday;
			rtim.Hour = tim.tm_hour;
			rtim.Min = tim.tm_min;
			rtim.Sec = tim.tm_sec;
	
			//日期
			sprintf((char *)DisBuf, "%02d-%02d-%02d", rtim.Year, rtim.Mon, rtim.Day);
			//时间			
			sprintf((char *)(DisBuf+10), "%02d:%02d:%02d", rtim.Hour, rtim.Min, rtim.Sec);
			WrText2LcdDataReg(&g_TouchCtx, LAB_INPUT_DATE, DisBuf, 18);
			
			//参数
			WrWord2LcdDataReg(&g_TouchCtx, LAB_INPUT_LANG, (s16*)&g_Para.basic.LANG, 2);
			WrWord2LcdDataReg(&g_TouchCtx, LAB_WORK_MODE, (s16*)&g_Para.basic.WORK_MODE, 2);
			WrWord2LcdDataReg(&g_TouchCtx, LAB_GROUP_NUM, (s16*)&g_Para.basic.PARALL_STA_ID, 1);	//组数刷显
		
			//刷空提示
			if(g_Para.basic.LANG == ENGLISH)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[0], 32);
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[0], 62);
			}else if(g_Para.basic.LANG == CHINESE)
			{
				WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[0], 32);
			}
			
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_ABOUT:   //关于
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ABOUT_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ABOUT_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ABOUT_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;	
		case BTN_DEBUG:   //调试
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_SAMPLE;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_RUN_BSU:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_RUN_SYS:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_SYS_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_SYS_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_SYS_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_RUN_ENERGY:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_ENERGY_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_ENERGY_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_ENERGY_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_BSU_NO_SEL:
			//
		    memcpy((u8 *)&BigValue,&buf[length],sizeof(BigValue));
		    GetSetValue = Big2Small(BigValue);
			//if(GetSetValue >= 11)  break;

			BsuId = GetSetValue;
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_DETAIL_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_DETAIL_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_DETAIL_C;
			}	
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);			
		break;
		
		case BTN_BSU_PAGE_RETURN:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_RUN_BSU_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_BSU_PAGE_DOWN:
		
			if(BsuId < g_Para.basic.packNum)
			{
				BsuId += 1;
				
			}else{
				BsuId = 1;
			}
		break;
		case BTN_BSU_PAGE_UP:
		
			if((BsuId <= g_Para.basic.packNum) && BsuId >1)
			{
				BsuId -= 1;
				
			}else{
				BsuId = g_Para.basic.packNum;
			}
		break;
			
		
		case BTN_RUN_BACK:
		case BTN_ALM_BACK:
		case BTN_SET_BACK:		
			if(g_Para.basic.LANG == ENGLISH)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_E;		  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
				}
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_R;		  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;
				}
			}else if(g_Para.basic.LANG == CHINESE)
			{
				if(g_TouchCtx.LogStat == ADMIN_LOGGED_IN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_C;		  
				}else
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;
				}
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_ALM_CURR:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_CURR_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);			
		break;
		
		case BTN_ALM_HIST:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_HIST_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_HIST_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ALM_HIST_C;
			}
			fnHisAlm_FirstPage();
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_ALM_HIST_PAGE_UP:
			fnHisAlm_PrivPage();
		break;
		case BTN_ALM_HIST_PAGE_DOWN:
			fnHisAlm_NextPage();
		break;
		
		case BTN_SET_CONTACT:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_CONTACT_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_CONTACT_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_CONTACT_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
			
			//刷显参数
			WrWord2LcdDataReg(&g_TouchCtx, BTN_IN_DEF_01, &g_Para.basic.IN1, 4);
			WrWord2LcdDataReg(&g_TouchCtx, BTN_OUT_DEF_01, &g_Para.basic.OUT1, 4);
			break;
		case BTN_SET_MANUAL:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_MANUAL_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_MANUAL_R;			
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_SET_MANUAL_C;			
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);		
		break;
		
		case BTN_INPUT_LANG:
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));				
			GetSetValue = Big2Small(BigValue); 
			if((GetSetValue >= ParaMinMax[PARAM_LANG].Min)  && (GetSetValue <= ParaMinMax[PARAM_LANG].Max))
			{	
				if(GetSetValue != g_Para.basic.LANG) //语言切换了
				{
					//保存
					g_Para.basic.LANG = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.LANG, sizeof(g_Para.basic.LANG));
					
					g_TouchCtx.T2sCnt = 0;
					g_TouchCtx.ClearParaErrHint = 1;
					
					if(GetSetValue == ENGLISH)
					{
						g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_E;
						//翻页
						WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
					}else if(GetSetValue == RUSSIAN)
					{
						g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_R;
						//翻页
						WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
					}else if(GetSetValue == CHINESE)
					{
						g_TouchCtx.SetCurrentPageNum = SCR_SET_PARA_C;
						//翻页
						WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
					}

					g_Data.gCurAlm.FreshFlag = 1;
				}
			}
			break;
		case BTN_INPUT_DATE:
			tim = Time_GetCalendarTime();
			EditTime.Year = tim.tm_year - 2000;
			EditTime.Mon = tim.tm_mon;
			EditTime.Day = tim.tm_mday;
			EditTime.Hour = tim.tm_hour;
			EditTime.Min = tim.tm_min;
			EditTime.Sec = tim.tm_sec;
			
			CopyInputASCII2Buf(TmpDat, &buf[length], TmpLen);
			ret = checkInputDateValid((char *)TmpDat);
			if(ret == TRUE)
			{
				tim.tm_year = EditTime.Year+2000;
				tim.tm_mon = EditTime.Mon;
				tim.tm_mday = EditTime.Day;
				
				//提示设置成功
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
				//设置系统时间
				Time_SetCalendarTime(tim);
/*****************test***************/
//				g_Data.Sys.testTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
//					g_Data.Sys.TimeDif = g_Data.Sys.testTime - g_Data.Sys.ShutdownTime;
//	g_Data.Sys.SelfLossDays = g_Data.Sys.TimeDif/86400;
//	
//	if(g_Data.Flags.SocValid)  //soc值为有效值时取上次保存值，并且考虑自损耗率。每十天99%。
//	{
//		g_Data.Sys.SocPos = g_Data.Sys.SocPos * pow(0.99, g_Data.Sys.SelfLossDays/10);
//	}else{
//		g_Data.Sys.SocPos = 555;  //soc数据无效时根据静态表计算；
//	}

			}else
			{
				//提示设置失败
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[1], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[1], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[1], 32);
				} 
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
			sprintf((char *)DisBuf, "%02d-%02d-%02d", EditTime.Year, EditTime.Mon, EditTime.Day);
			WrText2LcdDataReg(&g_TouchCtx, LAB_INPUT_DATE, DisBuf, 8);
			//设置屏幕时间
			WrLcdRtc(&g_TouchCtx, &EditTime);
		break;
		case BTN_INPUT_TIME:
			tim = Time_GetCalendarTime();
			EditTime.Year = tim.tm_year - 2000;
			EditTime.Mon = tim.tm_mon;
			EditTime.Day = tim.tm_mday;
			EditTime.Hour = tim.tm_hour;
			EditTime.Min = tim.tm_min;
			EditTime.Sec = tim.tm_sec;
			
			CopyInputASCII2Buf(TmpDat, &buf[length], TmpLen);
			ret = checkInputTimeValid((char *)TmpDat);
			if(ret == TRUE)
			{
				tim.tm_hour = EditTime.Hour;
				tim.tm_min = EditTime.Min;
				tim.tm_sec = EditTime.Sec;
				
				//提示设置成功
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
				//设置系统时间
				Time_SetCalendarTime(tim);
			}else
			{
				//提示设置失败
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[1], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[1], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[1], 32);
				} 
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
			sprintf((char *)DisBuf, "%02d:%02d:%02d", EditTime.Hour, EditTime.Min, EditTime.Sec);
			WrText2LcdDataReg(&g_TouchCtx, LAB_INPUT_TIME, DisBuf, 8);
			
			//设置屏幕时间
			WrLcdRtc(&g_TouchCtx, &EditTime);
		break;
		case BTN_INPUT_ADDR:
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));				
			GetSetValue = Big2Small(BigValue); 
			if((GetSetValue >= ParaMinMax[PARAM_SYS_ID].Min)  && (GetSetValue <= ParaMinMax[PARAM_SYS_ID].Max))
			{	
				if(GetSetValue != g_Para.basic.SYS_ID)
				{
					//保存
					g_Para.basic.SYS_ID = GetSetValue;					
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.SYS_ID, sizeof(g_Para.basic.SYS_ID));
					if(g_Para.basic.LANG == ENGLISH)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
					}else if(g_Para.basic.LANG == RUSSIAN)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
					}else if(g_Para.basic.LANG == CHINESE)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
					}
					g_TouchCtx.T2sCnt = 0;
					g_TouchCtx.ClearParaErrHint = 1;
				}
			}else
			{
				//提示设置失败
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[1], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[1], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[1], 32);
				} 
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
				//刷显原来的值	
				WrWord2LcdDataReg(&g_TouchCtx, LAB_INPUT_ADDR, &g_Para.basic.SYS_ID, 1);
			}
		break;
		case BTN_WORK_MODE:
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));				
			GetSetValue = Big2Small(BigValue); 
			if((GetSetValue >= ParaMinMax[PARAM_WORK_MODE].Min) && (GetSetValue <= ParaMinMax[PARAM_WORK_MODE].Max))
			{
				if(GetSetValue != g_Para.basic.WORK_MODE)   
				{
					//保存
					g_Para.basic.WORK_MODE = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.WORK_MODE, sizeof(g_Para.basic.WORK_MODE));
					if(g_Para.basic.LANG == ENGLISH)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
					}else if(g_Para.basic.LANG == RUSSIAN)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
					}else if(g_Para.basic.LANG == CHINESE)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
					}
					g_TouchCtx.T2sCnt = 0;
					g_TouchCtx.ClearParaErrHint = 1;
				}
				WrWord2LcdDataReg(&g_TouchCtx, LAB_WORK_MODE, &g_Para.basic.WORK_MODE, 1);
			}
		break;	
		case BTN_PARALLEL_NUM:
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));				
			GetSetValue = Big2Small(BigValue); 
			if((GetSetValue >= ParaMinMax[PARAM_BMS_NUM].Min)  && (GetSetValue <= ParaMinMax[PARAM_BMS_NUM].Max))
			{	
				if(GetSetValue != g_Para.basic.BMS_NUM)
				{
					//保存
					g_Para.basic.BMS_NUM = GetSetValue;					
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BMS_NUM, sizeof(g_Para.basic.BMS_NUM));
					if(g_Para.basic.LANG == ENGLISH)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
					}else if(g_Para.basic.LANG == RUSSIAN)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
					}else if(g_Para.basic.LANG == CHINESE)
					{
						//提示设置成功
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
					}
					g_TouchCtx.T2sCnt = 0;
					g_TouchCtx.ClearParaErrHint = 1;
				}
				WrWord2LcdDataReg(&g_TouchCtx, LAB_PARALLEL_NUM, &g_Para.basic.BMS_NUM, 1);
			}else
			{
				//提示设置失败
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[1], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[1], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[1], 32);
				} 
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
				//刷显原来的值	
				WrWord2LcdDataReg(&g_TouchCtx, LAB_PARALLEL_NUM, &g_Para.basic.BMS_NUM, 1);
			}
			break;
		case BTN_INPUT_PWREN:
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));				
			GetSetValue = Big2Small(BigValue);
		
			if((GetSetValue >= ParaMinMax[PARAM_GROUP_NUM].Min)  && (GetSetValue <= ParaMinMax[PARAM_GROUP_NUM].Max))
			{	
				if(GetSetValue != g_Para.basic.PARALL_STA_ID)
				{
					//保存
					g_Para.basic.PARALL_STA_ID = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.PARALL_STA_ID, sizeof(g_Para.basic.PARALL_STA_ID));
					if(g_Para.basic.LANG == ENGLISH)
					{
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);//提示设置成功
					}else if(g_Para.basic.LANG == RUSSIAN)
					{
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
					}else if(g_Para.basic.LANG == CHINESE)
					{
						WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
					}
					g_TouchCtx.T2sCnt = 0;
					g_TouchCtx.ClearParaErrHint = 1;
				}
				WrWord2LcdDataReg(&g_TouchCtx, LAB_GROUP_NUM, &g_Para.basic.PARALL_STA_ID, 1);
			} else {
				//提示设置失败
				if(g_Para.basic.LANG == ENGLISH)
				{					
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[1], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[1], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[1], 32);
				} 
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
				//刷显原来的值
				WrWord2LcdDataReg(&g_TouchCtx, LAB_GROUP_NUM, &g_Para.basic.PARALL_STA_ID, 1);
			}
			break;
		case BTN_LOGOUT:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				g_TouchCtx.LogStat = NOT_LOG_IN;
				if(g_Para.basic.LANG == ENGLISH)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;
				}else if(g_Para.basic.LANG == CHINESE)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;
				}
				//翻页
				WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
			}
		break;
		case BTN_OUT_DEF_01:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.OUT1)
			{
				//保存
				g_Para.basic.OUT1 = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OUT1, sizeof(g_Para.basic.OUT1));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_OUT_STA_01:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.OUT1S)
			{
				//保存
				g_Para.basic.OUT1S = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OUT1S, sizeof(g_Para.basic.OUT1S));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_OUT_DEF_02:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.OUT2)
			{
				//保存
				g_Para.basic.OUT2 = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OUT2, sizeof(g_Para.basic.OUT2));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_OUT_STA_02:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.OUT2S)
			{
				//保存
				g_Para.basic.OUT2S = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OUT2S, sizeof(g_Para.basic.OUT2S));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_IN_DEF_01:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.IN1)
			{
				//保存
				g_Para.basic.IN1 = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.IN1, sizeof(g_Para.basic.IN1));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_IN_STA_01:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.IN1S)
			{
				//保存
				g_Para.basic.IN1S = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.IN1S, sizeof(g_Para.basic.IN1S));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_IN_DEF_02:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.IN2)
			{
				//保存
				g_Para.basic.IN2 = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.IN2, sizeof(g_Para.basic.IN2));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_IN_STA_02:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue != g_Para.basic.IN2S)
			{
				//保存
				g_Para.basic.IN2S = GetSetValue;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.IN2S, sizeof(g_Para.basic.IN2S));	
				if(g_Para.basic.LANG == ENGLISH)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[2], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[2], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					//提示设置成功
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[2], 32);
				}
				g_TouchCtx.T2sCnt = 0;
				g_TouchCtx.ClearParaErrHint = 1;
			}
		break;
		case BTN_MANUAL_START:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				g_Data.Flags.ManualStartFlag = 1;
			}
		break;
		case BTN_MANUAL_STOP:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				g_Data.Flags.ManualStopFlag = 1;
			}		
		break;
		case BTN_DEBUG_BACK:
			if(g_Para.basic.LANG == ENGLISH)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_E;
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_R;
			}else if(g_Para.basic.LANG == CHINESE)
			{
				g_TouchCtx.SetCurrentPageNum = SCR_ADMIN_LOGIN_C;
			}
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_DEBUG_CURR:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_SAMPLE;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_DEBUG_STA:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_STA;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		case BTN_DEBUG_PARA:
		case BTN_DUG_VOLT_PAGE_UP:			
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_ADJ;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
			//参数
			giDisBuf[0] = g_Para.adj.VOLT_POS;
			giDisBuf[1] = g_Para.adj.VOLT_NEG;
			giDisBuf[2] = g_Para.adj.CHGCURR_POS;
			giDisBuf[3] = g_Para.adj.CHGCURR_NEG;
			giDisBuf[4] = g_Para.adj.DISCHGCURR_POS;
			giDisBuf[5] = g_Para.adj.DISCHGCURR_NEG;
			giDisBuf[6] = g_Para.adj.CURR_ZERO_POS;
			giDisBuf[7] = g_Para.adj.CURR_ZERO_NEG;
			giDisBuf[8] = g_Para.adj.TEMP1;
			giDisBuf[9] = g_Para.adj.TEMP2;
			giDisBuf[10] = 0;//g_Para.adj.VOLT_POS_GND;
			giDisBuf[11] = 0;//g_Para.adj.VOLT_NEG_GND;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_VOLT_POS, (s16 *)giDisBuf, 12);
		
			WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_ADJ_INIT_SOC, (s16 *)&g_Data.Sys.SocPos, 2);
			WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_ADJ_BAT_AH, &g_Para.basic.BAT_AH, 2);
		break;
		case BTN_DEBUG_CLEAR:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_CLEAR;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		break;
		
		case BTN_DUG_ADJ_PAGE_DOWN:
		case BTN_DUG_TEMP_PAGE_UP:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_VOLT;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
////			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_EOD_L1, &g_Para.basic.CURR_EOD_L1, 20);
			giDisBuf[0] = 0;//g_Para.basic.cellUV_F;
			giDisBuf[1] = 0;//g_Para.basic.cellUV_F;
			giDisBuf[2] = 0;//g_Para.basic.cellUV_F;
			giDisBuf[3] = 0;//g_Para.basic.cellUV_F;
		
			giDisBuf[4] = g_Para.basic.cellUV_P;//单体   放电截止电压
			giDisBuf[5] = 0;//g_Para.basic.cellUV_P;
			giDisBuf[6] = g_Para.basic.cellOV_H;//单体高压保护 cell high voltage protect 屏上显示  单体过压警告（编号）
			giDisBuf[7] = g_Para.basic.cellUV_H;//单体低压保护 celllower voltage protect 屏上显示  单体欠压警告（编号）
		
			giDisBuf[8] = g_Para.basic.battUV_A;
			giDisBuf[9] = 0;//g_Para.basic.battUV_A;
			giDisBuf[10] = g_Para.basic.battOV_A;//总高压预警battery over voltage alarm
			giDisBuf[11] = g_Para.basic.battUV_A;//总低压预警battery under voltage alarm
		
			giDisBuf[12] = g_Para.basic.battUV_P;//总电压 充电截止电压
			giDisBuf[13] = 0;//g_Para.basic.battUV_P;
			giDisBuf[14] = g_Para.basic.battOV_H;//总高压保护battery high voltage protect
			giDisBuf[15] = g_Para.basic.battUV_H;//总低压保护battery lower voltage protect
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UV_EOD_L1, (s16 *)giDisBuf, 16);
			
			giDisBuf[0] = g_Para.basic.cellOV_F;//单体 禁充
			giDisBuf[1] = g_Para.basic.cellOV_P;//单体   充电截止电压
			giDisBuf[2] = g_Para.basic.cellUV_F;//单体 禁放
			giDisBuf[3] = g_Para.basic.battOV_P;//总电压 充电截止电压
		
			giDisBuf[4] = g_Para.basic.cellUnbal;
			giDisBuf[5] = g_Para.basic.moduleUnbal;
			giDisBuf[6] = g_Para.basic.FLOAT_VOLT;
			giDisBuf[7] = g_Para.basic.EQUAL_VOLT;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_CELL_OVER, (s16 *)giDisBuf, 8);
		break;

		case BTN_DUG_VOLT_PAGE_DOWN:
		case BTN_DUG_CURR_PAGE_UP:	
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_TEMP;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
			giDisBuf[0] = g_Para.basic.OVER_TEMP_START_FUN_C;
			giDisBuf[1] = g_Para.basic.OVER_TEMP_C;
			giDisBuf[2] = g_Para.basic.OVER_TEMP_P_C;
			giDisBuf[3] = g_Para.basic.UNDER_TEMP_C;
		
			giDisBuf[4] = g_Para.basic.UNDER_TEMP_P_C;
			giDisBuf[5] = g_Para.basic.OVER_TEMP_START_FUN_DC;
			giDisBuf[6] = g_Para.basic.OVER_TEMP_DC;
			giDisBuf[7] = g_Para.basic.OVER_TEMP_P_DC;
		
			giDisBuf[8] = g_Para.basic.UNDER_TEMP_DC;
			giDisBuf[9] = g_Para.basic.UNDER_TEMP_P_DC;
			giDisBuf[10] = g_Para.basic.POW_CONN_TEMP_F;
			giDisBuf[11] = g_Para.basic.POW_CONN_TEMP_P;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_START_FUN_C, (s16 *)giDisBuf, 12);
			break;
		case BTN_DUG_TEMP_PAGE_DOWN:
		case BTN_DUG_OTHER_PAGE_UP:	
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_CURR;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);
		
			giDisBuf[0] = g_Para.basic.battOV_F;//总过压禁充，充电电压限制
			giDisBuf[1] = g_Para.basic.CURR_LIMIT_C;
			giDisBuf[2] = g_Para.basic.OVER_CURR_C;
			giDisBuf[3] = g_Para.basic.OVER_CURR_P1_C;
			giDisBuf[4] = g_Para.basic.OVER_CURR_P2_C;
			giDisBuf[5] = g_Para.basic.OVER_CURR_P3_C;
		
			giDisBuf[6]  = g_Para.basic.battUV_F;//总欠压禁放，放电电压限制
			giDisBuf[7]  = g_Para.basic.CURR_LIMIT_DC;
			giDisBuf[8]  = g_Para.basic.OVER_CURR_DC;
			giDisBuf[9]  = g_Para.basic.OVER_CURR_P1_DC;
			giDisBuf[10] = g_Para.basic.OVER_CURR_P2_DC;
			giDisBuf[11] = g_Para.basic.OVER_CURR_P3_DC;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_LIMIT_C, (s16 *)giDisBuf, 12);
			break;
		case BTN_DUG_CURR_PAGE_DOWN:
		case BTN_DUG_OTHER_PAGE2_UP:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_OTHER;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);

			giDisBuf[0] = g_Para.basic.RS485_RATE;
			giDisBuf[1] = g_Para.basic.CAN_RATE;
			giDisBuf[2] = g_Para.basic.CellNum;
			giDisBuf[3] = g_Para.basic.CenterLine;
			giDisBuf[4] = g_Para.basic.Hall;
			giDisBuf[5] = g_Para.basic.SOC_TOO_LOW;
			giDisBuf[6] = g_Para.basic.packNum;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_RS485_RATE, (s16 *)giDisBuf, 7);
			break;
		case BTN_DUG_OTHER_PAGE_DOWN:
		case BTN_DUG_OTHER_PAGE3_UP:
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_OTHER2;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);

			giDisBuf[0] = g_Para.basic.FuseTempHAlm;
			giDisBuf[1] = g_Para.basic.canProtocol;
			giDisBuf[2] = g_Para.basic.RS485_Stop_Bits;	 //停止位
			giDisBuf[3] = g_Para.basic.RS485_Parity;
			giDisBuf[4] = g_Para.basic.CanHallEn;
			giDisBuf[5] = g_Para.basic.breakerPointEn;
			giDisBuf[6] = g_Para.basic.InsMonitorEn;
			
			
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_FUSE_TEMP_H, (s16 *)giDisBuf, 7);
			break;
		case BTN_DUG_OTHER_PAGE2_DOWN:	
			g_TouchCtx.SetCurrentPageNum = SCR_DEBUG_PARA_OTHER3;
			//翻页
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);

			giDisBuf[0] = g_Para.basic.EpoStatus;
			giDisBuf[1] = g_Para.basic.PcsConsumeP_Manual;
			giDisBuf[2] = g_Para.basic.PackVoltDiffCheckEn;
			giDisBuf[3] = g_Para.basic.H2_Concentration_A;
			giDisBuf[4] = g_Para.basic.H2_Concentration_P;
		    giDisBuf[5] = g_Para.basic.H2MonitorEn;
			giDisBuf[6] = g_Para.basic.Current_Device;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_EPO_SIGNAL_STATUS, (s16 *)giDisBuf, 6);
			break;		
		case BTN_DUG_CLR_DEL_ALM:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				fnDeleteHistory();//清除历史记录
			}	
			break;
		case BTN_DUG_CLR_FACT_SET:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				InitFactSetPara();//恢复出厂设置
			}	
			break;
		case BTN_DUG_CLR_ENETGY:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));	
			GetSetValue = Big2Small(BigValue);
			if(GetSetValue)
			{
				g_Data.Sys.ChgCntToday = 0;
				g_Data.Sys.DisCntToday = 0;
				g_Data.Sys.ChgPowerToday = 0;
				g_Data.Sys.DisPowerToday = 0;
				
				g_Data.Sys.ChgCntTotal = 0;
				g_Data.Sys.DisCntTotal = 0;
				g_Data.Sys.ChgPowerTotal = 0;
				g_Data.Sys.DisPowerTotal = 0;
				
				//数据保存一次
				g_Data.Flags.EnergyDataChg = 1;
			}	
			break;			
			
		//校准参数
		case BTN_DUG_ADJ_VOLT_POS:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_VOLT_POS].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_VOLT_POS].Max))
			{
				if(GetSetValue != g_Para.adj.VOLT_POS)
				{
					g_Para.adj.VOLT_POS = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.VOLT_POS, sizeof(g_Para.adj.VOLT_POS));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.VOLT_POS;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_VOLT_POS, (s16 *)giDisBuf, 1);
			}
			break;
		case BTN_DUG_ADJ_VOLT_NEG:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_VOLT_NEG].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_VOLT_NEG].Max))
			{
				if(GetSetValue != g_Para.adj.VOLT_NEG)
				{
					g_Para.adj.VOLT_NEG = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.VOLT_NEG, sizeof(g_Para.adj.VOLT_NEG));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.VOLT_NEG;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_VOLT_NEG, (s16 *)giDisBuf, 1);
			}
			break;
		case BTN_DUG_ADJ_CHGCURR_POS:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_CHG_CURR_POS].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_CHG_CURR_POS].Max))
			{
				if(GetSetValue != g_Para.adj.CHGCURR_POS)
				{
					g_Para.adj.CHGCURR_POS = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.CHGCURR_POS, sizeof(g_Para.adj.CHGCURR_POS));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.CHGCURR_POS;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_CHGCURR_POS, (s16 *)giDisBuf, 1);				
			}
			break;
		case BTN_DUG_ADJ_CHGCURR_NEG:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_CHG_CURR_NEG].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_CHG_CURR_NEG].Max))
			{
				if(GetSetValue != g_Para.adj.CHGCURR_NEG)
				{
					g_Para.adj.CHGCURR_NEG = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.CHGCURR_NEG, sizeof(g_Para.adj.CHGCURR_NEG));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.CHGCURR_NEG;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_CHGCURR_NEG, (s16 *)giDisBuf, 1);	
			}
		break;	
		case BTN_DUG_ADJ_DISCHGCURR_POS:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_DISCHG_CURR_POS].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_DISCHG_CURR_POS].Max))
			{
				if(GetSetValue != g_Para.adj.DISCHGCURR_POS)
				{
					g_Para.adj.DISCHGCURR_POS = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.DISCHGCURR_POS, sizeof(g_Para.adj.DISCHGCURR_POS));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.DISCHGCURR_POS;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_DISCHGCURR_POS, (s16 *)giDisBuf, 1);
			}
		break;
		case BTN_DUG_ADJ_DISCHGCURR_NEG:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_DISCHG_CURR_NEG].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_DISCHG_CURR_NEG].Max))
			{
				if(GetSetValue != g_Para.adj.DISCHGCURR_NEG)
				{
					g_Para.adj.DISCHGCURR_NEG = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.DISCHGCURR_NEG, sizeof(g_Para.adj.DISCHGCURR_NEG));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.DISCHGCURR_NEG;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_DISCHGCURR_NEG, (s16 *)giDisBuf, 1);
			}
		break;
		case BTN_DUG_ADJ_CURR_ZERO_POS:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_CURR_ZERO_POS].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_CURR_ZERO_POS].Max))
			{
				if(GetSetValue != g_Para.adj.CURR_ZERO_POS)
				{
					g_Para.adj.CURR_ZERO_POS = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.CURR_ZERO_POS, sizeof(g_Para.adj.CURR_ZERO_POS));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.CURR_ZERO_POS;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_CURR_ZERO_POS, (s16 *)giDisBuf, 1);
			}
		break;
		case BTN_DUG_ADJ_CURR_ZERO_NEG:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_CURR_ZERO_NEG].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_CURR_ZERO_NEG].Max))
			{
				if(GetSetValue != g_Para.adj.CURR_ZERO_NEG)
				{
					g_Para.adj.CURR_ZERO_NEG = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.CURR_ZERO_NEG, sizeof(g_Para.adj.CURR_ZERO_NEG));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.CURR_ZERO_NEG;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_CURR_ZERO_NEG, (s16 *)giDisBuf, 1);
			}
		break;			
		case BTN_DUG_ADJ_TEMP1:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_TEMP1].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_TEMP1].Max))
			{
				if(GetSetValue != g_Para.adj.TEMP1)
				{
					g_Para.adj.TEMP1 = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.TEMP1, sizeof(g_Para.adj.TEMP1));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.TEMP1;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_TEMP1, (s16 *)giDisBuf, 1);
			}
		break;
		case BTN_DUG_ADJ_TEMP2:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= AdjMinMax[PARA_ADJ_TEMP2].Min)  && (GetSetValue <= AdjMinMax[PARA_ADJ_TEMP2].Max))
			{
				if(GetSetValue != g_Para.adj.TEMP2)
				{
					g_Para.adj.TEMP2 = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.TEMP2, sizeof(g_Para.adj.TEMP2));	
				}
			}else
			{
				giDisBuf[0] = g_Para.adj.TEMP2;
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_TEMP2, (s16 *)giDisBuf, 1);
			}
		break;
		case BTN_DUG_ADJ_VOLT_POS_GND:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= AdjMinMax[VOLT_POS_GND].Min)  && (GetSetValue <= AdjMinMax[VOLT_POS_GND].Max))
//			{
//				if(GetSetValue != g_Para.adj.VOLT_POS_GND)
//				{
//					g_Para.adj.VOLT_POS_GND = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.VOLT_POS_GND, sizeof(g_Para.adj.VOLT_POS_GND));	
//				}
//			}else
//			{
//				giDisBuf[0] = g_Para.adj.VOLT_POS_GND;
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_POS_GND, (s16 *)giDisBuf, 1);
//			}
		break;
		case BTN_DUG_ADJ_VOLT_NEG_GND:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= AdjMinMax[VOLT_NEG_GND].Min)  && (GetSetValue <= AdjMinMax[VOLT_NEG_GND].Max))
//			{
//				if(GetSetValue != g_Para.adj.VOLT_NEG_GND)
//				{
//					g_Para.adj.VOLT_NEG_GND = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para.adj, &g_Para.adj.VOLT_NEG_GND, sizeof(g_Para.adj.VOLT_NEG_GND));	
//				}
//			}else
//			{
//				giDisBuf[0] = g_Para.adj.VOLT_NEG_GND;
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_NEG_GND, (s16 *)giDisBuf, 1);
//			}
		break;
		case BTN_DUG_ADJ_INIT_SOC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if(Between(GetSetValue, 100, 0))
			{
				g_Data.Sys.SocPos = GetSetValue;
			}
		break;	
		case BTN_DUG_ADJ_INIT_SOH:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if(Between(GetSetValue, 100, 0))
			{
				g_Data.Sys.SohPos = GetSetValue;
			}
		break;
		case BTN_DUG_ADJ_BAT_AH:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BAT_AH].Min)  && (GetSetValue <= ParaMinMax[PARAM_BAT_AH].Max))
			{
				if(GetSetValue != g_Para.basic.BAT_AH)
				{
					g_Para.basic.BAT_AH = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BAT_AH, sizeof(g_Para.basic.BAT_AH));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_BAT_AH, &g_Para.basic.BAT_AH, 1);
			}
			
			if(g_Para.basic.BAT_AH == 280)
			{
				DealChgCurrPara(5);
				DealDisCurrPara(5);
				g_Para.basic.BAT_KWH = 2150;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BAT_KWH, sizeof(g_Para.basic.BAT_KWH));
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_BAT_WH, &g_Para.basic.BAT_KWH, 1);
			}else if(g_Para.basic.BAT_AH == 314){				
				DealChgCurrPara(6);
				DealDisCurrPara(6);
				g_Para.basic.BAT_KWH = 2400;
				AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BAT_KWH, sizeof(g_Para.basic.BAT_KWH));
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_BAT_WH, &g_Para.basic.BAT_KWH, 1);
			}
		break;
		case BTN_DUG_ADJ_BAT_WH:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BAT_KWH].Min)  && (GetSetValue <= ParaMinMax[PARAM_BAT_KWH].Max))
			{
				if(GetSetValue != g_Para.basic.BAT_KWH)
				{
					g_Para.basic.BAT_KWH = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BAT_KWH, sizeof(g_Para.basic.BAT_KWH));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_BAT_WH, &g_Para.basic.BAT_KWH, 1);
			}
		break;
		case BTN_DUG_CURR_EOD_L1:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CURR_EOD_L1].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_EOD_L1].Max))
//			{
//				if(GetSetValue != g_Para.basic.CURR_EOD_L1)
//				{
//					g_Para.basic.CURR_EOD_L1 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_EOD_L1, sizeof(g_Para.basic.CURR_EOD_L1));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_EOD_L1, &g_Para.basic.CURR_EOD_L1, 1);
//			}
		break;		
		case BTN_DUG_CURR_EOD_L2:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CURR_EOD_L2].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_EOD_L2].Max))
//			{
//				if(GetSetValue != g_Para.basic.CURR_EOD_L2)
//				{
//					g_Para.basic.CURR_EOD_L2 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_EOD_L2, sizeof(g_Para.basic.CURR_EOD_L2));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_EOD_L2, &g_Para.basic.CURR_EOD_L2, 1);
//			}
		break;		
		case BTN_DUG_CURR_EOD_L3:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CURR_EOD_L3].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_EOD_L3].Max))
//			{
//				if(GetSetValue != g_Para.basic.CURR_EOD_L3)
//				{
//					g_Para.basic.CURR_EOD_L3 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_EOD_L3, sizeof(g_Para.basic.CURR_EOD_L3));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_EOD_L3, &g_Para.basic.CURR_EOD_L3, 1);
//			}
		break;		
		case BTN_DUG_CURR_EOD_L4:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CURR_EOD_L4].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_EOD_L4].Max))
//			{
//				if(GetSetValue != g_Para.basic.CURR_EOD_L4)
//				{
//					g_Para.basic.CURR_EOD_L4 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_EOD_L4, sizeof(g_Para.basic.CURR_EOD_L4));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_EOD_L4, &g_Para.basic.CURR_EOD_L4, 1);
//			}
			break;
		case BTN_DUG_CELL_UV_EOD_L1:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_F].Max))
//			{
//				if(GetSetValue != g_Para.basic.cellUV_F)
//				{
//					g_Para.basic.cellUV_F = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellUV_F, sizeof(g_Para.basic.cellUV_F));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UV_EOD_L1, &g_Para.basic.cellUV_F, 1);
//			}
			break;			
		case BTN_DUG_CELL_UV_EOD_L2:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_EOD_L2].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_EOD_L2].Max))
//			{
//				if(GetSetValue != g_Para.basic.CELL_UV_EOD_L2)
//				{
//					g_Para.basic.CELL_UV_EOD_L2 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CELL_UV_EOD_L2, sizeof(g_Para.basic.CELL_UV_EOD_L2));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UV_EOD_L2, &g_Para.basic.CELL_UV_EOD_L2, 1);
//			}
		break;
		case BTN_DUG_CELL_UV_EOD_L3:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_EOD_L3].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_EOD_L3].Max))
//			{
//				if(GetSetValue != g_Para.basic.CELL_UV_EOD_L3)
//				{
//					g_Para.basic.CELL_UV_EOD_L3 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CELL_UV_EOD_L3, sizeof(g_Para.basic.CELL_UV_EOD_L3));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UV_EOD_L3, &g_Para.basic.CELL_UV_EOD_L3, 1);
//			}
		break;
		case BTN_DUG_CELL_UV_EOD_L4:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_EOD_L4].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_EOD_L4].Max))
//			{
//				if(GetSetValue != g_Para.basic.CELL_UV_EOD_L4)
//				{
//					g_Para.basic.CELL_UV_EOD_L4 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CELL_UV_EOD_L4, sizeof(g_Para.basic.CELL_UV_EOD_L4));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UV_EOD_L4, &g_Para.basic.CELL_UV_EOD_L4, 1);
//			}
		break;
		case BTN_DUG_CELL_UP_EOD_L1://单体欠压保护 放电截止电压
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_P].Max)
				&&(GetSetValue < g_Para.basic.cellUV_F)&&(GetSetValue > g_Para.basic.cellUV_H))
			{
				if(GetSetValue != g_Para.basic.cellUV_P)
				{
					g_Para.basic.cellUV_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellUV_P, sizeof(g_Para.basic.cellUV_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UP_EOD_L1, &g_Para.basic.cellUV_P, 1);
			}
			break;			
		case BTN_DUG_CELL_UP_EOD_L2:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_CELL_UP_EOD_L2].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UP_EOD_L2].Max))
//			{
//				if(GetSetValue != g_Para.basic.CELL_UP_EOD_L2)
//				{
//					g_Para.basic.CELL_UP_EOD_L2 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CELL_UP_EOD_L2, sizeof(g_Para.basic.CELL_UP_EOD_L2));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UP_EOD_L2, &g_Para.basic.CELL_UP_EOD_L2, 1);
//			}
			break;	
		case BTN_DUG_CELL_UP_EOD_L3://单体高压保护
			memcpy((u8*)&BigValue, (u8*)&buf[length], sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_OV_H].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_OV_H].Max)
				&&(GetSetValue > g_Para.basic.cellOV_F)&&(GetSetValue > g_Para.basic.cellOV_P))
			{
				if(GetSetValue != g_Para.basic.cellOV_H)
				{
					g_Para.basic.cellOV_H = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellOV_H, sizeof(g_Para.basic.cellOV_H));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UP_EOD_L3, &g_Para.basic.cellOV_H, 1);
			}
			break;	
		case BTN_DUG_CELL_UP_EOD_L4://单体低压保护
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_H].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_H].Max)
				&&(GetSetValue < g_Para.basic.cellUV_F)&&(GetSetValue < g_Para.basic.cellUV_P))
			{
				if(GetSetValue != g_Para.basic.cellUV_H)
				{
					g_Para.basic.cellUV_H = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellUV_H, sizeof(g_Para.basic.cellUV_H));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CELL_UP_EOD_L4, &g_Para.basic.cellUV_H, 1);
			}
			break;	
		case BTN_DUG_BATT_UV_EOD_L1://总电压欠压禁放
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_F].Max))
//			{
//				if(GetSetValue != g_Para.basic.battUV_F)
//				{
//					g_Para.basic.battUV_F = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battUV_F, sizeof(g_Para.basic.battUV_F));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UV_EOD_L1, &g_Para.basic.battUV_F, 1);
//			}
			break;			
		case BTN_DUG_BATT_UV_EOD_L2:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_EOD_L2].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_EOD_L2].Max))
//			{
//				if(GetSetValue != g_Para.basic.BATT_UV_EOD_L2)
//				{
//					g_Para.basic.BATT_UV_EOD_L2 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BATT_UV_EOD_L2, sizeof(g_Para.basic.BATT_UV_EOD_L2));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UV_EOD_L2, &g_Para.basic.BATT_UV_EOD_L2, 1);
//			}
			break;
		case BTN_DUG_BATT_UV_EOD_L3://总电压高压预警
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_OV_A].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_OV_A].Max))
			{
				if(GetSetValue != g_Para.basic.battOV_A)
				{
					g_Para.basic.battOV_A = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battOV_A, sizeof(g_Para.basic.battOV_A));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UV_EOD_L3, &g_Para.basic.battOV_A, 1);
			}
			break;
		case BTN_DUG_BATT_UV_EOD_L4://总电压低压预警
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_A].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_A].Max))
			{
				if(GetSetValue != g_Para.basic.battUV_A)
				{
					g_Para.basic.battUV_A = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battUV_A, sizeof(g_Para.basic.battUV_A));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UV_EOD_L4, &g_Para.basic.battUV_A, 1);
			}
			break;
		case BTN_DUG_BATT_UP_EOD_L1:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_P].Max)
				&&(GetSetValue < g_Para.basic.battUV_F)&&(GetSetValue > g_Para.basic.battUV_H))
			{
				if(GetSetValue != g_Para.basic.battUV_P)
				{
					g_Para.basic.battUV_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battUV_P, sizeof(g_Para.basic.battUV_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UP_EOD_L1, &g_Para.basic.battUV_P, 1);
			}
		break;
		case BTN_DUG_BATT_UP_EOD_L2:
//			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
//			GetSetValue = Big2Small(BigValue);
//			if((GetSetValue >= ParaMinMax[PARAM_BATT_UP_EOD_L2].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UP_EOD_L2].Max))
//			{
//				if(GetSetValue != g_Para.basic.BATT_UP_EOD_L2)
//				{
//					g_Para.basic.BATT_UP_EOD_L2 = GetSetValue;
//					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.BATT_UP_EOD_L2, sizeof(g_Para.basic.BATT_UP_EOD_L2));
//				}
//			}else
//			{
//				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UP_EOD_L2, &g_Para.basic.BATT_UP_EOD_L2, 1);
//			}
		break;
		case BTN_DUG_BATT_UP_EOD_L3: //总高压保护battery high voltage protect
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_OV_H].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_OV_H].Max)
				&&(GetSetValue > g_Para.basic.battOV_F)&&(GetSetValue > g_Para.basic.battOV_P))
			{
				if(GetSetValue != g_Para.basic.battOV_H)
				{
					g_Para.basic.battOV_H = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battOV_H, sizeof(g_Para.basic.battOV_H));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UP_EOD_L3, &g_Para.basic.battOV_H, 1);
			}
			break;
		case BTN_DUG_BATT_UP_EOD_L4: //总低压保护battery lower voltage protect
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_H].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_H].Max)
				&&(GetSetValue < g_Para.basic.battUV_F)&&(GetSetValue < g_Para.basic.battUV_P))
			{
				if(GetSetValue != g_Para.basic.battUV_H)
				{
					g_Para.basic.battUV_H = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battUV_H, sizeof(g_Para.basic.battUV_H));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BATT_UP_EOD_L4, &g_Para.basic.battUV_H, 1);
			}
			break;
		case BTN_DUG_VOLT_CELL_OVER://单体过压禁充，用于跟ups发送充电需求
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_OV_F].Min) && (GetSetValue <= ParaMinMax[PARAM_CELL_OV_F].Max)
				&&(GetSetValue < g_Para.basic.cellOV_P) && (GetSetValue < g_Para.basic.cellOV_H))
			{
				if(GetSetValue != g_Para.basic.cellOV_F)
				{
					g_Para.basic.cellOV_F = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellOV_F, sizeof(g_Para.basic.cellOV_F));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_CELL_OVER, &g_Para.basic.cellOV_F, 1);
			}
			break;
		case BTN_DUG_VOLT_CELL_OVER_P://单体过压保护，充电截止单体电压
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_OV_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_OV_P].Max)
				&&(GetSetValue > g_Para.basic.cellOV_F)&&(GetSetValue < g_Para.basic.cellOV_H))
			{
				if(GetSetValue != g_Para.basic.cellOV_P)
				{
					g_Para.basic.cellOV_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellOV_P, sizeof(g_Para.basic.cellOV_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_CELL_OVER_P, &g_Para.basic.cellOV_P, 1);
			}
		break;	
		case BTN_DUG_VOLT_BAT_OVER://单体  禁充
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_UV_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UV_F].Max)
				&&(GetSetValue > g_Para.basic.cellUV_P)&&(GetSetValue > g_Para.basic.cellUV_H))
			{
				if(GetSetValue != g_Para.basic.cellUV_F)
				{
					g_Para.basic.cellUV_F = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellUV_F, sizeof(g_Para.basic.cellUV_F));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_BAT_OVER, &g_Para.basic.cellUV_F, 1);
			}
			break;		
		case BTN_DUG_VOLT_BAT_OVER_P://总电压 充电截止电压
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_OV_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_OV_P].Max)
				&&(GetSetValue > g_Para.basic.battOV_F)&&(GetSetValue < g_Para.basic.battOV_H))
			{
				if(GetSetValue != g_Para.basic.battOV_P)
				{
					g_Para.basic.battOV_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battOV_P, sizeof(g_Para.basic.battOV_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_BAT_OVER_P, &g_Para.basic.battOV_P, 1);
			}
			break;	
		case BTN_DUG_VOLT_UNBALANCE1:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CELL_UNBAL].Min)  && (GetSetValue <= ParaMinMax[PARAM_CELL_UNBAL].Max))
			{
				if(GetSetValue != g_Para.basic.cellUnbal)
				{
					g_Para.basic.cellUnbal = GetSetValue;
				////	AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.cellUnbal, sizeof(g_Para.basic.cellUnbal));
					//下发设置
					g_Data.Flags.OverTempStartFan[0] = 1;
					g_Data.Flags.OverTempStartFan[1] = 1;
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_UNBALANCE1, &g_Para.basic.cellUnbal, 1);
			}
			break;		
		case BTN_DUG_VOLT_UNBALANCE2:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_MODULE_UNBAL].Min)  && (GetSetValue <= ParaMinMax[PARAM_MODULE_UNBAL].Max))
			{
				if(GetSetValue != g_Para.basic.moduleUnbal)
				{
					g_Para.basic.moduleUnbal = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.moduleUnbal, sizeof(g_Para.basic.moduleUnbal));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_UNBALANCE2, &g_Para.basic.moduleUnbal, 1);
			}
			break;
		case BTN_DUG_VOLT_FLOAT:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_FLOAT_VOLT].Min)  && (GetSetValue <= ParaMinMax[PARAM_FLOAT_VOLT].Max))
			{
				if(GetSetValue != g_Para.basic.FLOAT_VOLT)
				{
					g_Para.basic.FLOAT_VOLT = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.FLOAT_VOLT, sizeof(g_Para.basic.FLOAT_VOLT));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_FLOAT, &g_Para.basic.FLOAT_VOLT, 1);
			}
		break;	
		case BTN_DUG_VOLT_EQUAL:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_EQUAL_VOLT].Min)  && (GetSetValue <= ParaMinMax[PARAM_EQUAL_VOLT].Max))
			{
				if(GetSetValue != g_Para.basic.EQUAL_VOLT)
				{
					g_Para.basic.EQUAL_VOLT = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.EQUAL_VOLT, sizeof(g_Para.basic.EQUAL_VOLT));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_EQUAL, &g_Para.basic.EQUAL_VOLT, 1);
			}
		break;
		
		//=======温度参数
		case BTN_DUG_TEMP_START_FUN_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_START_FUN_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_START_FUN_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_START_FUN_C)
				{
					g_Para.basic.OVER_TEMP_START_FUN_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_START_FUN_C, sizeof(g_Para.basic.OVER_TEMP_START_FUN_C));
					//下发设置
					g_Data.Flags.OverTempStartFan[0] = 1;
					g_Data.Flags.OverTempStartFan[1] = 1;
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_START_FUN_C, &g_Para.basic.OVER_TEMP_START_FUN_C, 1);
			}
		break;
		case BTN_DUG_TEMP_OVER_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_C)
				{
					g_Para.basic.OVER_TEMP_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_C, sizeof(g_Para.basic.OVER_TEMP_C));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_OVER_C, &g_Para.basic.OVER_TEMP_C, 1);
			}
		break;	
		case BTN_DUG_TEMP_OVER_P_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_P_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_P_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_P_C)
				{
					g_Para.basic.OVER_TEMP_P_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_P_C, sizeof(g_Para.basic.OVER_TEMP_P_C));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_OVER_P_C, &g_Para.basic.OVER_TEMP_P_C, 1);
			}
		break;
		case BTN_DUG_TEMP_UNDER_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_UNDER_TEMP_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_UNDER_TEMP_C].Max))
			{
				if(GetSetValue != g_Para.basic.UNDER_TEMP_C)
				{
					g_Para.basic.UNDER_TEMP_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.UNDER_TEMP_C, sizeof(g_Para.basic.UNDER_TEMP_C));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_UNDER_C, &g_Para.basic.UNDER_TEMP_C, 1);
			}
		break;		
		case BTN_DUG_TEMP_UNDER_P_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_UNDER_TEMP_P_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_UNDER_TEMP_P_C].Max))
			{
				if(GetSetValue != g_Para.basic.UNDER_TEMP_P_C)
				{
					g_Para.basic.UNDER_TEMP_P_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.UNDER_TEMP_P_C, sizeof(g_Para.basic.UNDER_TEMP_P_C));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_UNDER_P_C, &g_Para.basic.UNDER_TEMP_P_C, 1);
			}
		break;
		case BTN_DUG_TEMP_START_FUN_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_START_FUN_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_START_FUN_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_START_FUN_DC)
				{
					g_Para.basic.OVER_TEMP_START_FUN_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_START_FUN_DC, sizeof(g_Para.basic.OVER_TEMP_START_FUN_DC));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_START_FUN_DC, &g_Para.basic.OVER_TEMP_START_FUN_DC, 1);
			}
		break;
		case BTN_DUG_TEMP_OVER_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_DC)
				{
					g_Para.basic.OVER_TEMP_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_DC, sizeof(g_Para.basic.OVER_TEMP_DC));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_OVER_DC, &g_Para.basic.OVER_TEMP_DC, 1);
			}
		break;
		case BTN_DUG_TEMP_OVER_P_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_TEMP_P_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_TEMP_P_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_TEMP_P_DC)
				{
					g_Para.basic.OVER_TEMP_P_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_TEMP_P_DC, sizeof(g_Para.basic.OVER_TEMP_P_DC));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_OVER_P_DC, &g_Para.basic.OVER_TEMP_P_DC, 1);
			}
		break;		
		case BTN_DUG_TEMP_UNDER_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_UNDER_TEMP_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_UNDER_TEMP_DC].Max))
			{
				if(GetSetValue != g_Para.basic.UNDER_TEMP_DC)
				{
					g_Para.basic.UNDER_TEMP_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.UNDER_TEMP_DC, sizeof(g_Para.basic.UNDER_TEMP_DC));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_UNDER_DC, &g_Para.basic.UNDER_TEMP_DC, 1);
			}
		break;
		case BTN_DUG_TEMP_UNDER_P_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_UNDER_TEMP_P_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_UNDER_TEMP_P_DC].Max))
			{
				if(GetSetValue != g_Para.basic.UNDER_TEMP_P_DC)
				{
					g_Para.basic.UNDER_TEMP_P_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.UNDER_TEMP_P_DC, sizeof(g_Para.basic.UNDER_TEMP_P_DC));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_TEMP_UNDER_P_DC, &g_Para.basic.UNDER_TEMP_P_DC, 1);
			}
		break;		
		case BTN_DUG_POLE_TEMP_F:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_POW_CONN_TEMP_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_POW_CONN_TEMP_F].Max))
			{
				if(GetSetValue != g_Para.basic.POW_CONN_TEMP_F)
				{
					g_Para.basic.POW_CONN_TEMP_F = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.POW_CONN_TEMP_F, sizeof(g_Para.basic.POW_CONN_TEMP_F));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_POLE_TEMP_F, &g_Para.basic.POW_CONN_TEMP_F, 1);
			}
		break;	
		case BTN_DUG_POLE_TEMP_P:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_POW_CONN_TEMP_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_POW_CONN_TEMP_P].Max))
			{
				if(GetSetValue != g_Para.basic.POW_CONN_TEMP_P)
				{
					g_Para.basic.POW_CONN_TEMP_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.POW_CONN_TEMP_P, sizeof(g_Para.basic.POW_CONN_TEMP_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_POLE_TEMP_P, &g_Para.basic.POW_CONN_TEMP_P, 1);
			}
		break;	

		//======电流参数
		case BTN_DUG_VOLT_LIMIT_C://总过压禁充，充电电压限制
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_OV_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_OV_F].Max)
				&&(GetSetValue < g_Para.basic.battOV_P)&&(GetSetValue < g_Para.basic.battOV_H))
			{
				if(GetSetValue != g_Para.basic.battOV_F)
				{
					g_Para.basic.battOV_F = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battOV_F, sizeof(g_Para.basic.battOV_F));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_LIMIT_C, &g_Para.basic.battOV_F, 1);
			}
			break;
		case BTN_DUG_CURR_LIMIT_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CURR_LIMIT_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_LIMIT_C].Max))
			{
				if(GetSetValue != g_Para.basic.CURR_LIMIT_C)
				{
					g_Para.basic.CURR_LIMIT_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_LIMIT_C, sizeof(g_Para.basic.CURR_LIMIT_C));
				}
			}
			DealChgCurrPara(g_Para.basic.CURR_LIMIT_C);
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_LIMIT_C, &g_Para.basic.CURR_LIMIT_C, 1);
		break;
		case BTN_DUG_CURR_OVER_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_C)
				{
					g_Para.basic.OVER_CURR_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_C, sizeof(g_Para.basic.OVER_CURR_C));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_C, &g_Para.basic.OVER_CURR_C, 1);
		break;
		case BTN_DUG_CURR_OVER_P1_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P1_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P1_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P1_C)
				{
					g_Para.basic.OVER_CURR_P1_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P1_C, sizeof(g_Para.basic.OVER_CURR_P1_C));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P1_C, &g_Para.basic.OVER_CURR_P1_C, 1);
		break;	
		case BTN_DUG_CURR_OVER_P2_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P2_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P2_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P2_C)
				{
					g_Para.basic.OVER_CURR_P2_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P2_C, sizeof(g_Para.basic.OVER_CURR_P2_C));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P2_C, &g_Para.basic.OVER_CURR_P2_C, 1);
		break;	
		case BTN_DUG_CURR_OVER_P3_C:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P3_C].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P3_C].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P3_C)
				{
					g_Para.basic.OVER_CURR_P3_C = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P3_C, sizeof(g_Para.basic.OVER_CURR_P3_C));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P3_C, &g_Para.basic.OVER_CURR_P3_C, 1);
		break;	
		case BTN_DUG_VOLT_LIMIT_DC://总欠压禁放，放电电压限制
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BATT_UV_F].Min)  && (GetSetValue <= ParaMinMax[PARAM_BATT_UV_F].Max)
				&&(GetSetValue > g_Para.basic.battUV_P)&&(GetSetValue > g_Para.basic.battUV_H))
			{
				if(GetSetValue != g_Para.basic.battUV_F)
				{
					g_Para.basic.battUV_F = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.battUV_F, sizeof(g_Para.basic.battUV_F));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_VOLT_LIMIT_DC, &g_Para.basic.battUV_F, 1);
			}
			break;
		case BTN_DUG_CURR_LIMIT_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CURR_LIMIT_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURR_LIMIT_DC].Max))
			{
				if(GetSetValue != g_Para.basic.CURR_LIMIT_DC)
				{
					g_Para.basic.CURR_LIMIT_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CURR_LIMIT_DC, sizeof(g_Para.basic.CURR_LIMIT_DC));
				}
			}
			DealDisCurrPara(g_Para.basic.CURR_LIMIT_DC);
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_LIMIT_DC, &g_Para.basic.CURR_LIMIT_DC, 1);
		break;
		case BTN_DUG_CURR_OVER_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_DC)
				{
					g_Para.basic.OVER_CURR_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_DC, sizeof(g_Para.basic.OVER_CURR_DC));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_DC, &g_Para.basic.OVER_CURR_DC, 1);
		break;
		case BTN_DUG_CURR_OVER_P1_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P1_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P1_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P1_DC)
				{
					g_Para.basic.OVER_CURR_P1_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P1_DC, sizeof(g_Para.basic.OVER_CURR_P1_DC));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P1_DC, &g_Para.basic.OVER_CURR_P1_DC, 1);
		break;		
		case BTN_DUG_CURR_OVER_P2_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P2_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P2_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P2_DC)
				{
					g_Para.basic.OVER_CURR_P2_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P2_DC, sizeof(g_Para.basic.OVER_CURR_P2_DC));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P2_DC, &g_Para.basic.OVER_CURR_P2_DC, 1);
		break;
		case BTN_DUG_CURR_OVER_P3_DC:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_OVER_CURR_P3_DC].Min)  && (GetSetValue <= ParaMinMax[PARAM_OVER_CURR_P3_DC].Max))
			{
				if(GetSetValue != g_Para.basic.OVER_CURR_P3_DC)
				{
					g_Para.basic.OVER_CURR_P3_DC = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.OVER_CURR_P3_DC, sizeof(g_Para.basic.OVER_CURR_P3_DC));
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CURR_OVER_P3_DC, &g_Para.basic.OVER_CURR_P3_DC, 1);
		break;
		//====其他参数
		case BTN_DUG_OTHER_RS485_RATE:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_RS485_RATE].Min)  && (GetSetValue <= ParaMinMax[PARAM_RS485_RATE].Max))
			{
				if(GetSetValue != g_Para.basic.RS485_RATE)
				{
					g_Para.basic.RS485_RATE = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.RS485_RATE, sizeof(g_Para.basic.RS485_RATE));
					USART2_Init(g_Para.basic.RS485_RATE, g_Para.basic.RS485_Parity, g_Para.basic.RS485_Stop_Bits);
					MODBUS_InitData();
				}
			}
			WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_OTHER_RS485_RATE, &g_Para.basic.RS485_RATE, 1);
		break;	
		case BTN_DUG_OTHER_CAN_RATE:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CAN_RATE].Min)  && (GetSetValue <= ParaMinMax[PARAM_CAN_RATE].Max))
			{
				if(GetSetValue != g_Para.basic.CAN_RATE)
				{
					g_Para.basic.CAN_RATE = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CAN_RATE, sizeof(g_Para.basic.CAN_RATE));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_OTHER_CAN_RATE, &g_Para.basic.CAN_RATE, 1);
			}
		break;
		case BTN_DUG_OTHER_CELL_NUM:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_PACK_CELL_NUM].Min)  && (GetSetValue <= ParaMinMax[PARAM_PACK_CELL_NUM].Max))
			{
				if(GetSetValue != g_Para.basic.CellNum)
				{
					g_Para.basic.CellNum = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CellNum, sizeof(g_Para.basic.CellNum));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_OTHER_CELL_NUM, &g_Para.basic.CellNum, 1);
			}
		break;
		case BTN_DUG_OTHER_CENTER_LINE:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CENTER_LINE].Min)  && (GetSetValue <= ParaMinMax[PARAM_CENTER_LINE].Max))
			{
				if(GetSetValue != g_Para.basic.CenterLine)
				{
					g_Para.basic.CenterLine = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CenterLine, sizeof(g_Para.basic.CenterLine));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_OTHER_CENTER_LINE, &g_Para.basic.CenterLine, 1);
			}
			
//			if(g_Para.basic.CenterLine)
//			{
//				g_Data.Sys.Can2CommUps = 1;
//				g_Data.Sys.Can2CommPcs = 0;
//			}else{
 //				g_Data.Sys.Can2CommPcs = 1;
//				g_Data.Sys.Can2CommUps = 0;
//			}
		break;
		case LAB_DUG_OTHER_HALL:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_HALL_RANGE].Min)  && (GetSetValue <= ParaMinMax[PARAM_HALL_RANGE].Max))
			{
				if(GetSetValue != g_Para.basic.Hall)
				{
					g_Para.basic.Hall = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.Hall, sizeof(g_Para.basic.Hall));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, BTN_DUG_OTHER_HALL, &g_Para.basic.Hall, 1);
			}

		break;			
		case BTN_DUG_OTHER_SOC_TOO_LOW:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_SOC_TOO_LOW].Min)  && (GetSetValue <= ParaMinMax[PARAM_SOC_TOO_LOW].Max))
			{
				if(GetSetValue != g_Para.basic.SOC_TOO_LOW)
				{
					g_Para.basic.SOC_TOO_LOW = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.SOC_TOO_LOW, sizeof(g_Para.basic.SOC_TOO_LOW));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_SOC_TOO_LOW, &g_Para.basic.SOC_TOO_LOW, 1);
			}

		break;	
		case BTN_DUG_OTHER_BSU_NUM:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_PACK_NUM].Min)  && (GetSetValue <= ParaMinMax[PARAM_PACK_NUM].Max))
			{
				if(GetSetValue != g_Para.basic.packNum)
				{
					g_Para.basic.packNum = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.packNum, sizeof(g_Para.basic.packNum));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_BSU_NUM, &g_Para.basic.packNum, 1);
			}
		break;				
		case BTN_DUG_OTHER_FUSE_TEMP_H:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_FUSE_TEMP_H_ALM].Min)  && (GetSetValue <= ParaMinMax[PARAM_FUSE_TEMP_H_ALM].Max))
			{
				if(GetSetValue != g_Para.basic.FuseTempHAlm)
				{
					g_Para.basic.FuseTempHAlm = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.FuseTempHAlm, sizeof(g_Para.basic.FuseTempHAlm));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_FUSE_TEMP_H, &g_Para.basic.FuseTempHAlm, 1);
			}
		break;
		case BTN_DUG_CAN_PROTOCOL:
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CAN_PROTOCOL].Min)  && (GetSetValue <= ParaMinMax[PARAM_CAN_PROTOCOL].Max))
			{
				if(GetSetValue != g_Para.basic.canProtocol)
				{
					g_Para.basic.canProtocol = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.canProtocol, sizeof(g_Para.basic.canProtocol));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CAN_PROTOCOL, &g_Para.basic.canProtocol, 1);
			}
		break;
		case BTN_DUG_OTHER_PARITY:			
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_PARITY].Min)  && (GetSetValue <= ParaMinMax[PARAM_PARITY].Max))
			{
				if(GetSetValue != g_Para.basic.RS485_Parity)
				{
					g_Para.basic.RS485_Parity = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.RS485_Parity, sizeof(g_Para.basic.RS485_Parity));
					USART2_Init(g_Para.basic.RS485_RATE, g_Para.basic.RS485_Parity, g_Para.basic.RS485_Stop_Bits);
					MODBUS_InitData();
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_PARITY, &g_Para.basic.RS485_Parity, 1);
			}
		break;	
			
		case BTN_DUG_OTHER_STOP_BITS:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_STOP_BITS].Min)  && (GetSetValue <= ParaMinMax[PARAM_STOP_BITS].Max))
			{
				if(GetSetValue != g_Para.basic.RS485_Stop_Bits)
				{
					g_Para.basic.RS485_Stop_Bits = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.RS485_Stop_Bits, sizeof(g_Para.basic.RS485_Stop_Bits));
					USART2_Init(g_Para.basic.RS485_RATE, g_Para.basic.RS485_Parity, g_Para.basic.RS485_Stop_Bits);
					MODBUS_InitData();
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_OTHER_STOP_BITS, &g_Para.basic.RS485_Stop_Bits, 1);
			}
		break;
		case BTN_DUG_CAN_HALL_ENABLE:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CAN_HALL_EN].Min)  && (GetSetValue <= ParaMinMax[PARAM_CAN_HALL_EN].Max))
			{
				if(GetSetValue != g_Para.basic.CanHallEn)
				{
					g_Para.basic.CanHallEn = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.CanHallEn, sizeof(g_Para.basic.CanHallEn));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_CAN_HALL_ENABLE, &g_Para.basic.CanHallEn, 1);
			}
		break;
		case BTN_DUG_BREAKER_EN:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_BREAKER_POINT_EN].Min)  && (GetSetValue <= ParaMinMax[PARAM_BREAKER_POINT_EN].Max))
			{
				if(GetSetValue != g_Para.basic.breakerPointEn)
				{
					g_Para.basic.breakerPointEn = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.breakerPointEn, sizeof(g_Para.basic.breakerPointEn));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_BREAKER_EN, &g_Para.basic.breakerPointEn, 1);
			}
		break;
		case BTN_DUG_INS_MON_EN:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_INS_MON_EN].Min)  && (GetSetValue <= ParaMinMax[PARAM_INS_MON_EN].Max))
			{
				if(GetSetValue != g_Para.basic.InsMonitorEn)
				{
					g_Para.basic.InsMonitorEn = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.InsMonitorEn, sizeof(g_Para.basic.InsMonitorEn));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_INS_MON_EN, &g_Para.basic.InsMonitorEn, 1);
			}
		break;
		case BTN_EPO_SIGNAL_STATUS:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_EPO_STATUS].Min)  && (GetSetValue <= ParaMinMax[PARAM_EPO_STATUS].Max))
			{
				if(GetSetValue != g_Para.basic.EpoStatus)
				{
					g_Para.basic.EpoStatus = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.EpoStatus, sizeof(g_Para.basic.EpoStatus));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_EPO_SIGNAL_STATUS, (s16*)&g_Para.basic.EpoStatus, 1);
			}
		break;
		case BTN_PCS_CONSUME_POWER:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_PCS_CONSUME_POWER].Min)  && (GetSetValue <= ParaMinMax[PARAM_PCS_CONSUME_POWER].Max))
			{
				if(GetSetValue != g_Para.basic.PcsConsumeP_Manual)
				{
					g_Para.basic.PcsConsumeP_Manual = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.PcsConsumeP_Manual, sizeof(g_Para.basic.PcsConsumeP_Manual));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_PCS_CONSUME_POWER, (s16*)&g_Para.basic.PcsConsumeP_Manual, 1);
			}
		break;
		case BTN_PACK_VOLT_DIFF_CHECK:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_PACK_VOLT_DIFF_CHECK].Min)  && (GetSetValue <= ParaMinMax[PARAM_PACK_VOLT_DIFF_CHECK].Max) && (g_ThirdCtx.SCUPcsOfflineFlg == 1))
			{
				if(GetSetValue != g_Para.basic.PackVoltDiffCheckEn)
				{
					g_Para.basic.PackVoltDiffCheckEn = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.PackVoltDiffCheckEn, sizeof(g_Para.basic.PackVoltDiffCheckEn));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_PACK_VOLT_DIFF_CHECK, (s16*)&g_Para.basic.PackVoltDiffCheckEn, 1);
			}
		break;
		case BTN_H2_CONCENTRA_A:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_H2_CONCENTYA_A].Min)  && (GetSetValue <= ParaMinMax[PARAM_H2_CONCENTYA_A].Max) && (g_ThirdCtx.SCUPcsOfflineFlg == 1))
			{
				if(GetSetValue != g_Para.basic.H2_Concentration_A)
				{
					g_Para.basic.H2_Concentration_A = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.H2_Concentration_A, sizeof(g_Para.basic.H2_Concentration_A));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_H2_CONCENTRA_A, (s16*)&g_Para.basic.H2_Concentration_A, 1);
			}
		break;
		case BTN_H2_CONCENTRA_P:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_H2_CONCENTYA_P].Min)  && (GetSetValue <= ParaMinMax[PARAM_H2_CONCENTYA_P].Max) && (g_ThirdCtx.SCUPcsOfflineFlg == 1))
			{
				if(GetSetValue != g_Para.basic.H2_Concentration_P)
				{
					g_Para.basic.H2_Concentration_P = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.H2_Concentration_P, sizeof(g_Para.basic.H2_Concentration_P));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_H2_CONCENTRA_P, (s16*)&g_Para.basic.H2_Concentration_P, 1);
			}
		break;
		case BTN_H2_MONTIOR_ENABLE:		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_H2_MONITOR_EN].Min)  && (GetSetValue <= ParaMinMax[PARAM_H2_MONITOR_EN].Max))
			{
				if(GetSetValue != g_Para.basic.H2MonitorEn)
				{
					g_Para.basic.H2MonitorEn = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.H2MonitorEn, sizeof(g_Para.basic.H2MonitorEn));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_H2_MONTIOR_ENABLE, (s16*)&g_Para.basic.H2MonitorEn, 1);
			}
		break;
		case BTN_CURRENT_DEVICE: // 当前设备		
			memcpy((u8*)&BigValue,(u8*)&buf[length],sizeof(BigValue));
			GetSetValue = Big2Small(BigValue);
			if((GetSetValue >= ParaMinMax[PARAM_CURRENT_DEVICE].Min)  && (GetSetValue <= ParaMinMax[PARAM_CURRENT_DEVICE].Max))
			{
				if(GetSetValue != g_Para.basic.Current_Device)
				{
					g_Para.basic.Current_Device = GetSetValue;
					AccessTermPara(RW_WRITE, &g_Para, &g_Para.basic.Current_Device, sizeof(g_Para.basic.Current_Device));
				}
			}else
			{
				WrWord2LcdDataReg(&g_TouchCtx, LAB_CURRENT_DEVICE, (s16*)&g_Para.basic.Current_Device, 1);
			}
		break;	
		case BTN_DUG_SAMPLE_PAGE_UP:
			if(SampleId > 0)
			{
				SampleId --;
				
			}else{
				SampleId = 9;
			}			

		break;
		case BTN_DUG_SAMPLE_PAGE_DOWN:
			//预留10页0~9
			SampleId ++;
			if(SampleId >= 10)
			{
				SampleId = 0;
			}		

		break;			
		case BTN_DUG_STU_PAGE_UP:
			if(StatuId > 0)
			{
				StatuId --;
				
			}else{
				StatuId = 9;
			}			

		break;
		case BTN_DUG_STU_PAGE_DOWN:
			//预留10页0~9
			StatuId ++;
			if(StatuId >= 10)
			{
				StatuId = 0;
			}		

		break;
	}
}

//当前告警数据刷新
void fnCurAlm_Fresh()
{
	u8 show_str[48];
	u16 show_str1[20];
    u8 temp_str[30];
	u8 i;
	u16 u16Tmp, u16Tmp2;
	
	if(!g_Data.gCurAlm.FreshFlag)   return;

	//刷新告警一行
	while(g_Data.gCurAlm.FreshFlag)
	{
		if(g_Data.gCurAlm.FreshCnt < g_Data.gCurAlm.SaveCnt)
		{
			//序号
			memcpy(show_str, (u8 *)AlmStr_Order[g_Data.gCurAlm.FreshCnt], 4);       
			//发生时间 
			sprintf((char *)temp_str, "%04d-%02d-%02d %02d:%02d:%02d ", 
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Year, 
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Mon,
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Day,  
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Hour,
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Min,  
				g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].Time.S.Sec);
			memcpy(show_str+4, temp_str, 20); 
			
			//名称
			if(g_Para.basic.LANG == ENGLISH)	
			{			
				memcpy(show_str+24, (u8 *)AlmStr_Name_E[g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo], 22);  
				
				//部分告警显示标号
				switch(g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF:
				case SOC_CALIBRATED: // 英文当前页面显示最近一次SOC校准附加参数 lsy20261114
				case TAMP_SAMP_FAULT:
					//添加关机原因
					sprintf((char *)temp_str, "(%03d)", g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmRem2);
					memcpy(show_str+40, temp_str, 5);
					break;
				}

				//显示序号/日期/告警
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, sizeof(show_str));
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				//显示序号/日期
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, 24);	
				
				//高低8位颠倒
				for(i=0;i<20;i++) 
				{
					//告警信息
					show_str1[i] = Big2Small(UnicodeTabAlarm[g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo][i]);
				}

				//部分告警显示标号
				switch(g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF:
				case SOC_CALIBRATED: // 俄文当前页面显示最近一次SOC校准附加参数 lsy20261114
				case TAMP_SAMP_FAULT:
					u16Tmp = g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmRem2;
					if(u16Tmp <= 999) {
						//高低8位颠倒
						show_str1[16] = 0x2D00;//- //Big2Small(UnicodeNumberTab[0][0]);
						
						u16Tmp2 = u16Tmp/100 + 0x0030;
						show_str1[17] = Big2Small(u16Tmp2);
						
						u16Tmp2 = (u16Tmp%100)/10 + 0x0030;
						show_str1[18] = Big2Small(u16Tmp2);
						
						u16Tmp2 = (u16Tmp%10) + 0x0030;
						show_str1[19] = Big2Small(u16Tmp2);
					}else {
						for(i=0; i<4; i++) {
							show_str1[16+i] = 0x2000;//space
						}
					}
					break;
				}
				
				//显示告警-俄文,所以分开显示
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order1[g_Data.gCurAlm.FreshCnt], (u8*)show_str1, 40);
			}else if(g_Para.basic.LANG == CHINESE)
			{
				memcpy(show_str+24, (u8 *)AlmStr_Name_C[g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo], 22);  
				
				//部分告警显示标号
				switch(g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF: 
				case SOC_CALIBRATED: // 中文当前页面显示最近一次SOC校准附加参数 lsy20261114
				case TAMP_SAMP_FAULT:
					//添加关机原因
					sprintf((char *)temp_str, "(%03d)", g_Data.gCurAlm.Alarm[g_Data.gCurAlm.FreshCnt].AlmRem2);
					memcpy(show_str+40, temp_str, 5);
					break;
				}

				//显示序号/日期/告警
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, sizeof(show_str));
			}
			
			//show
			g_Data.gCurAlm.FreshCnt += 1;

			//刷完，标志清零
			if(g_Data.gCurAlm.FreshCnt >= PAGE_ALM_SHOW_MAX)
			{
				g_Data.gCurAlm.FreshCnt = 0;
				g_Data.gCurAlm.FreshFlag = 0;
				break;
			}
		}
		else     //清空一行
		{
			memset(show_str, ' ', sizeof(show_str));
			if(g_Para.basic.LANG == ENGLISH)
			{
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, sizeof(show_str));
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, 24);
				
				//再清除Unicode告警内容
				for(i=0;i<20;i++) {
					show_str1[i] = 0x2000;//俄文空格
				}
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order1[g_Data.gCurAlm.FreshCnt], (u8*)show_str1, 40);//清除屏 当前告警信息
			}else if(g_Para.basic.LANG == CHINESE)
			{
				WrText2LcdDataReg(&g_TouchCtx, CurAlmLab_Order[g_Data.gCurAlm.FreshCnt], show_str, sizeof(show_str));
			}
			
			g_Data.gCurAlm.FreshCnt += 1;

			//刷完，标志清零
			if(g_Data.gCurAlm.FreshCnt >= PAGE_ALM_SHOW_MAX)
			{
				g_Data.gCurAlm.FreshCnt = 0;
				g_Data.gCurAlm.FreshFlag = 0;
				break;
			}
		}
	}
}

//历史告警数据刷新
void fnHisAlm_Fresh()
{
    u8 show_str[48];
	u8 temp_str[30];
	u8 i;
	u16 show_str1[20];
	u16 u16Tmp, u16Tmp2;

	if(!g_Data.gHisAlm.FreshFlag)    return;

	//刷新告警一行
	while(g_Data.gHisAlm.FreshFlag)
	{
		if(g_Data.gHisAlm.FreshCnt < g_Data.gHisAlm.ShowCnt)
		{
			//序号
			sprintf((char *)temp_str, "%04d", g_Data.gHisAlm.Page*PAGE_ALM_SHOW_MAX + g_Data.gHisAlm.FreshCnt + 1);
			memcpy(show_str, temp_str, 4);     

			//发生时间 
			sprintf((char *)temp_str, "%04d-%02d-%02d %02d:%02d:%02d ", 
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Year, 
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Mon,
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Day,  
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Hour,
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Min,  
				g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].Time.S.Sec);

			memcpy(show_str+4, temp_str, 20);

			//名称
			if(g_Para.basic.LANG == ENGLISH)	
			{		
				//告警信息
				memcpy(show_str+24, (u8 *)AlmStr_Name_E[g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo], 22);  
				
				//部分告警显示标号
				switch(g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF:
				case TAMP_SAMP_FAULT:
				case SOC_CALIBRATED: // 英文历史页面显示SOC校准附加编号 lsy20261114
				case REQUEST_SHUTDOWN:
					//添加关机原因
					sprintf((char *)temp_str, "(%03d)", g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmRem2);
					memcpy(show_str+40, temp_str, 5);
					break;
				}
				//show
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, sizeof(show_str));				
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				//字库不同,先显示序号和日期
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, 24);				
				
				//告警信息,高低8位颠倒
				for(i=0;i<20;i++) {
					show_str1[i] = Big2Small(UnicodeTabAlarm[g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo][i]);
				}
				
				//部分告警显示标号
				switch(g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF:
				case TAMP_SAMP_FAULT:
				case SOC_CALIBRATED: // 俄文历史页面显示SOC校准附加编号 lsy20261114
				case REQUEST_SHUTDOWN:
					u16Tmp = g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmRem2;
					if(u16Tmp <= 999) {
						//高低8位颠倒
						show_str1[16] = 0x2D00;//- //Big2Small(UnicodeNumberTab[0][0]);
						
						u16Tmp2 = u16Tmp/100 + 0x0030;
						show_str1[17] = Big2Small(u16Tmp2);
						
						u16Tmp2 = (u16Tmp%100)/10 + 0x0030;
						show_str1[18] = Big2Small(u16Tmp2);
						
						u16Tmp2 = (u16Tmp%10) + 0x0030;
						show_str1[19] = Big2Small(u16Tmp2);
					}else {
						for(i=0; i<4; i++) {
							show_str1[16+i] = 0x2000;//space
						}
					}
					break;
				}
				
				//显示告警-俄文,所以分开显示
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order1[g_Data.gHisAlm.FreshCnt], (u8*)show_str1, 40);
			}else if(g_Para.basic.LANG == CHINESE)
			{
				//告警信息
				memcpy(show_str+24, (u8 *)AlmStr_Name_C[g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo], 22);  
				
				//部分告警显示标号
				switch(g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmNo)
				{
				case SYS_STOP:
				case BSU_COMM_FAIL:
				case PARALLEL_COMM_ERR:
				case BAT_CELL_OVER_VOLT:
				case BAT_CELL_UNDER_VOLT:
				case CHARGE_OVER_TEMP:
				case CHARGE_UNDER_TEMP:
				case DISCHARGE_OVER_TEMP:
				case DISCHARGE_UNDER_TEMP:
				case CHARGE_OVER_TEMP_P:
				case CHARGE_UNDER_TEMP_P:
				case DISCHARGE_OVER_TEMP_P:
				case DISCHARGE_UNDER_TEMP_P:
				case CHARGE_START:
				case CHARGE_STOP:
				case DISCHG_START:
				case DISCHG_STOP:
				case BALANCE_CHG_FAIL:
				case SD_CARD_STA:
				case EPO_OFF:
				case PACK_FAN_FAULT:
				case PACK_FUSE_TEMP_H:
				case CHARGE_CONTACTOR_FAULT:
				case DISCHARGE_CONTACTOR_FAULT:
				case BREAKER_OFF:
				case TAMP_SAMP_FAULT:
				case SOC_CALIBRATED: // 中文历史页面显示SOC校准附加编号 lsy20261114
				case REQUEST_SHUTDOWN:
					//添加关机原因
					sprintf((char *)temp_str, "(%03d)", g_Data.gHisAlm.Alarm[g_Data.gHisAlm.FreshCnt].AlmRem2);
					memcpy(show_str+40, temp_str, 5);
					break;

			}
							
				//show
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, sizeof(show_str));	
			}
			
			//show
			g_Data.gHisAlm.FreshCnt += 1;

			//刷完，标志清零
			if(g_Data.gHisAlm.FreshCnt >= PAGE_ALM_SHOW_MAX)
			{
				g_Data.gHisAlm.FreshCnt = 0;
				g_Data.gHisAlm.FreshFlag = 0;
				break;
			}
		}else   //清空一行
		{
			memset(show_str, ' ', sizeof(show_str));
			if(g_Para.basic.LANG == ENGLISH)	
			{
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, sizeof(show_str));
			}else if(g_Para.basic.LANG == RUSSIAN)
			{
				//先清除序号和时间
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, 24);
				
				//再清除Unicode告警内容
				for(i=0;i<20;i++) {
					show_str1[i] = 0x2000;//俄文空格
				}
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order1[g_Data.gHisAlm.FreshCnt], (u8*)show_str1, 40);
			}else if(g_Para.basic.LANG == CHINESE)
			{
				WrText2LcdDataReg(&g_TouchCtx, HisAlmLab_Order[g_Data.gHisAlm.FreshCnt], show_str, sizeof(show_str));
			}
			
			g_Data.gHisAlm.FreshCnt += 1;
			
			//刷完，标志清零
			if(g_Data.gHisAlm.FreshCnt >= PAGE_ALM_SHOW_MAX)
			{
				g_Data.gHisAlm.FreshCnt = 0;
				g_Data.gHisAlm.FreshFlag = 0;
				break;
			}
		}
	}
}

//历史告警 第一页
void fnHisAlm_FirstPage(void)
{
    u8 i;
	
    i = sizeof(ALARM_RECORD_T);
	
    g_Data.gHisAlm.Page = 0;							//显示页数
    g_Data.gHisAlm.ShowCnt = 0;							//显示条数计数清0
    g_Data.gHisAlm.ReadPosi = AlmRecPtr.AlmRecHead;		//从最后一个往前读取

    for(i=0; (i < PAGE_ALM_SHOW_MAX) && (g_Data.gHisAlm.ReadPosi != AlmRecPtr.AlmRecTail); i++)
    {
        if (g_Data.gHisAlm.ReadPosi == 0)
		{
			//告警头可能处于第2圈及之后的0位置
            g_Data.gHisAlm.ReadPosi = TOTAL_EVENT_NUM-1;
        }else
		{
            g_Data.gHisAlm.ReadPosi--;
        }
		
		//从EEPROM读取历史事件
		SST25_ReadFast(EVENTS_EEPROM_ADDR_01 + g_Data.gHisAlm.ReadPosi * sizeof(ALARM_RECORD_T),
			(u8*)&g_Data.gHisAlm.Alarm[i].Time.S.Year, 
			sizeof(ALARM_RECORD_T)); 

		g_Data.gHisAlm.ShowCnt += 1;	//记录要刷显的条数,刷显时使用
   }
	
	//如果报警刷显指针指到报警尾,则无下一页显示,否则还存在下一页
    if(g_Data.gHisAlm.ReadPosi == AlmRecPtr.AlmRecTail)	
	{
		//没有下一页了
        g_Data.gHisAlm.NextPage = 0;
    }else
	{
		//存在下一页
        g_Data.gHisAlm.NextPage = 1;
    }
	
	//告警刷显用
    g_Data.gHisAlm.FreshCnt = 0;		//刷显计数清0
    g_Data.gHisAlm.FreshFlag = 1;
}

//历史告警 下一页
void fnHisAlm_NextPage(void)
{
    u8 i;
	
	//没有下一页
    if(g_Data.gHisAlm.NextPage == 0) 	return;
	
	//告警数据刷显完,不再继续显示
	if(g_Data.gHisAlm.ReadPosi == AlmRecPtr.AlmRecTail) return;

    g_Data.gHisAlm.Page += 1;		//显示页数+1
    g_Data.gHisAlm.NextPage = 1;  	//先假设下一页时存在的
    g_Data.gHisAlm.ShowCnt = 0;		//显示条数计数清0

    for(i=0; i<PAGE_ALM_SHOW_MAX; i++)
    {
        if(g_Data.gHisAlm.ReadPosi != AlmRecPtr.AlmRecTail)
		{
            if (g_Data.gHisAlm.ReadPosi == 0)
			{
                g_Data.gHisAlm.ReadPosi = TOTAL_EVENT_NUM-1;
            }else
			{
                g_Data.gHisAlm.ReadPosi--;
            }
 
			//从EEPROM读取历史事件
			SST25_ReadFast(EVENTS_EEPROM_ADDR_01 + g_Data.gHisAlm.ReadPosi * sizeof(ALARM_RECORD_T),
				(u8*)&g_Data.gHisAlm.Alarm[i].Time.S.Year, 
				sizeof(ALARM_RECORD_T)); 
		
			g_Data.gHisAlm.ShowCnt += 1;
        }else
		{
            g_Data.gHisAlm.NextPage = 0;
            break;
        }
    }

	//告警刷显用
    g_Data.gHisAlm.FreshCnt = 0;		//刷显计数清0
    g_Data.gHisAlm.FreshFlag = 1;		//刷显标志置1
}

//历史告警 上一页
void fnHisAlm_PrivPage(void)
{
    u8 i;

	//显示页数为第0页时,上翻无效
    if(g_Data.gHisAlm.Page == 0)    return;

	//显示页数计数-1
    g_Data.gHisAlm.Page -= 1;

	//先假设上一页是存在的
    g_Data.gHisAlm.NextPage = 1;

	//% TOTAL_EVENT_NUM是为了超出最大存储空间范围后后取余
    g_Data.gHisAlm.ReadPosi = (g_Data.gHisAlm.ReadPosi + PAGE_ALM_SHOW_MAX + g_Data.gHisAlm.ShowCnt) % TOTAL_EVENT_NUM;
	
	//显示条数计数清0
	g_Data.gHisAlm.ShowCnt = 0;
	
    for(i=0; i<PAGE_ALM_SHOW_MAX; i++)
    {
        if(g_Data.gHisAlm.ReadPosi == 0)
		{
            g_Data.gHisAlm.ReadPosi = TOTAL_EVENT_NUM-1;
        }else
		{
            g_Data.gHisAlm.ReadPosi--;
        }
		
		//从EEPROM读取历史事件
		SST25_ReadFast(EVENTS_EEPROM_ADDR_01 + g_Data.gHisAlm.ReadPosi*sizeof(ALARM_RECORD_T), 
			(u8*)&g_Data.gHisAlm.Alarm[i].Time.S.Year, 
		    sizeof(ALARM_RECORD_T)); 
		
        g_Data.gHisAlm.ShowCnt += 1;
    }
	
    g_Data.gHisAlm.FreshCnt = 0;
    g_Data.gHisAlm.FreshFlag = 1;
}

void fnShowScreen()
{
	u8 i,j;
	u16 tmpbuf[16];
	u8 DisBuf2[100];   //改成临时变量 lynn20240527
	u8 *ptr2 = DisBuf2;
	u8 DisBuf3[100];   
	u8 *ptr3 = DisBuf3;
	u8 DisBuf1[40];   
	u8 *ptr1 = DisBuf1;
	u16 u16Tmp;  //
	u16 CellNum;  //当前电池包里 电芯个数
	u16 BalSta;  //均衡充电/放电 状态
	static u8 s_stepSample = 0;	//分步显示，调试状态1
	static u8 s_stepDebug1 = 0;	//分步显示，调试状态1
	static u8 s_stepDebug2 = 0;	//分步显示，调试状态2
	static u8 s_stepFirst = 0;	//分步显示，首页，
	static u8 s_stepRunTotal = 0;//分步显示，运行总览，
	static u8 s_stepRunCell = 0;//分步显示，运行总览，
	
	static u8 SoftVerCnt=0,SoftVerTim=0;

	switch(g_TouchCtx.SetCurrentPageNum)
    {
		case SCR_OVERVIEW_R:
		case SCR_OVERVIEW_E:
		case SCR_OVERVIEW_C:
		case SCR_ADMIN_LOGIN_R:
		case SCR_ADMIN_LOGIN_E:
		case SCR_ADMIN_LOGIN_C:
			switch(s_stepFirst)
			{
			case 0:	
				if(g_Para.basic.CenterLine)
				{
						sprintf((char *)DisBuf, "%03u.%01u,%03u.%01uV", 
						g_Data.Sys.VoltPos/10, g_Data.Sys.VoltPos%10, 
						g_Data.Sys.VoltNeg/10, g_Data.Sys.VoltNeg%10 );		
					WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT, DisBuf, 12);
					
					if(g_Data.Sys.gbBattSta == CHARGE_MODE)
					{
						//充电
						sprintf((char *)DisBuf, "%03d.%01d,%03d.%01dA", 
						g_Data.Sys.ChgCurrPos/10, g_Data.Sys.ChgCurrPos%10, 
						g_Data.Sys.ChgCurrNeg/10, g_Data.Sys.ChgCurrNeg%10);
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);
					}else if(g_Data.Sys.gbBattSta == DISCHG_MODE)
					{
						//放电
						sprintf((char *)DisBuf, "%03d.%01d,%03d.%01dA", 
						g_Data.Sys.DisChgCurrPos/10, g_Data.Sys.DisChgCurrPos%10, 
						g_Data.Sys.DisChgCurrNeg/10, g_Data.Sys.DisChgCurrNeg%10);
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);
					}else
					{
						sprintf((char *)DisBuf, "000.0,000.0A");
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);					
					}
				}else{
					//电压
					sprintf((char *)DisBuf, "%03u.%01uV      ", 
						g_Data.Sys.VoltPos/10, g_Data.Sys.VoltPos%10);		
					WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT, DisBuf, 12);
					
					//电流
					if(g_Data.Sys.gbBattSta == CHARGE_MODE)
					{
						//充电
						sprintf((char *)DisBuf, "%03d.%01dA      ", 
						g_Data.Sys.ChgCurrPos/10, g_Data.Sys.ChgCurrPos%10);
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);
					}else if(g_Data.Sys.gbBattSta == DISCHG_MODE)
					{
						//放电
						sprintf((char *)DisBuf, "%03d.%01dA      ", 
						g_Data.Sys.DisChgCurrPos/10, g_Data.Sys.DisChgCurrPos%10);
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);
					}else
					{
						sprintf((char *)DisBuf, "000.0A      ");
						WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_CURR, DisBuf, 12);					
					}
				}				
				s_stepFirst++;
				break;
			case 1://SOC+SOH
				sprintf((char *)DisBuf, "%03u%%    %03u%%    ", 
					g_Data.Sys.SocPos,
					g_Data.Sys.SohPos);
				WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_SOC, DisBuf, 16);
				s_stepFirst++;
				break;
			case 2://单体平均电压
				sprintf((char *)DisBuf, "%01u.%03uV", g_Data.Sys.CellAvgVolt/1000, g_Data.Sys.CellAvgVolt%1000);
				WrText2LcdDataReg(&g_TouchCtx, LAB_CELL_AVG_VOLT, DisBuf, 6);
				s_stepFirst++;
				break;
			case 3:
				sprintf((char *)DisBuf, "%03d.%01d℃ ", g_Data.Sys.BatMaxTemp/10, g_Data.Sys.BatMaxTemp%10);
				WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_MAX_TEMP, DisBuf, 8);
				s_stepFirst++;
				break;
			case 4://充放电状态
				if(g_Data.Flags.InitAlarmDly > 0)
				{
					g_Data.Sys.DisAndChgSta = 7;  //开机自检中
				}
				
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_STA, (u8*)SysSta[ENGLISH][g_Data.Sys.DisAndChgSta], 10);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					for(i=0;i<8;i++)//高低8位颠倒
					{
						tmpbuf[i] = Big2Small(UnicodeSysStaTab[g_Data.Sys.DisAndChgSta][i]);			
					}
					WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_STA, (u8*)tmpbuf, 12);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_STA, (u8*)SysSta[CHINESE][g_Data.Sys.DisAndChgSta], 10);
				}

				s_stepFirst++;
				break;
			case 5://工作状态
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_WORK_STA, (u8*)WorkSta[ENGLISH][g_Data.Sys.WorkSta], 6);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					for(i=0;i<6;i++)//高低8位颠倒
					{
						tmpbuf[i] = Big2Small(UnicodeWorkStaTab[g_Data.Sys.WorkSta][i]);			
					}
					WrText2LcdDataReg(&g_TouchCtx, LAB_WORK_STA, (u8*)tmpbuf, 12);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_WORK_STA, (u8*)WorkSta[CHINESE][g_Data.Sys.WorkSta], 6);
				}
				
				s_stepFirst++;
				break;
			case 6://故障状态
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_FAULT_STA, (u8*)FaultSta[ENGLISH][g_Data.Sys.AlarmSta], 6);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					for(i=0;i<6;i++)//高低8位颠倒
					{
						tmpbuf[i] = Big2Small(UnicodeFaultStaTab[g_Data.Sys.AlarmSta][i]);			
					}
					WrText2LcdDataReg(&g_TouchCtx, LAB_FAULT_STA, (u8*)tmpbuf, 12);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_FAULT_STA, (u8*)FaultSta[CHINESE][g_Data.Sys.AlarmSta], 6);
				}
				s_stepFirst = 0;
				break;
			default:
				s_stepFirst = 0;
				break;
			}
			
			//电池图标状态
			if(g_Data.Sys.AlarmSta > 2)
			{
				giDisBuf[0] = 1;
			}else
			{
				giDisBuf[0] = 0;
			}
			WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_STA, (s16 *)giDisBuf, 1);	
			break;
		
		case SCR_RUN_BSU_R:
		case SCR_RUN_BSU_E:
		case SCR_RUN_BSU_C:
			
			if(g_Para.basic.packNum > 20)  { 
				break;
			}
			
//			for(i=0; i<g_Para.basic.packNum; i++)
//			{
//				sprintf((char *)DisBuf, "%03u.%01uV",
//					g_Data.Sys.PackVolt[i]/1000, 
//					g_Data.Sys.PackVolt[i]/100%10);
//				WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
//			}
//			
//			for(i=g_Para.basic.packNum; i<20; i++)
//			{
//				sprintf((char *)DisBuf, " N/A  ");
//				WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
//			}
			
			u16Tmp = Min2(g_Para.basic.packNum, ((s_stepRunTotal+1)<<2));
			switch(s_stepRunTotal)
			{
			case 0:
				j = 4;
				if(u16Tmp < j) {
					j = u16Tmp;
				}
				for(i=0; i<j; i++)
				{
					sprintf((char *)DisBuf, "%03u.%01uV",
						g_Data.Sys.PackVolt[i]/1000, 
						g_Data.Sys.PackVolt[i]/100%10);
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				for(i=j; i<4; i++)
				{
					sprintf((char *)DisBuf, " N/A  ");
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				s_stepRunTotal++;
				break;
			case 1:
				j = 8;
				if(u16Tmp < j) {
					j = u16Tmp;
				}
				for(i=4; i<j; i++)
				{
					sprintf((char *)DisBuf, "%03u.%01uV",
						g_Data.Sys.PackVolt[i]/1000, 
						g_Data.Sys.PackVolt[i]/100%10);
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				for(i=j; i<8; i++)
				{
					sprintf((char *)DisBuf, " N/A  ");
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				s_stepRunTotal++;
				break;
			case 2:
				j = 12;
				if(u16Tmp < j) {
					j = u16Tmp;
				}
				for(i=8; i<j; i++)
				{
					sprintf((char *)DisBuf, "%03u.%01uV",
						g_Data.Sys.PackVolt[i]/1000, 
						g_Data.Sys.PackVolt[i]/100%10);
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				for(i=j; i<12; i++)
				{
					sprintf((char *)DisBuf, " N/A  ");
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				s_stepRunTotal++;
				break;
			case 3:
				j = 16;
				if(u16Tmp < j) {
					j = u16Tmp;
				}
				for(i=12; i<j; i++)
				{
					sprintf((char *)DisBuf, "%03u.%01uV",
						g_Data.Sys.PackVolt[i]/1000, 
						g_Data.Sys.PackVolt[i]/100%10);
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				for(i=j; i<16; i++)
				{
					sprintf((char *)DisBuf, " N/A  ");
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				s_stepRunTotal ++;
				break;
			case 4:
				j = 20;
				if(u16Tmp < j) {
					j = u16Tmp;
				}
				for(i=16; i<j; i++)
				{
					sprintf((char *)DisBuf, "%03u.%01uV",
						g_Data.Sys.PackVolt[i]/1000, 
						g_Data.Sys.PackVolt[i]/100%10);
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				for(i=j; i<20; i++)
				{
					sprintf((char *)DisBuf, " N/A  ");
					WrText2LcdDataReg(&g_TouchCtx, (BTN_BSU_VOLT_01+i*3), DisBuf, 6);
				}
				s_stepRunTotal = 0;
				break;
			default:
				s_stepRunTotal = 0;
				break;
			}
			//均衡控制状态
//			WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_BALANCE_STA_01, (s16 *)g_Data.BmsSysSta.BatBalanceSta, 10);				
		break;
		case SCR_RUN_SYS_R:
		case SCR_RUN_SYS_E:
		case SCR_RUN_SYS_C:
			sprintf((char *)DisBuf, "%01u.%03uV%01u.%03uV",
				g_Data.Sys.CellMax/1000, g_Data.Sys.CellMax%1000,
				g_Data.Sys.CellMin/1000, g_Data.Sys.CellMin%1000);
			WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_CELL_MAX_VOLT, DisBuf, 12);
			
			sprintf((char *)DisBuf, "%03d.%01u℃", g_Data.Sys.BatMaxTemp/10, Abs(g_Data.Sys.BatMaxTemp)%10);
			WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_MAX_TEMP, DisBuf, 8);
			
			sprintf((char *)DisBuf, "%03d.%01u℃", g_Data.Sys.BatMinTemp/10, Abs(g_Data.Sys.BatMinTemp)%10);
			WrText2LcdDataReg(&g_TouchCtx, LAB_SYS_MIN_TEMP, DisBuf, 8);
			
			giDisBuf[0] = g_Data.Sys.CellMaxPack;
			giDisBuf[1] = g_Data.Sys.CellMaxPackNum;
			giDisBuf[2] = g_Data.Sys.CellMinPack;
			giDisBuf[3] = g_Data.Sys.CellMinPackNum;
			giDisBuf[4] = g_Data.Sys.MaxTempInPack;
			giDisBuf[5] = g_Data.Sys.MaxTempInPackNum;
			giDisBuf[6] = g_Data.Sys.MinTempInPack;
			giDisBuf[7] = g_Data.Sys.MinTempInPackNum;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_SYS_CELL_MAX_VOLT_BSU, (s16 *)giDisBuf, 8);
			break;
		case SCR_RUN_BSU_DETAIL_R:
		case SCR_RUN_BSU_DETAIL_E:
		case SCR_RUN_BSU_DETAIL_C:
			switch(s_stepRunCell)
			{
				case 0:
					WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_NO, (s16 *)(&BsuId), 1);
					#if (BAT_CELL_NUM_S1 != 0)
					if(BsuId == 16) {
						WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_CELL_VOLT_01, (s16*)&(g_Data.Pack[BsuId-1].CellVolt[16-BAT_CELL_NUM_S1]), BAT_CELL_NUM_S1);
					} else {
						WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_CELL_VOLT_01, (s16*)&(g_Data.Pack[BsuId-1].CellVolt[16-g_Para.basic.CellNum]), g_Para.basic.CellNum);
					}
					#else
					{
						WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_CELL_VOLT_01, (s16*)&(g_Data.Pack[BsuId-1].CellVolt[16-g_Para.basic.CellNum]), g_Para.basic.CellNum);
					}
					#endif
					s_stepRunCell ++;
					break;
				case 1:
					#if (BAT_CELL_NUM_S1 != 0)
					if(BsuId == 16) {
						WrWord2LcdDataReg(&g_TouchCtx, (LAB_BSU_CELL_VOLT_01 + BAT_CELL_NUM_S1), (s16*)&(g_Data.Pack[BsuId-1].CellVolt[0]), 16-BAT_CELL_NUM_S1);
					} else {
						WrWord2LcdDataReg(&g_TouchCtx, (LAB_BSU_CELL_VOLT_01 + g_Para.basic.CellNum), (s16*)&(g_Data.Pack[BsuId-1].CellVolt[0]), 16-g_Para.basic.CellNum);
					}	
					#else
					{
						WrWord2LcdDataReg(&g_TouchCtx, (LAB_BSU_CELL_VOLT_01 + g_Para.basic.CellNum), (s16*)&(g_Data.Pack[BsuId-1].CellVolt[0]), 16-g_Para.basic.CellNum);
					}
					#endif
					WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_TEMP_01, (s16*)&(g_Data.Pack[BsuId-1].Temp[0]), BAT_TEMP_SENSOR_NUM);
					s_stepRunCell ++;
					break;
					
				case 2:
					if(0 != g_Data.Pack[BsuId-1].BalStaDischg) {
						BalSta = g_Data.Pack[BsuId-1].BalStaDischg;
						u16Tmp = 2;//icon green
					} else {
						BalSta = g_Data.Pack[BsuId-1].BalStaChg;
						u16Tmp = 1;//icon yellow
					}
					#if (BAT_CELL_NUM_S1 != 0)
						if(BsuId == 16) {
							CellNum = BAT_CELL_NUM_S1;
						} else {
							CellNum = g_Para.basic.CellNum;
						}
					#else
						CellNum = g_Para.basic.CellNum;
					#endif
					//均衡状态
					for(i=0; i<CellNum; i++)
					{
						if(BalSta & ((u16)1 << (i+(16-CellNum))))
						{
							tmpbuf[i] = u16Tmp;//2;
						}else
						{
							tmpbuf[i] = 0;
						}
					}			
					for(i=CellNum; i<16; i++)
					{
						tmpbuf[i] = 0;
					}
					WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_CELL_STA_01, (s16 *)tmpbuf, 16);//g_Para.basic.CellNum);
					
					s_stepRunCell ++;
					break;
				case 3:
					//温度
					for(i=0; i< BAT_TEMP_SENSOR_NUM; i++)
					{
						tmpbuf[i] = 0;
					}
					WrWord2LcdDataReg(&g_TouchCtx, LAB_BSU_TEMP_STA_01, (s16 *)tmpbuf, BAT_TEMP_SENSOR_NUM);
					
					s_stepRunCell = 0;
					break;
				default:
					s_stepRunCell = 0;
					break;
			}
			break;
		case SCR_RUN_ENERGY_R:
		case SCR_RUN_ENERGY_E:
		case SCR_RUN_ENERGY_C:
			
			giDisBuf[0] = g_Data.Sys.ChgCntToday;
			giDisBuf[1] = g_Data.Sys.ChgCntTotal;
			giDisBuf[2] = g_Data.Sys.DisCntToday;
			giDisBuf[3] = g_Data.Sys.DisCntTotal;
		
			giDisBuf[4] = g_Data.Sys.ChgPowerToday;
		
			giDisBuf[5] = g_Data.Sys.ChgPowerTotal >> 16;		
			giDisBuf[6] = g_Data.Sys.ChgPowerTotal & 0xFFFF;
		
			giDisBuf[7] = g_Data.Sys.DisPowerToday;
		
			giDisBuf[8] = g_Data.Sys.DisPowerTotal >> 16;		
			giDisBuf[9] = g_Data.Sys.DisPowerTotal & 0xFFFF;
			giDisBuf[10] = g_Data.Sys.EstimateDisTime;//电池的后备时间,min

			WrWord2LcdDataReg(&g_TouchCtx, LAB_SYS_COUNT_DAY_CHG, (s16 *)giDisBuf, 11);
			break;
		
		case SCR_ALM_CURR_R:
		case SCR_ALM_CURR_E:
		case SCR_ALM_CURR_C:
			fnCurAlm_Fresh();
			break;
		
		case SCR_ALM_HIST_R:
		case SCR_ALM_HIST_E:
		case SCR_ALM_HIST_C:
			fnHisAlm_Fresh();
			break;	
		case SCR_ABOUT_R:
		case SCR_ABOUT_E:
		case SCR_ABOUT_C:
			//BCU版本号
			WrText2LcdDataReg(&g_TouchCtx, LAB_CTRL_VERSION, CtrlSoftVer, 8); 

			//BMU版本号
			if(SoftVerTim < 4)
			{
				SoftVerTim ++;
			}else
			{
				SoftVerTim = 0;
				
				SoftVerCnt ++;
				if(SoftVerCnt >= g_Para.basic.packNum)
				{
					SoftVerCnt = 0;
				}
			}
		
			sprintf((char *)DisBuf, "M%02dV%04X", SoftVerCnt+1, g_Data.Pack[SoftVerCnt].SoftVersion);
			WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_PACK_VERSION, DisBuf, 9);
		break;
		case SCR_DEBUG_SAMPLE:
			//显示页码
			WrWord2LcdDataReg(&g_TouchCtx, LAB_SAMPLE_PAGE_ID, (s16 *)(&SampleId), 1);
		
			switch(SampleId)
			{
				case 0:	//第0页
					switch(s_stepSample)
					{
						case 0:
							giDisBuf[0] = g_ParallelData.ChgLimitVoltPos; //并机汇总后的限压限流数据
							giDisBuf[1] = g_ParallelData.ChgLimitVoltNeg;
							giDisBuf[2] = g_ParallelData.ChgLimitCurrPos;
							giDisBuf[3] = g_ParallelData.ChgLimitCurrNeg;
							giDisBuf[4] = g_ParallelData.DisLimitVoltPos;
							giDisBuf[5] = g_ParallelData.DisLimitVoltNeg;
							giDisBuf[6] = g_ParallelData.DisLimitCurrPos;
							giDisBuf[7] = g_ParallelData.DisLimitCurrNeg;
							
						
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS1, (s16 *)giDisBuf, 8);
						
							s_stepSample ++;
						break;
						case 1:
							giDisBuf[0] = g_BmsParallData[1].ChgVoltLimitPos;
							giDisBuf[1] = g_BmsParallData[1].ChgVoltLimitNeg;
							giDisBuf[2] = g_BmsParallData[1].ChgCurrLimitPos;
							giDisBuf[3] = g_BmsParallData[1].ChgCurrLimitNeg;		
							giDisBuf[4] = g_BmsParallData[2].ChgVoltLimitPos;
							giDisBuf[5] = g_BmsParallData[2].ChgVoltLimitNeg;
							giDisBuf[6] = g_BmsParallData[2].ChgCurrLimitPos;
							giDisBuf[7] = g_BmsParallData[2].ChgCurrLimitNeg;
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS2, (s16 *)giDisBuf, 8);
						
							s_stepSample ++;
						break;
						case 2:
							giDisBuf[0] = g_BmsParallData[1].DisVoltLimitPos;
							giDisBuf[1] = g_BmsParallData[1].DisVoltLimitNeg;
							giDisBuf[2] = g_BmsParallData[1].DisCurrLimitPos;
							giDisBuf[3] = g_BmsParallData[1].DisCurrLimitNeg;		
							giDisBuf[4] = g_BmsParallData[2].DisVoltLimitPos;
							giDisBuf[5] = g_BmsParallData[2].DisVoltLimitNeg;
							giDisBuf[6] = g_BmsParallData[2].DisCurrLimitPos;
							giDisBuf[7] = g_BmsParallData[2].DisCurrLimitNeg;
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS3, (s16 *)giDisBuf, 8);
						
							s_stepSample ++;
						break;
						case 3:
							giDisBuf[0] = fnParallelOnlineNum();		//并机在线数量
							giDisBuf[1] = fnParallelBatTotalDisCurr();	//并机在线系统总放电电流
							giDisBuf[2] = fnParallelCanDisBatNum();		//并机在线系统可放电数
							giDisBuf[3] = fnParallelCanChgBatNum();		//并机在线系统可充电数	
							giDisBuf[4] = fnParallelBattContinueDis();
							giDisBuf[5] = fnParallelCanDisBatCantDis();
							giDisBuf[6] = g_Data.Sys.Test[0];
							giDisBuf[7] = g_Data.Sys.Test[1];
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS4, (s16 *)giDisBuf, 8);
						
							s_stepSample ++;
						break;
						case 4:
							giDisBuf[0] = g_ParallelData.CellMaxVolt;
							giDisBuf[1] = g_ParallelData.CellMinVolt;
							giDisBuf[2] = g_ParallelData.CellMaxTemp;
							giDisBuf[3] = g_ParallelData.CellMinTemp;		
							giDisBuf[4] = g_ParallelData.SysSocAvg;
							giDisBuf[5] = g_ParallelData.SysSohAvg;
							giDisBuf[6] = g_Data.Sys.Test[2];
							giDisBuf[7] = 0;
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS5, (s16 *)giDisBuf, 8);
							
							s_stepSample ++;
						break;
						case 5:
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS6, (s16 *)&g_Data.Sys.ModeSwichChk[0], 8);
						
							giDisBuf[0] = g_Data.Sys.ModeSwichCnt;
							WrWord2LcdDataReg(&g_TouchCtx, 0x0638, (s16 *)giDisBuf, 1);
						
							s_stepSample ++;
						break;
						case 6:
							giDisBuf[0] = g_Data.Sys.ChgLimitVoltPos;
							giDisBuf[1] = g_Data.Sys.ChgLimitVoltNeg;
							giDisBuf[2] = g_Data.Sys.ChgLimitCurrPos;
							giDisBuf[3] = g_Data.Sys.ChgLimitCurrNeg;		
							giDisBuf[4] = g_Data.Sys.DisLimitVoltPos;
							giDisBuf[5] = g_Data.Sys.DisLimitVoltNeg;
							giDisBuf[6] = g_Data.Sys.DisLimitCurrPos;
							giDisBuf[7] = g_Data.Sys.DisLimitCurrNeg;
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS7, (s16 *)giDisBuf, 8);
						
							s_stepSample = 0;
						break;
						default:
							s_stepSample = 0;
						break;
					}
				break;
				case 1:	//第1页
					giDisBuf[0] = g_BmsCtrlCtx.setBMSForceOutputTimeOut;
					giDisBuf[1] = g_BmsCtrlCtx.setBMSForceOutputCnt;
					giDisBuf[2] = g_BmsCtrlCtx.setBMSForceOutput;
					giDisBuf[3] = s_PcsConsumption;
					giDisBuf[4] = 2;
					giDisBuf[5] = 3;
					giDisBuf[6] = 4;
					giDisBuf[7] = 5;
					WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS1, (s16 *)giDisBuf, 8);
				break;
				case 2:	//第2页
					switch(s_stepSample)
					{
						case 0:
							giDisBuf[0] = g_Data.Pack[0].Temp[6];
							giDisBuf[1] = g_Data.Pack[0].Temp[7];
							giDisBuf[2] = g_Data.Pack[1].Temp[6];
							giDisBuf[3] = g_Data.Pack[1].Temp[7];		
							giDisBuf[4] = g_Data.Pack[2].Temp[6];
							giDisBuf[5] = g_Data.Pack[2].Temp[7];
							giDisBuf[6] = g_Data.Pack[3].Temp[6];
							giDisBuf[7] = g_Data.Pack[3].Temp[7];
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS1, (s16 *)giDisBuf, 8);
							s_stepSample ++;
							break;
						case 1:
							giDisBuf[0] = g_Data.Pack[4].Temp[6];
							giDisBuf[1] = g_Data.Pack[4].Temp[7];
							giDisBuf[2] = g_Data.Pack[5].Temp[6];
							giDisBuf[3] = g_Data.Pack[5].Temp[7];		
							giDisBuf[4] = g_Data.Pack[6].Temp[6];
							giDisBuf[5] = g_Data.Pack[6].Temp[7];
							giDisBuf[6] = g_Data.Pack[7].Temp[6];
							giDisBuf[7] = g_Data.Pack[7].Temp[7];
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS2, (s16 *)giDisBuf, 8);
							s_stepSample ++;
							break;
						case 2:
							giDisBuf[0] = g_Data.Pack[8].Temp[6];
							giDisBuf[1] = g_Data.Pack[8].Temp[7];
							giDisBuf[2] = g_Data.Pack[9].Temp[6];
							giDisBuf[3] = g_Data.Pack[9].Temp[7];		
							giDisBuf[4] = g_Data.Pack[10].Temp[6];
							giDisBuf[5] = g_Data.Pack[10].Temp[7];
							giDisBuf[6] = g_Data.Pack[11].Temp[6];
							giDisBuf[7] = g_Data.Pack[11].Temp[7];
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS3, (s16 *)giDisBuf, 8);
							s_stepSample ++;
							break;
						case 3:
							giDisBuf[0] = g_Data.Pack[12].Temp[6];
							giDisBuf[1] = g_Data.Pack[12].Temp[7];
							giDisBuf[2] = g_Data.Pack[13].Temp[6];
							giDisBuf[3] = g_Data.Pack[13].Temp[7];		
							giDisBuf[4] = g_Data.Pack[14].Temp[6];
							giDisBuf[5] = g_Data.Pack[14].Temp[7];
							giDisBuf[6] = g_Data.Pack[15].Temp[6];
							giDisBuf[7] = g_Data.Pack[15].Temp[7];
							WrWord2LcdDataReg(&g_TouchCtx, LAB_BAT_VOLT_POS4, (s16 *)giDisBuf, 8);
						
							s_stepSample = 0;
							break;
						default:
							s_stepSample = 0;
							break;
					}
				break;
				case 3:	//第3页
				break;
				case 4:	//第4页
				break;
				case 5:	//第5页
				break;
				case 6:	//第6页
				break;
				case 7:	//第7页
				break;
				case 8:	//第8页
				break;
				case 9:	//第9页
				break;
				default:	//第1页
				break;
			}
		break;
			
		case SCR_DEBUG_STA:
			
			//显示页码
			WrWord2LcdDataReg(&g_TouchCtx, LAB_STATUS_PAGE_ID, (s16 *)(&StatuId), 1);

			switch(StatuId)
			{
				case 0:	//第0页
					//左侧三列：保险1温度
					for(i=0; i<24; i++)
					{
						ptr2 += sprintf((char *)ptr2, " -- ");
					}
					ptr2 = DisBuf2;
					for(i=0; i<g_Para.basic.packNum; i++)
					{
						ptr2 += sprintf((char *)ptr2, " %03d", g_Data.Pack[i].FuseTemp[0]/10);
					}					

					//右侧三列：保险2温度
					for(i=0; i<24; i++)
					{
						ptr3 += sprintf((char *)ptr3, " -- ");
					}
					ptr3 = DisBuf3;
					for(i=0; i<g_Para.basic.packNum; i++)
					{
						ptr3 += sprintf((char *)ptr3, " %03d", g_Data.Pack[i].FuseTemp[1]/10);
					}

					switch(s_stepDebug1)
					{
						case 0:
							ptr2 = DisBuf2;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL1, ptr2, 4*8);
							s_stepDebug1++;
							break;
						case 1:
							ptr2 = DisBuf2;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL2, ptr2+32, 4*8);
							s_stepDebug1++;
							break;
						case 2:
							ptr2 = DisBuf2;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL3, ptr2+64, 4*8);
							s_stepDebug1++;
							break;							
						case 3:
							ptr1 = DisBuf1;
							//中间一列：竖线
							for(i=0; i<8; i++)
							{
								ptr1 += sprintf((char *)ptr1, " |  ");
							}
							ptr1 = DisBuf1;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL4, ptr1, 4*8);
							s_stepDebug1++;
							break;							
						case 4:
							ptr3 = DisBuf3;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL5, ptr3, 4*8);
							s_stepDebug1++;
							break;							
						case 5:
							ptr3 = DisBuf3;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL6, ptr3+32, 4*8);
							s_stepDebug1++;
							break;							
						case 6:
							ptr3 = DisBuf3;
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL7, ptr3+64, 4*8);
							s_stepDebug1 = 0;
							break;		
					}						
					
				break;
				
				case 1:	//第1页
					switch(s_stepDebug1)
					{
						case 0:
						
							sprintf((char *)DisBuf, "%04d%04d%04d%04d%04d%04d%04d%04d",
							(s16)g_Data.Pack[0].DebugDat[0],	//
							(s16)g_Data.Pack[1].DebugDat[0],	//g_Data.Pack[0].DebugDat[1],
							(s16)g_Data.Pack[2].DebugDat[0],	//g_Data.Pack[0].DebugDat[2],
							(s16)g_Data.Pack[3].DebugDat[0],	//g_Data.Pack[0].DebugDat[3],
							(s16)g_Data.Pack[4].DebugDat[0],	//g_Data.Pack[0].DebugDat[4],
							(s16)g_Data.Pack[5].DebugDat[0],	//g_Data.Pack[0].DebugDat[5],
							(s16)g_Data.Pack[6].DebugDat[0],	//g_Data.Pack[0].DebugDat[6],
							(s16)g_Data.Pack[7].DebugDat[0]);	//g_Data.Pack[0].DebugDat[7]);
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL1, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 1:
							sprintf((char *)DisBuf, "%04d%04d%04d%04d%04d%04d%04d%04d",
							(s16)g_Data.Pack[8].DebugDat[0],
							(s16)g_Data.Pack[9].DebugDat[0],	//g_Data.Pack[1].DebugDat[1],
							(s16)g_Data.Pack[10].DebugDat[0],	//
							(s16)g_Data.Pack[11].DebugDat[0],	//
							(s16)g_Data.Pack[12].DebugDat[0],	//
							(s16)g_Data.Pack[13].DebugDat[0],	//
							(s16)g_Data.Pack[14].DebugDat[0],	//
							(s16)g_Data.Pack[15].DebugDat[0]);	//
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL2, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 2:
							sprintf((char *)DisBuf, "%04X%04X%04X%04X%04X%04X%04X%04X",
							//bit0-bit7 均衡充电失败//bit8-bit11 均衡充过压//bit16:48v母线电压>65v
						#if (BOARD_V02 == 1)					
							(g_Data.Pack[0].BalFailCnt | (g_Data.Pack[0].BalPauseCnt<<8) | ((g_Data.Sys.RelaySta & IN_ISO)<<6)),
						#else
							(g_Data.Pack[0].BalFailCnt | (g_Data.Pack[0].BalPauseCnt<<8) | ((g_Data.Sys.RelaySta & IN_BAL_OV)<<3)),
						#endif	
							(g_Data.Pack[1].BalFailCnt | (g_Data.Pack[1].BalPauseCnt<<8)),
							(g_Data.Pack[2].BalFailCnt | (g_Data.Pack[2].BalPauseCnt<<8)),
							(g_Data.Pack[3].BalFailCnt | (g_Data.Pack[3].BalPauseCnt<<8)),
							(g_Data.Pack[4].BalFailCnt | (g_Data.Pack[4].BalPauseCnt<<8)),
							(g_Data.Pack[5].BalFailCnt | (g_Data.Pack[5].BalPauseCnt<<8)),
							(g_Data.Pack[6].BalFailCnt | (g_Data.Pack[6].BalPauseCnt<<8)),
							(g_Data.Pack[7].BalFailCnt | (g_Data.Pack[7].BalPauseCnt<<8)));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL3, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 3:
							sprintf((char *)DisBuf, "%04X%04X%04X%04X%04X%04X%04X%04X", 			
							(g_Data.Pack[8].BalFailCnt | (g_Data.Pack[8].BalPauseCnt<<8)),
							(g_Data.Pack[9].BalFailCnt | (g_Data.Pack[9].BalPauseCnt<<8)),
							(g_Data.Pack[10].BalFailCnt | (g_Data.Pack[10].BalPauseCnt<<8)),
							(g_Data.Pack[11].BalFailCnt | (g_Data.Pack[11].BalPauseCnt<<8)),
							(g_Data.Pack[12].BalFailCnt | (g_Data.Pack[12].BalPauseCnt<<8)),
							(g_Data.Pack[13].BalFailCnt | (g_Data.Pack[13].BalPauseCnt<<8)),
							(g_Data.Pack[14].BalFailCnt | (g_Data.Pack[14].BalPauseCnt<<8)),
							(g_Data.Pack[15].BalFailCnt | (g_Data.Pack[15].BalPauseCnt<<8)));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL4, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 4:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							g_BmsParallData[1].ChgCurrPos,
							g_BmsParallData[2].ChgCurrPos,
							g_BmsParallData[3].ChgCurrPos,
							g_BmsParallData[4].ChgCurrPos,
							g_BmsParallData[5].ChgCurrPos,
							g_BmsParallData[6].ChgCurrPos,
							g_BmsParallData[7].ChgCurrPos,
							g_Data.Sys.RelaySta);
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL5, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 5:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							g_BmsParallData[1].DisCurrPos,
							g_BmsParallData[2].DisCurrPos,
							g_BmsParallData[3].DisCurrPos,
							g_BmsParallData[4].DisCurrPos,
							g_BmsParallData[5].DisCurrPos,
							g_BmsParallData[6].DisCurrPos,
							g_BmsParallData[7].DisCurrPos,
							0);
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL6, DisBuf, 4*8);
							s_stepDebug1++;
							break;
						case 6:
							giDisBuf[0] = 0;
							//并机电池可放电电池不能再放电了
							if(fnParallelCanDisBatCantDis())
							{
								giDisBuf[0] |= 0x0001;
							}else
							{
								giDisBuf[0] &= ~0x0001;
							}
							
							//并联电池不可以减少并机个数并继续放电
							if(fnParallelBattContinueDis())
							{
								giDisBuf[0] |= 0x0002;
							}else
							{
								giDisBuf[0] &= ~0x0002;
							}
							
							//并联电池过压告警
							if(fnParallelBatCellOverVolt())
							{
								giDisBuf[0] |= 0x0004;
							}else
							{
								giDisBuf[0] &= ~0x0004;
							}
							
							//并联电池欠压告警
							if(fnParallelBatCellUnderVolt())
							{
								giDisBuf[0] |= 0x0008;
							}else
							{
								giDisBuf[0] &= ~0x0008;
							}
							
							//并联电池充电过流告警
							if(fnParallelBatChgOverCurr())
							{
								giDisBuf[0] |= 0x0010;
							}else
							{
								giDisBuf[0] &= ~0x0010;
							}
							
							//并联电池放电过流告警
							if(fnParallelBatDisOverCurr())
							{
								giDisBuf[0] |= 0x0020;
							}else
							{
								giDisBuf[0] &= ~0x0020;
							}
							
							if(g_ThirdCtx.CmdUpsOffAlylize)
							{
								giDisBuf[0] |= 0x0040;
							}else
							{
								giDisBuf[0] &= ~0x0040;
							}
							
							if(g_ThirdCtx.CmdUpsOffFlag)
							{
								giDisBuf[0] |= 0x0080;
							}else
							{
								giDisBuf[0] &= ~0x0080;
							}

							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							g_BmsParallData[1].WorkMode,					
							g_BmsParallData[2].WorkMode,
							g_BmsParallData[3].WorkMode,
							g_BmsParallData[4].WorkMode,
							g_BmsParallData[5].WorkMode,
							g_BmsParallData[6].WorkMode,
							g_BmsParallData[7].WorkMode,
							giDisBuf[0]);
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL7, DisBuf, 4*8);
							s_stepDebug1 = 0;
							break;
						default:
							s_stepDebug1 = 0;
							break;
					}
				break;
				case 2:	//第2页
					switch(s_stepDebug2)
					{
						case 0:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[1].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[1].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[1].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[1].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[1].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[1].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[1].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[1].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL1, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 1:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[2].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[2].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[2].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[2].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[2].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[2].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[2].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[2].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL2, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 2:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[3].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[3].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[3].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[3].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[3].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[3].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[3].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[3].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL3, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 3:
							sprintf((char *)DisBuf, "%04X%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[4].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[4].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[4].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[4].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[4].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[4].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[4].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[4].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL4, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 4:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[5].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[5].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[5].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[5].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[5].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[5].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[5].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[5].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL5, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 5:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[6].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[6].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[6].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[6].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[6].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[6].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[6].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[6].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL6, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 6:
							sprintf((char *)DisBuf, "%04d%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_BmsParallData[7].Alarm.VoltSta.All >> 0),
							(u16)(g_BmsParallData[7].Alarm.VoltSta.All >> 16),
							(u16)(g_BmsParallData[7].Alarm.CurrSta.All >> 0),
							(u16)(g_BmsParallData[7].Alarm.CurrSta.All >> 16),
							(u16)(g_BmsParallData[7].Alarm.TempSta.All >> 0),
							(u16)(g_BmsParallData[7].Alarm.TempSta.All >> 16),
							(u16)(g_BmsParallData[7].Alarm.OtherSta.All >> 0),
							(u16)(g_BmsParallData[7].Alarm.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL7, DisBuf, 4*8);
							s_stepDebug2 = 0;
							break;
						default:
							s_stepDebug2 = 0;
							break;
					}
				break;
				case 3:	//第3页
					switch(s_stepDebug2)
					{
						case 0:
							sprintf((char *)DisBuf, "%04x%04x%04x%04x%04x%04x%04x%04x", 
							(u16)(g_Data.Sys.BattAlarmSta.VoltSta.All >> 0),
							(u16)(g_Data.Sys.BattAlarmSta.VoltSta.All >> 16),
							(u16)(g_Data.Sys.BattAlarmSta.CurrSta.All >> 0),
							(u16)(g_Data.Sys.BattAlarmSta.CurrSta.All >> 16),
							(u16)(g_Data.Sys.BattAlarmSta.TempSta.All >> 0),
							(u16)(g_Data.Sys.BattAlarmSta.TempSta.All >> 16),
							(u16)(g_Data.Sys.BattAlarmSta.OtherSta.All >> 0),
							(u16)(g_Data.Sys.BattAlarmSta.OtherSta.All >> 16));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL1, DisBuf, 4*8);
							s_stepDebug2++;
							break;
						case 1:
							sprintf((char *)DisBuf, "%04X%04X%04X%04X%04X%04X%04X", 
							(u16)(g_Data.Sys.RelayStu.InRelayStu.All >> 0),
							(u16)(g_Data.Sys.RelayStu.InRelayStu.All >> 16),
							(u16)(g_Data.Sys.RelayStu.OutRelayStu.All >> 0),
							(u16)(g_Data.Sys.RelayStu.OutRelayStu.All >> 16),
							(u16)(g_Data.Sys.RelaySta),
							(u16)(g_Data.Sys.InsResPos),
							(u16)(g_Data.Sys.InsResNeg));
							WrText2LcdDataReg(&g_TouchCtx, LAB_BAT_BALANCE_CTRL2, DisBuf, 4*7);
							s_stepDebug2++;
							break;
						default:
							s_stepDebug2 = 0;
							break;
					}
				break;
				case 4:	//第4页
				break;
				case 5:	//第5页
				break;
				case 6:	//第6页
				break;
				case 7:	//第7页
				break;
				case 8:	//第8页
				break;
				case 9:	//第9页
				break;
				default:	//第1页
				break;
			}
		break;

		case SCR_DEBUG_PARA_ADJ:
			giDisBuf[0] = g_Data.Sys.VoltPos;
			giDisBuf[1] = g_Data.Sys.VoltNeg;
			giDisBuf[2] = g_Data.Sys.ChgCurrPos;
			giDisBuf[3] = g_Data.Sys.ChgCurrNeg;
			giDisBuf[4] = g_Data.Sys.DisChgCurrPos;
			giDisBuf[5] = g_Data.Sys.DisChgCurrNeg;
			giDisBuf[6] = g_Data.Sys.CurrZeroPos;
			giDisBuf[7] = g_Data.Sys.CurrZeroNeg;		
			giDisBuf[8] = g_Data.Sys.Temp[0];
			giDisBuf[9] = g_Data.Sys.Temp[1];
//			giDisBuf[10] = g_Data.Sys.VoltPosGnd;
//			giDisBuf[11] = g_Data.Sys.VoltNegGnd;
			WrWord2LcdDataReg(&g_TouchCtx, LAB_DUG_ADJ_REAL_DATA, (s16 *)giDisBuf, 12);
		break;
	}
}

void DealWithDisplay()
{
	if(Timer_GetMsDif(g_TouchCtx.DispTime, Timer_GetMs()) >= TOUCH_TIMEOUT)
	{
		g_TouchCtx.DispTime = Timer_GetMs();

		//登录后长时间不操作返回首页
		switch(g_TouchCtx.longTimeReturnHomePage)
		{
			case 1:
				g_TouchCtx.longTimeReturnHomePage = 0;//置0
				
				if(g_Para.basic.LANG == ENGLISH)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_E;
				}
				else if(g_Para.basic.LANG == RUSSIAN)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_R;
				}
				else if(g_Para.basic.LANG == CHINESE)
				{
					g_TouchCtx.SetCurrentPageNum = SCR_OVERVIEW_C;
				}
				
				WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);//翻页	
				KeyCodeCtrl(&g_TouchCtx, 0x09);//小键盘消失
				g_TouchCtx.LogStat = NOT_LOG_IN;//退出登录状态
				break;
			case 2:
				if(g_TouchCtx.DispDly) {
					g_TouchCtx.DispDly--;
				}else {
					g_TouchCtx.longTimeReturnHomePage = 1;
				}
				break;
		}
		
		//2S后清空提示信息
		g_TouchCtx.T5sCnt++;
		if(g_TouchCtx.T5sCnt >= (5000 / TOUCH_TIMEOUT))
		{
			g_TouchCtx.T5sCnt = 0;
			if(g_TouchCtx.ClearParaErrHint == 1)
			{
				g_TouchCtx.ClearParaErrHint = 0;
				if(g_Para.basic.LANG == ENGLISH)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_E[0], 32);
				}else if(g_Para.basic.LANG == RUSSIAN)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8*)UnicodeInputDataHint_R[0], 62);
				}else if(g_Para.basic.LANG == CHINESE)
				{
					WrText2LcdDataReg(&g_TouchCtx, LAB_HINT, (u8 *)InputDataHint_C[0], 32);
				}		
			}

			RdLcdPage(&g_TouchCtx);//读取当前页面
		}
		
		//当前设置页面和读取页面不一致
		if(g_TouchCtx.LcdChangePage == 1)
		{
			WrLcdPage(&g_TouchCtx, g_TouchCtx.SetCurrentPageNum);//翻页
			g_TouchCtx.LcdChangePage = 0;
		}

		//每15分钟对时
		if(g_Para.basic.CenterLine)
		{
			g_TouchCtx.T15mincnt++;	
			if(g_TouchCtx.T15mincnt >= (900000 / TOUCH_TIMEOUT)) //900000
			{
				g_TouchCtx.T15mincnt = 0;
				RdLcdRTC(&g_TouchCtx);
			}
		}
		//实时刷显
		fnShowScreen();
	}
}

/**
 * @brief	对收到帧解析
 * @param   None
 * @return  None
 */
void TOUCH_Unpack(void)
{
	static u8 Head1=0, Head2=0, len=0, DataLen=0;
	u8 rx_data;
	u16 CRCValue;
	
	while(g_Uart4RcvQueue.tail != g_Uart4RcvQueue.head)
	{
		rx_data = g_Uart4RcvQueue.queue[g_Uart4RcvQueue.head++];// 读取缓冲区字符
		if( g_Uart4RcvQueue.head >= UART_RX_LEN) 	// 包头循环
		{ 
			g_Uart4RcvQueue.head = 0;
		}
		
		if(Head1==0x5A && Head2==0xA5)
		{
			if(len==2) {
				DataLen = rx_data;
				if((DataLen <= 2) || (DataLen >= (MAX_TSFRAME_LEN - 3)) )//数据长度 = 指令+数据+校验的字节，必定大于2
				{
					Head1=0;
					Head2=0;
					len=0;
					DataLen=0;
				}else {
					g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len++] = DataLen;
				}			
			} else {
				g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len++] = rx_data;
				if(len >= MAX_TSFRAME_LEN) {
					Head1=0;
					Head2=0;
					len=0;
					DataLen=0;
				}
				else if(len >= (DataLen+3))
				{
					CRCValue = TOUCH_ModbusCRC(&g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][3],(DataLen - 2));
					CRCValue = Big2Small(CRCValue);
					if(  (((CRCValue>>8)&0xff) == g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len-2])
					   &&((CRCValue&0xff) ==  g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len-1])
					  ) 
					{
						g_TouchRxQueue.Rin++;
						if(g_TouchRxQueue.Rin >= MAX_RXBUF_NUMS){	//优化取余% //20220718, scf.
							g_TouchRxQueue.Rin = 0;
						}
					
						if(g_TouchRxQueue.Nums < MAX_RXBUF_NUMS) {
							g_TouchRxQueue.Nums++;
						}
						Head1=0;
						Head2=0;
						len=0;
						DataLen=0;
					} else {
						Head1=0;
						Head2=0;
						len=0;
						DataLen=0;
					}						
				}
			}
		} else {
			if(Head1!=0x5A) {
				if(rx_data==0x5A) {
					Head1 = 0x5A;
					len   = 0;//每次开始检测帧头时，len清零。
					g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len++] = Head1;
				}
			} else {
////				if(Head2!=0xA5)
////				{
					if(rx_data==0xA5) {
						Head2 = 0xA5;
						g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rin][len++] = Head2;
					} else {
						Head1=0;
						Head2=0;
						len=0;
						DataLen=0;
					}
////				}
			}
		} 
	}
}

void TouchRcvProcess(void)
{
	TOUCH_Unpack();
	
	if(g_TouchRxQueue.Nums != 0)
	{
		switch(g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rout][3])             			// 命令码   buf[3]
		{
			case CMD_READ_DATA:      			// 0x83
				if(Timer_GetMsDif(g_TouchCtx.TouchValueTime, Timer_GetMs()) >= 250)
				{
					g_TouchCtx.TouchValueTime = Timer_GetMs();
					DealRdLcdDataReg(g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rout]);
				}
				g_TouchCtx.DispDly = (1000/TOUCH_TIMEOUT) * 60 * 5; //2*60*5;  //5分钟
				g_TouchCtx.longTimeReturnHomePage = 2;
				break;
			case CMD_READ_LCDREG:    			// 0x81
			//	DealRdLcdCtrlReg(g_TouchRxQueue.RxBuf[g_TouchRxQueue.Rout]);
				break;
		}
		
		g_TouchRxQueue.Rout++;
		if(g_TouchRxQueue.Rout >= MAX_RXBUF_NUMS){	//优化取余% //20220718, scf.
			g_TouchRxQueue.Rout = 0;
		}
		g_TouchRxQueue.Nums--;
	}
}

void TouchSndProcess(void)
{
	if(g_TouchTxQueue.Txnums != 0)
	{
		//上一个字节发送完毕后,再发送下一个字节
		if(USART_SendDataStu(COM_TOUCH) == 1)
		{
			USART_SendDat(COM_TOUCH, g_TouchTxQueue.TxBuf[g_TouchTxQueue.Txout]);
			
			g_TouchTxQueue.Txout++;
			if(g_TouchTxQueue.Txout >= TOUCH_TX_LEN){
				g_TouchTxQueue.Txout = 0;
			}
			g_TouchTxQueue.Txnums--;
		}
	}else
	{
		//当出现数据超量导致的in和out不匹配时,将其更新为同一值
		g_TouchTxQueue.Txout = g_TouchTxQueue.Txin;
	}
}

void TOUCH_init(void)
{
	initTouchCtx();
	initTouchTime();
}

// =======================================================================================================
// 描述：应用任务 此处用作任务模板				       
// ======================================================================================================
void TOUCH_process(void)														//Edi-->LCD控制程序入口
{
	TouchRcvProcess();	//数据接收队列-接收和解析
	TouchSndProcess();	//数据发送队列-在大循环中执行发送,每次发送一个字节
	DealWithDisplay();	//显示处理
}
