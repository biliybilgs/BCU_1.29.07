#include "sdcard.h"
#include "string.h"	 
#include "sd_driver.h"
#include "exfuns.h"
#include "ff.h"  
#include "diskio.h"
#include <stdio.h>
#include "main.h"
#include "IIC.h"
#include "DataSave.h"
//#include "stmflash.h"
//#include "iap.h"
#include "timer.h"
#include "rtc.h"
#include "Pack.h"
#include "Alarm.h"


extern u16 m_u16BalState;//电池均衡过程状态机

SD_CardInfo SDCardInfo;									//SD卡信息

//文件类型定义
FATFS Fatfs;		//定义文件系统注册指针
FIL File_BCU;	//定义文件指针

//数据转存使用
u16 SaveToBuf[SD_SAVE_BUF_LEN];
u16 ReadLen=0;
u16 WriteLen=0;
u32 ReadSdNum=0, WriteSdNum=0, FilePtr=0;

////
union TF_STATUS	TF_Sta;
char *DriveLetter;		//盘符指针
u32 FileSize;


u8 s_RecStep = SD_STEP_RECORD;	//运行步骤
u8 s_FrmType = SD_FRM_TYPE_PARAM;	//存储的数据帧分类

////

//路径定义
//char *BCUSoftWare = "0:1.txt";	//"0:ECUBE/BMS-CTRL.bin";
char *BCUSoftWare = "0:1.bin";	//"0:ECUBE/BMS-CTRL.bin";
char FileName[30] = "0:2022_05_12 10_11_12.bin";//

void SDCard_Init(void)
{
	TF_Sta.All = 0;
	DriveLetter = "0:";
	
	g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady = SD_FileReady();//
	s_FrmType = SD_FRM_TYPE_SYS;	//存储的数据帧分类
}

/**
 * @brief  Mount initialization, open file
 * @param  None
 * @return 1 ok; other fail
 */
u8 SD_FileReady(void)
{
	u8 MStep;				//运行步骤
	u8 ret = 0;
	FRESULT res;
	struct tm RealTime;	
	
	u32 s_T_SD_startA = 0;
	u32 s_T_SD_endA  = 0;
	
	s_T_SD_startA = s_T_SD_startA;
	s_T_SD_startA = Timer_GetHalfMs();
	
	RealTime = Time_GetCalendarTime();
	
	MStep = SD_STEP_NONE;
	while(MStep <= SD_STEP_OPEN_FILE)
	{
		switch(MStep)
		{
		case SD_STEP_NONE:
			MStep = SD_STEP_MOUNT_DEVICE;//开始挂载SD卡
			break;
		case SD_STEP_MOUNT_DEVICE://SD卡硬件初始化
			ret = disk_initialize(SD_TYPE_MMC);
			if(ret) {
				TF_Sta.Bits.TFCardInitSuccess = 0;//初始化失败
				MStep = SD_STEP_MOUNT_DEVICE_ERR;
			}else {
				TF_Sta.Bits.TFCardInitSuccess = 1;//初始化成功
				MStep = SD_STEP_MOUNT_FATFS;
			}
			break;
		case SD_STEP_MOUNT_FATFS://给磁盘挂载文件系统
			res = f_mount(&Fatfs, "0:", 1);
			if(res == FR_OK) {	//成功
				TF_Sta.Bits.MountFATSuccess = 1;
				MStep = SD_STEP_OPEN_FILE;
			} else {	//失败
				TF_Sta.Bits.MountFATSuccess = 0;
				MStep = SD_STEP_MOUNT_FATFS_ERR;
			}
			break;
		case SD_STEP_OPEN_FILE:
			sprintf(FileName, "0:%04d_%02d_%02d %02d_%02d_%02d.bin",  
					RealTime.tm_year, RealTime.tm_mon, RealTime.tm_mday,
					RealTime.tm_hour, RealTime.tm_min, RealTime.tm_sec);
		
			res = f_open(&File_BCU, FileName, FA_OPEN_ALWAYS | FA_READ | FA_WRITE);
			if(res == FR_OK)
			{
			////g_TerminalData.Flag.Bits.TF_Rd_Up_BCU_Start = 1;//文件准备就绪标志
				
				//得到文件大小(字节数)
				FileSize = File_BCU.fsize;
				res = f_lseek(&File_BCU, FileSize);//移动文件指针到文件末尾
				
				MStep = SD_STEP_RECORD;
			}else
			{
				MStep = SD_STEP_OPEN_FILE_ERR;
			}
			break;
		case SD_STEP_MOUNT_DEVICE_ERR:
		case SD_STEP_MOUNT_FATFS_ERR:
		case SD_STEP_OPEN_FILE_ERR:
			MStep = SD_STEP_RECORD_END;
			break;
		default:
			MStep = SD_STEP_RECORD_END;
			break;
		}
	}
	
	if(MStep == SD_STEP_RECORD) 
	{
		s_T_SD_endA  = Timer_GetHalfMs();
		fnWarnRecStore(SD_CARD_STA, SD_STA_READY);//SD卡就绪

		s_T_SD_endA  = Timer_GetHalfMs();
		s_T_SD_endA = s_T_SD_endA;		
		return 1;
	} else {
		return 0;
	}
}

