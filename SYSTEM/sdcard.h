#ifndef __SDIO_SDCARD_H
#define __SDIO_SDCARD_H		

#include "stm32f10x.h" 	


#define SD_RECORD_INTERVAL	10000	//记录数据操作的间隔 ms


//SD卡状态记录的序号
#define SD_STA_READY			1	//就绪
#define SD_STA_NEW_FILE			2	//新建文件
#define SD_STA_MEMORY_FULL		3	//检测磁盘已满
#define SD_STA_WRITE_FAIL		4	//写入失败
#define SD_STA_NEW_FILE_FAIL	5	//新建文件失败
#define SD_STA_SAVE_FAIL		6	//保存失败

//存储的数据帧分类
#define SD_FRM_TYPE_PARAM	1	//参数
#define SD_FRM_TYPE_SYS		2	//系统数据
#define SD_FRM_TYPE_ALARM	3	//告警数据


//g_TerminalData.TF_Card.RunStep
#define SD_STEP_NONE				0	//空
#define SD_STEP_MOUNT_DEVICE		1	//挂载SD卡
#define SD_STEP_MOUNT_DEVICE_ERR	2	//挂载SD卡失败
#define SD_STEP_MOUNT_FATFS			3	//挂载FAT32系统
#define SD_STEP_MOUNT_FATFS_ERR		4	//挂载FAT32系统失败
#define SD_STEP_OPEN_FILE			5	//打开文件
#define SD_STEP_OPEN_FILE_ERR		6	//打开文件失败
#define SD_STEP_RECORD				7	//数据记录
#define SD_STEP_NEW_FILE			8	//新建文件
#define SD_STEP_RECORD_FAULT		9	//数据记录失败
#define SD_STEP_RECORD_FINISH		10	//数据记录完成
#define SD_STEP_RECORD_END			11	//数据记录结束

#define SD_SAVE_BUF_LEN		256	//向SD卡文件写入数据的缓冲区大小


__packed union TF_STATUS
{
	u16 All;
    __packed struct{
		unsigned ManualMount			:1;		//挂载SD卡
		unsigned ManualUnmount			:1;		//卸载SD卡
		unsigned TFCardInitSuccess		:1;		//TF卡初始化失败	
		unsigned MountFATSuccess		:1;		//磁盘挂载文件系统失败	
		unsigned ReadCapacitySuccess	:1;		//读取磁盘容量成功
		unsigned ReadCapacityFault		:1;		//读取磁盘容量失败			
		unsigned UnmountTFCard			:1;		//卸载SD卡
		unsigned ResdCfg_TF_Upgrade_BCU	:1;		//读取配置文件为SD卡升级
	}Bits;
};

#define DIRECT_NUM		20
#define DIRECT_NAME		48	//目录字符长度,最大48个字节

__packed typedef struct{
	char Count;						//当前目录文件和文件夹的数量
	char Type[DIRECT_NUM];			//当前目录每一个文件是:0文件,1文件夹
	char PathName[DIRECT_NUM][DIRECT_NAME];	//当前目录每一个文件路径+文件名称,例:PathName[1][0:ECUBE]->0:盘下扫描的到第2个目录为ECUBE名称的文件夹
	char FileName[DIRECT_NUM][DIRECT_NAME];
}FILE_TEYP;

__packed typedef struct{
	char Count;		//深度计数
	char Name[10][DIRECT_NAME];	//路径名称
}BACK_PATH;

typedef struct{
	union TF_STATUS	TFStatus;
	FILE_TEYP		FileType;
	BACK_PATH		BackPath;	//进入下一级目录时,将当前目录路径记录下来,例:进入'0:/ECUBE'文件夹时,记录当前路径'0:'和目录深度0,方便返回上一级时使用.
	
	u8 RunStep;				//运行步骤
	u8 TryCnt;				//多次尝试计数
	u8 ButtonReturnPosi;	//按键反馈
	char *DriveLetter;		//盘符指针

	u32 TotalCapacity;		//SD卡总容量
	u32 FreeCapacity;		//SD卡剩余容量

	u8 ItemBackFlag;		//返回上一级目录标志
	u8 BCUSoftwareUpgrade;
	u8 BMUSoftwareUpgrade;
	u8 ExportData;

	u32 ConfigFileSize;
	u32 FileSize;
	u32 BMUFirmwareSize;	
	
	char FilePath[DIRECT_NAME];		//用于显示文件的目录
	
	u8 ReadUpdataSwEndFlag;			//升级文件读取结束
	u32 SdTimer;
}TF_CARD_DATA;

