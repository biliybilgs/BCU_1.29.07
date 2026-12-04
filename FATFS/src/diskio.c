#include "diskio.h"
#include "sd_driver.h"
#include <string.h>
#include <main.h>
#include "stdio.h"
#include "malloc.h"
#include "rtc.h"

/* Definitions of physical drive number for each drive */
#define DEV_RAM		1	/* 表示RAM存储芯片等类型 */
#define DEV_MMC		0	/* 表示是MMC卡接口,也就是SD卡 */
#define DEV_USB		2	/* 表示是USB存储设备的接口 */

#define SECTOR_SIZE 		512		/* SD卡的每个扇区为512字节 */
#define BUFFER_WORD_SIZE 	SECTOR_SIZE >> 2	/* 128个32位缓存区存放512个字节 */

/*******************************************************************************
* Function Name  : disk_status
* Description    : 获得磁盘状态
* Input          : pdrv  --物理驱动器号以标识驱动器
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写,用一个数字代表文件硬件类型
*******************************************************************************/
DSTATUS disk_status(u8 pdrv)
{ 
	if(pdrv == DEV_MMC)
	{
		return RES_OK;	
	}

	return STA_NOINIT;	
} 

/*******************************************************************************
* Function Name  : disk_initialize
* Description    : 初始化
* Input          : pdrv  --待初始化的物理驱动器号
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写,用一个数字代表文件硬件类型
disk_initialize 函数返回一个磁盘状态作为结果.磁盘状态的详情,参考 disk_status 函数.
disk_initialize 函数初始化一个物理驱动器.函数成功后,返回值中的 STA_NOINIT 标志被清除.
disk_initialize 函数被 FatFs 模块在卷挂载过程中调用,去管理存储介质的改变.
当 FatFs 模块起作用时,或卷上的 FAT 结构可以被瓦解时,应用程序不能调用该函数.
可以使用 f_mount 函数去重新初始化文件系统
*******************************************************************************/
DSTATUS disk_initialize (u8 pdrv)
{
	u8 res=0;
	
	switch(pdrv)
	{
		case DEV_MMC:	//SD卡
			
			res = SD_Init();//SD卡初始化 
		
			break;
		default:
			res = 1;
			break;
	}	
	
	if(res)
	{
		return STA_NOINIT;	//初始化失败
	}else
	{
		return RES_OK;		//初始化成功 
	}
} 

/*******************************************************************************
* Function Name  : disk_read
* Description    : 读扇区
* Input          : pdrv		磁盘编号0
* Input          : *buff	数据接收缓冲首地址
* Input          : sector	扇区地址
* Input          : count	需要读取的扇区数(1-255)
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写
*******************************************************************************/
DRESULT disk_read (BYTE pdrv, BYTE *buff, DWORD sector, UINT count)
{
	u8 res=0;
	
    if (!count)
	{
		return RES_PARERR;	//count不能等于0，否则返回参数错误	
	}
	
	switch(pdrv)
	{
		case DEV_MMC://SD卡
			
			if(count==1)
			{
				//读一个扇区
				res = SD_ReadSingleBlock(sector ,(&buff[0]));
			}else
			{
				//读多个扇区
				res = SD_ReadMultiBlock(sector,(&buff[0]),count);
			}
		
			while(res)//读数据出错
			{
				res = SD_Init();	//重新初始化SD卡
				if(res == 0)
				{
					if(count==1)
					{
						//读一个扇区
						SD_ReadSingleBlock(sector ,(&buff[0]));
					}else
					{
						//读多个扇区
						SD_ReadMultiBlock(sector,(&buff[0]),count);
					} 
				}else {
					res = 1; 
					break;
				}
			}
			break;
		default:
			res = 1;
			break;
	}
	
   //处理返回值，将SPI_SD_driver.c的返回值转成ff.c的返回值
    if(res == 0)
	{
		return RES_OK;	
	}else
	{
		return RES_ERROR;	
	}   
}