// =======================================================================================================
//void SDCard_Task(void *p_arg)
// 描述：应用任务 此处用作任务模板				       
// ======================================================================================================
void SDCard_Task(void)														//Edi-->LCD控制程序入口
{
	FRESULT res;
//	static u8 s_RecStep = SD_STEP_RECORD;	//运行步骤
	static u32 s_T_SD = 0;
	struct tm RealTime;	
	u32 s_T_SD_start = 0;
	u32 s_T_SD_start2 = 0;
	u32 s_T_SD_end  = 0;
	
	s_T_SD_start = Timer_GetHalfMs();
	s_T_SD_start = s_T_SD_start;
	s_T_SD_start2 = s_T_SD_start2;
	
	if(1 != g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady) {
		return;//文件未就绪
	}
	
	switch(s_RecStep)
	{
	case SD_STEP_RECORD://数据记录
		if(Timer_GetMsDif(s_T_SD, Timer_GetMs()) >= SD_RECORD_INTERVAL)	//每隔 ms采集一项数据
		{
			s_T_SD_start2 = Timer_GetHalfMs();
			s_T_SD = Timer_GetMs();
			FilePtr = File_BCU.fptr;	//文件读取指针
			if(PACK_BAL_IDEL != m_u16BalState)
			{
				s_T_SD -= SD_RECORD_INTERVAL;//为了下次直接判断，而不用再等SD_RECORD_INTERVAL
			}else if((FilePtr) > (1693244))//1693244 = (1653.75KB = 1693440) - 196, 关闭文件，重新新建文件
			{
				res = f_close(&File_BCU);//关闭文件
				s_T_SD = s_T_SD + 2001 - SD_RECORD_INTERVAL;//这次去新建文件，然后2s后再记录，而不用再等SD_RECORD_INTERVAL
				s_RecStep = SD_STEP_NEW_FILE;
			}else	//写入数据
			{
////				ReadLen = FileSize;// - FilePtr;
////				//读取文件
////				res |= f_read(&File_BCU, SaveToBuf, ReadLen, &ReadSdNum);
					
				switch(s_FrmType)//存储的数据帧分类
				{
				case SD_FRM_TYPE_PARAM://参数
					s_FrmType = SD_FRM_TYPE_SYS;
					break;
				case SD_FRM_TYPE_ALARM://告警数据
					s_FrmType = SD_FRM_TYPE_SYS;
					break;
				case SD_FRM_TYPE_SYS://系统数据
					SD_RecordSys();
					break;
				}
			}
		}
		break;		
	case SD_STEP_NEW_FILE://新建文件
		RealTime = Time_GetCalendarTime();
		sprintf(FileName, "0:%04d_%02d_%02d %02d_%02d_%02d.bin",  
				RealTime.tm_year, RealTime.tm_mon, RealTime.tm_mday,
				RealTime.tm_hour, RealTime.tm_min, RealTime.tm_sec);
	
		res = f_open(&File_BCU, FileName, FA_OPEN_ALWAYS | FA_READ | FA_WRITE);
		if(res == FR_OK)
		{
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady = 1;//文件准备就绪标志
			
			FileSize = File_BCU.fsize;//得到文件大小(字节数)
			res = f_lseek(&File_BCU, FileSize);//移动文件指针到文件末尾
			
		//	fnWarnRecStore(SD_CARD_STA, SD_STA_NEW_FILE);//新建文件
			s_RecStep = SD_STEP_RECORD;
		}else
		{
			fnWarnRecStore(SD_CARD_STA, SD_STA_NEW_FILE_FAIL);//新建文件失败
			g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady = 0;//文件准备就绪标志 清零
			s_RecStep = SD_STEP_RECORD_END;
		}
		break;
	case SD_STEP_RECORD_FAULT:
		res = f_close(&File_BCU);//关闭文件
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady = 0;//文件准备就绪标志 清零
		s_RecStep = SD_STEP_RECORD_END;
		break;
	case SD_STEP_RECORD_FINISH:
////			f_unlink(BCUSoftWare);//升级完成,删除BMS-CTRL.bin文件,防止下次上电启动重复升级
		res = f_close(&File_BCU);//关闭文件
		g_Data.Sys.BattAlarmSta.OtherSta.Bit.FileReady = 0;//文件准备就绪标志 清零
		s_RecStep = SD_STEP_RECORD_END;
		break;
	case SD_STEP_RECORD_END:
		s_RecStep = SD_STEP_RECORD_END;
		break;
	}
	
	s_T_SD_end  = Timer_GetHalfMs();
	s_T_SD_end = s_T_SD_end;
}