//SDIO 各种错误枚举定义
typedef enum
{	 
	//特殊错误定义 
	SD_CMD_CRC_FAIL                    = (1), /*!< Command response received (but CRC check failed) */
	SD_DATA_CRC_FAIL                   = (2), /*!< Data bock sent/received (CRC check Failed) */
	SD_CMD_RSP_TIMEOUT                 = (3), /*!< Command response timeout */
	SD_DATA_TIMEOUT                    = (4), /*!< Data time out */
	SD_TX_UNDERRUN                     = (5), /*!< Transmit FIFO under-run */
	SD_RX_OVERRUN                      = (6), /*!< Receive FIFO over-run */
	SD_START_BIT_ERR                   = (7), /*!< Start bit not detected on all data signals in widE bus mode */
	SD_CMD_OUT_OF_RANGE                = (8), /*!< CMD's argument was out of range.*/
	SD_ADDR_MISALIGNED                 = (9), /*!< Misaligned address */
	SD_BLOCK_LEN_ERR                   = (10), /*!< Transferred block length is not allowed for the card or the number of transferred bytes does not match the block length */
	SD_ERASE_SEQ_ERR                   = (11), /*!< An error in the sequence of erase command occurs.*/
	SD_BAD_ERASE_PARAM                 = (12), /*!< An Invalid selection for erase groups */
	SD_WRITE_PROT_VIOLATION            = (13), /*!< Attempt to program a write protect block */
	SD_LOCK_UNLOCK_FAILED              = (14), /*!< Sequence or password error has been detected in unlock command or if there was an attempt to access a locked card */
	SD_COM_CRC_FAILED                  = (15), /*!< CRC check of the previous command failed */
	SD_ILLEGAL_CMD                     = (16), /*!< Command is not legal for the card state */
	SD_CARD_ECC_FAILED                 = (17), /*!< Card internal ECC was applied but failed to correct the data */
	SD_CC_ERROR                        = (18), /*!< Internal card controller error */
	SD_GENERAL_UNKNOWN_ERROR           = (19), /*!< General or Unknown error */
	SD_STREAM_READ_UNDERRUN            = (20), /*!< The card could not sustain data transfer in stream read operation. */
	SD_STREAM_WRITE_OVERRUN            = (21), /*!< The card could not sustain data programming in stream mode */
	SD_CID_CSD_OVERWRITE               = (22), /*!< CID/CSD overwrite error */
	SD_WP_ERASE_SKIP                   = (23), /*!< only partial address space was erased */
	SD_CARD_ECC_DISABLED               = (24), /*!< Command has been executed without using internal ECC */
	SD_ERASE_RESET                     = (25), /*!< Erase sequence was cleared before executing because an out of erase sequence command was received */
	SD_AKE_SEQ_ERROR                   = (26), /*!< Error in sequence of authentication. */
	SD_INVALID_VOLTRANGE               = (27),
	SD_ADDR_OUT_OF_RANGE               = (28),
	SD_SWITCH_ERROR                    = (29),
	SD_SDIO_DISABLED                   = (30),
	SD_SDIO_FUNCTION_BUSY              = (31),
	SD_SDIO_FUNCTION_FAILED            = (32),
	SD_SDIO_UNKNOWN_FUNCTION           = (33),
	//标准错误定义
	SD_INTERNAL_ERROR, 
	SD_NOT_CONFIGURED,
	SD_REQUEST_PENDING, 
	SD_REQUEST_NOT_APPLICABLE, 
	SD_INVALID_PARAMETER,  
	SD_UNSUPPORTED_FEATURE,  
	SD_UNSUPPORTED_HW,  
	SD_ERROR,  
	SD_OK = 0 
}SD_Error;	