/*******************************************************************************
* Function Name  : disk_write
* Description    : 写扇区
* Input          : pdrv		磁盘编号0
* Input          : *buff	发送数据首地址
* Input          : sector	扇区地址
* Input          : count	需要读取的扇区数(1-255)
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写
*******************************************************************************/
#if _USE_WRITE
DRESULT disk_write (BYTE pdrv, const BYTE *buff, DWORD sector, UINT count)
{
	u8 res=0;
	
    if (!count)
	{
		return RES_PARERR;	//count不能等于0，否则返回参数错误	
	}
	
	switch(pdrv)
	{
		case DEV_MMC://SD卡
			
			if(count==1)
			{
				//写一个扇区
				res = SD_WriteSingleBlock(sector ,(&buff[0]));
			}else
			{
				//写多个扇区
				res = SD_WriteMultiBlock(sector,(&buff[0]),count);
			}
		
			while(res)//写出错
			{
				res = SD_Init();	//重新初始化SD卡
				if(res == 0)
				{
					if(count==1)
					{
						SD_WriteSingleBlock(sector ,(&buff[0]));
					}else
					{
						SD_WriteMultiBlock(sector,(&buff[0]),count);
					}
				} else {
					res = 1; 
					break;
				}
			}
			break;
		default:
			res=1; 
			break;
	}
	
    //处理返回值，将SPI_SD_driver.c的返回值转成ff.c的返回值
    if(res == 0x00)
	{
		return RES_OK;	
	}else
	{
		return RES_ERROR;	
	}
}
#endif

/*******************************************************************************
* Function Name  : disk_ioctl
* Description    : 其他表参数的获得-控制设备特定的功能以及磁盘读写以外的其它功能
* Input          : pdrv		磁盘编号
* Input          : cmd		控制代码
* Input          : *buff	发送/接收缓冲区指针
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写
FatFs 模块只使用下述与设备无关的命令,没有使用任何设备相关功能.
命令  				描述 
GET_SECTOR_SIZE 	返回驱动器的扇区大小赋给 Buffer 指向的 WORD 变量。在单个扇区大小配置中(_MAX_SS  为  512) ，不需要该命令。
GET_SECTOR_COUNT  	返回总扇区数赋给 Buffer 指向的 DWORD 变量。只在 f_mkfs 函数中，使用了该命令。 
GET_BLOCK_SIZE  	返回以扇区为单位的存储阵列的擦除块大小赋给 Buffer 指向的 DWORD 变量。当擦除块大小未知或是磁盘设备时，返回 1 。只在 f_mkfs 函数中，使用了该命令
*******************************************************************************/
#if _USE_IOCTL
DRESULT disk_ioctl (BYTE pdrv, BYTE cmd, void *buff)
{
	DRESULT res;
	
	if(pdrv==DEV_MMC)//SD卡
	{
	    switch(cmd)
	    {
		    case CTRL_SYNC:
				res = RES_OK; 
			break;	 
		    case GET_SECTOR_SIZE:
				*(DWORD*)buff = 512; 
		        res = RES_OK;
			break;	 
		    case GET_BLOCK_SIZE:
				*(WORD*)buff = SDCardInfo.CardBlockSize;
		        res = RES_OK;
			break;	 
		    case GET_SECTOR_COUNT:
		        *(DWORD*)buff = SDCardInfo.CardCapacity/512;
		        res = RES_OK;
			break;
		    default:
		        res = RES_PARERR;
			break;
	    }
	}else
	{
		res=RES_ERROR;//其他的不支持
	}
    return res;
}
#endif

/*******************************************************************************
* Function Name  : get_fattime
* Description    : 获取当前时间
* Input          : pdrv		磁盘编号
* Input          : cmd		控制代码
* Input          : *buff	发送/接收缓冲区指针
* Output         : 成功0，失败1
* Return         : 
* Note           : 需要改写
31-25: Year(0-127 从 1980 年开始算起), 
24-21: Month(1-12), 
20-16: Day(1-31)                                                                                                                                                                                                                                         
15-11: Hour(0-23), 
10-5: Minute(0-59), 
4-0: Second(0-29 *2),由此可见 FatFs 的时间分辨率为 2 秒
get_fattime 函数必须返回任何有效的时间,即使系统不支持实时时钟.
如果返回一个 0,则文件将没有一个有效的时间.
在只读配置中,不需要此函数.
*******************************************************************************/
                                                                                                                                                                                                                                                
DWORD get_fattime (void)
{	
	u32 TempTime;
	struct tm RealTime;	
	
	RealTime = Time_GetCalendarTime();
	
	TempTime = ((RealTime.tm_year - 1980)<<25);
	TempTime |= (RealTime.tm_mon<<21);
	TempTime |= (RealTime.tm_mday<<16);
	TempTime |= (RealTime.tm_hour<<11);
	TempTime |= (RealTime.tm_min<<5);
	TempTime |= (RealTime.tm_sec>>1);

	return TempTime;
}			 
//动态分配内存
void *ff_memalloc(UINT size)			
{
	return (void*)mymalloc(size);
}
//释放内存
void ff_memfree(void* mf)		 
{
	myfree(mf);
}