/**
 * @brief  record system data
 * @param  None
 * @return None
 */
void SD_RecordSys(void)
{
	FRESULT res;
	s16  s16Len;
	struct tm RealTime;
	u8 i;
	
	s16Len = 0;
	
	SaveToBuf[s16Len++] = 0xBBAA;
	SaveToBuf[s16Len++] = SD_FRM_TYPE_SYS;
	
	RealTime = Time_GetCalendarTime();
	SaveToBuf[s16Len++] = RealTime.tm_year;
	SaveToBuf[s16Len++] = (RealTime.tm_mon<<8) + RealTime.tm_mday;
	SaveToBuf[s16Len++] = (RealTime.tm_hour<<8) + RealTime.tm_min;
	SaveToBuf[s16Len++] = RealTime.tm_sec;

	SaveToBuf[s16Len++] = g_Data.Sys.VoltPos;//0.1V
	SaveToBuf[s16Len++] = g_Data.Sys.VoltNeg;
	SaveToBuf[s16Len++] = g_Data.Sys.CoreVoltPos;//0.1V
	SaveToBuf[s16Len++] = g_Data.Sys.CoreVoltNeg;
	
	SaveToBuf[s16Len++] = g_Data.Sys.DisAndChgCurrPos;//0.1A，正:放电；负：充电。
	SaveToBuf[s16Len++] = g_Data.Sys.DisAndChgCurrNeg;
	
	SaveToBuf[s16Len++] = g_Data.Sys.SocPos;
	//0:上电; 1:自检; 2:静置; 3:充电; 4:放电; 5:待充电; 6:待放电; 7:锁定
	SaveToBuf[s16Len++] = g_Data.Sys.gbBattSta;
	SaveToBuf[s16Len++] = g_Data.Sys.Temp[0];//0.1℃
	
	SaveToBuf[s16Len++] = g_Data.Sys.CanntChgEn;//禁止充电使能.0x55:禁止，其他无效
	SaveToBuf[s16Len++] = g_Data.Sys.CanntDisEn;//禁止放电使能
	for(i=0; i<20; i++) {
		SaveToBuf[s16Len++] = g_Data.Sys.PackVolt[i];//电池包电压=16节单体电压之和
	}
	
	SaveToBuf[s16Len++] = g_Data.Sys.ChgLimitVoltPos;//0.1V, 正 充电电压 限值
	SaveToBuf[s16Len++] = g_Data.Sys.ChgLimitVoltNeg;//0.1V, 负 充电电压 限值
	SaveToBuf[s16Len++] = g_Data.Sys.ChgLimitCurrPos;//0.1A，正 充电电流 限值
	SaveToBuf[s16Len++] = g_Data.Sys.ChgLimitCurrNeg;//0.1A，负 充电电流 限值
	
	SaveToBuf[s16Len++] = g_Data.Sys.DisLimitVoltPos;//0.1V, 正 放电电压 限值
	SaveToBuf[s16Len++] = g_Data.Sys.DisLimitVoltNeg;//0.1V, 负 放电电压 限值
	SaveToBuf[s16Len++] = g_Data.Sys.DisLimitCurrPos;//0.1A，正 放电电流 限值
	SaveToBuf[s16Len++] = g_Data.Sys.DisLimitCurrNeg;//0.1A，负 放电电流 限值
	
	SaveToBuf[s16Len++] = g_Data.Sys.CellMax;		//单体最高电压
	SaveToBuf[s16Len++] = g_Data.Sys.CellMaxPack;	//最高单体所在PACK
	SaveToBuf[s16Len++] = g_Data.Sys.CellMaxPackNum;//最高单体编号
	
	SaveToBuf[s16Len++] = g_Data.Sys.CellMin;		//单体最低电压
	SaveToBuf[s16Len++] = g_Data.Sys.CellMinPack;	//最低单体所在PACK
	SaveToBuf[s16Len++] = g_Data.Sys.CellMinPackNum;//最低单体编号
	
	SaveToBuf[s16Len++] = g_Data.Sys.BatMaxTemp;		//电池最高温度(自己计算) 
	SaveToBuf[s16Len++] = g_Data.Sys.MaxTempInPack;		//最高温度单体所在PACK
	SaveToBuf[s16Len++] = g_Data.Sys.MaxTempInPackNum;	//最高温度单体编号
	
	SaveToBuf[s16Len++] = g_Data.Sys.BatMinTemp;		//电池最高温度(自己计算) 	
	SaveToBuf[s16Len++] = g_Data.Sys.MinTempInPack;		//最低温度单体所在PACK
	SaveToBuf[s16Len++] = g_Data.Sys.MinTempInPackNum;	//最低温度单体编号
	
	SaveToBuf[s16Len++] = g_Data.Sys.ChgCntToday;//当日充电次数
	SaveToBuf[s16Len++] = g_Data.Sys.DisCntToday;//当日放电次数
	SaveToBuf[s16Len++] = g_Data.Sys.ChgCntTotal;//总充电次数
	SaveToBuf[s16Len++] = g_Data.Sys.DisCntTotal;//总放电次数
	
	SaveToBuf[s16Len++] = g_Data.Sys.ChgPowerToday;//当日充电能量
	SaveToBuf[s16Len++] = g_Data.Sys.DisPowerToday;//当日放电能量
	SaveToBuf[s16Len++] = ( g_Data.Sys.ChgPowerTotal & 0xFFFF);//总充电能量
	SaveToBuf[s16Len++] = ((g_Data.Sys.ChgPowerTotal>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.DisPowerTotal & 0xFFFF);//总放电能量
	SaveToBuf[s16Len++] = ((g_Data.Sys.DisPowerTotal>>16) & 0xFFFF);
	
	SaveToBuf[s16Len++] = g_Data.Sys.CellAvgVolt;	//0.001V,总单体平均电压
	
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattCheckSta.VoltSta.All & 0xFFFF);//check status
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattCheckSta.VoltSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattCheckSta.CurrSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattCheckSta.CurrSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattCheckSta.TempSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattCheckSta.TempSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattCheckSta.OtherSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattCheckSta.OtherSta.All>>16) & 0xFFFF);
	
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattAlarmSta.VoltSta.All & 0xFFFF);//alarm status
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattAlarmSta.VoltSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattAlarmSta.CurrSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattAlarmSta.CurrSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattAlarmSta.TempSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattAlarmSta.TempSta.All>>16) & 0xFFFF);
	SaveToBuf[s16Len++] = ( g_Data.Sys.BattAlarmSta.OtherSta.All & 0xFFFF);//
	SaveToBuf[s16Len++] = ((g_Data.Sys.BattAlarmSta.OtherSta.All>>16) & 0xFFFF);
	
	SaveToBuf[s16Len++] = ( g_Data.Sys.PackCommErrAlm & 0xFFFF);//包通讯指示，bit == 1时，指示通讯故障
	SaveToBuf[s16Len++] = ((g_Data.Sys.PackCommErrAlm>>16) & 0xFFFF);
	
	SaveToBuf[s16Len++] = ( g_Data.Sys.RelayStu.InRelayStu.All & 0xFFFF);//输入IO状态，bit == 1时，故障
	SaveToBuf[s16Len++] = ((g_Data.Sys.RelayStu.InRelayStu.All>>16) & 0xFFFF);