//SD卡CSD寄存器数据		  
typedef struct
{
	u8  CSDStruct;            /*!< CSD structure */
	u8  SysSpecVersion;       /*!< System specification version */
	u8  Reserved1;            /*!< Reserved */
	u8  TAAC;                 /*!< Data read access-time 1 */
	u8  NSAC;                 /*!< Data read access-time 2 in CLK cycles */
	u8  MaxBusClkFrec;        /*!< Max. bus clock frequency */
	u16 CardComdClasses;      /*!< Card command classes */
	u8  RdBlockLen;           /*!< Max. read data block length */
	u8  PartBlockRead;        /*!< Partial blocks for read allowed */
	u8  WrBlockMisalign;      /*!< Write block misalignment */
	u8  RdBlockMisalign;      /*!< Read block misalignment */
	u8  DSRImpl;              /*!< DSR implemented */
	u8  Reserved2;            /*!< Reserved */
	u32 DeviceSize;           /*!< Device Size */
	u8  MaxRdCurrentVDDMin;   /*!< Max. read current @ VDD min */
	u8  MaxRdCurrentVDDMax;   /*!< Max. read current @ VDD max */
	u8  MaxWrCurrentVDDMin;   /*!< Max. write current @ VDD min */
	u8  MaxWrCurrentVDDMax;   /*!< Max. write current @ VDD max */
	u8  DeviceSizeMul;        /*!< Device size multiplier */
	u8  EraseGrSize;          /*!< Erase group size */
	u8  EraseGrMul;           /*!< Erase group size multiplier */
	u8  WrProtectGrSize;      /*!< Write protect group size */
	u8  WrProtectGrEnable;    /*!< Write protect group enable */
	u8  ManDeflECC;           /*!< Manufacturer default ECC */
	u8  WrSpeedFact;          /*!< Write speed factor */
	u8  MaxWrBlockLen;        /*!< Max. write data block length */
	u8  WriteBlockPaPartial;  /*!< Partial blocks for write allowed */
	u8  Reserved3;            /*!< Reserded */
	u8  ContentProtectAppli;  /*!< Content protection application */
	u8  FileFormatGrouop;     /*!< File format group */
	u8  CopyFlag;             /*!< Copy flag (OTP) */
	u8  PermWrProtect;        /*!< Permanent write protection */
	u8  TempWrProtect;        /*!< Temporary write protection */
	u8  FileFormat;           /*!< File Format */
	u8  ECC;                  /*!< ECC code */
	u8  CSD_CRC;              /*!< CSD CRC */
	u8  Reserved4;            /*!< always 1*/
}SD_CSD; 

//SD卡CID寄存器数据
typedef struct
{
	u8  ManufacturerID;       /*!< ManufacturerID */
	u16 OEM_AppliID;          /*!< OEM/Application ID */
	u32 ProdName1;            /*!< Product Name part1 */
	u8  ProdName2;            /*!< Product Name part2*/
	u8  ProdRev;              /*!< Product Revision */
	u32 ProdSN;               /*!< Product Serial Number */
	u8  Reserved1;            /*!< Reserved1 */
	u16 ManufactDate;         /*!< Manufacturing Date */
	u8  CID_CRC;              /*!< CID CRC */
	u8  Reserved2;            /*!< always 1 */
} SD_CID;	

//SD卡信息,包括CSD,CID等数据
typedef struct
{
  SD_CSD SD_csd;
  SD_CID SD_cid;
  long long CardCapacity;  	//SD卡容量,单位:字节,最大支持2^64字节大小的卡.
  u32 CardBlockSize; 		//SD卡块大小	
  u16 RCA;					//卡相对地址
  u8 CardType;				//卡类型
} SD_CardInfo;
extern SD_CardInfo SDCardInfo;//SD卡信息	

//SD卡状态
typedef enum
{
	SD_CARD_READY                  = ((uint32_t)0x00000001),
	SD_CARD_IDENTIFICATION         = ((uint32_t)0x00000002),
	SD_CARD_STANDBY                = ((uint32_t)0x00000003),
	SD_CARD_TRANSFER               = ((uint32_t)0x00000004),
	SD_CARD_SENDING                = ((uint32_t)0x00000005),
	SD_CARD_RECEIVING              = ((uint32_t)0x00000006),
	SD_CARD_PROGRAMMING            = ((uint32_t)0x00000007),
	SD_CARD_DISCONNECTED           = ((uint32_t)0x00000008),
	SD_CARD_ERROR                  = ((uint32_t)0x000000FF)
}SDCardState;



void SDCard_Init(void);
u8 SD_FileReady(void);
void SDCard_Task(void);
void SD_RecordSys(void);


#endif 