////	SaveToBuf[s16Len++] = ( g_Data.Sys.RelayStu.OutRelayStu\ & 0xFFFF);//输出IO状态，bit == 1时，故障
////	SaveToBuf[s16Len++] = ((g_Data.Sys.RelayStu.OutRelayStu>>16) & 0xFFFF);
	
	SaveToBuf[s16Len++] = g_Data.Sys.ModeSwichCnt;
	for(i=0; i<8; i++) {
		SaveToBuf[s16Len++] = g_Data.Sys.ModeSwichChk[i];
	}
	
	//check sum
	SaveToBuf[s16Len] = 0;
	for(i=0; i<s16Len; i++) {
		SaveToBuf[s16Len] += SaveToBuf[i];
	}
	s16Len++;
	
	if(s16Len < SD_SAVE_BUF_LEN) {
		WriteLen = (s16Len<<1);
		res = f_write(&File_BCU, SaveToBuf, WriteLen, &WriteSdNum);
		
		if(WriteSdNum < WriteLen) {
			fnWarnRecStore(SD_CARD_STA, SD_STA_MEMORY_FULL);//检测磁盘已满
			s_RecStep = SD_STEP_RECORD_FAULT;
			return;
		}
		
		if(res != FR_OK) {
			fnWarnRecStore(SD_CARD_STA, SD_STA_WRITE_FAIL);//写入失败
			s_RecStep = SD_STEP_RECORD_FAULT;
			return;
		}
		
		res = f_sync(&File_BCU);//冲洗一个写文件的缓存信息(保存数据)
		if(res != FR_OK) {
			fnWarnRecStore(SD_CARD_STA, SD_STA_SAVE_FAIL);//保存失败
			s_RecStep = SD_STEP_RECORD_FAULT;
			return;
		}
	}
}
