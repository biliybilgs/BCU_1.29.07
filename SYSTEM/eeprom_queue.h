/****************************************Copyright (c)**************************************************

**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef _EEPROM_QUEUE_H
#define _EEPROM_QUEUE_H

#ifdef __cplusplus
extern "C" {
#endif	
////#include "config.h"
#include "stm32f10x.h"
	
#ifndef NOT_OK
#define NOT_OK              0xff                        /* 参数错误                                     */
#endif

#define QUEUE_FULL          8                           /* 队列满                                       */
#define QUEUE_EMPTY         4                           /* 无数据                                       */
#define QUEUE_OK            1                           /* 操作成功                                     */
#define QUEUE_OK_2          3                           /* 操作成功*/

#define Q_WRITE_MODE        1                           /* 操作成功                                     */
#define Q_WRITE_FRONT_MODE  2                           /* 操作成功 */
	
enum{
	LOOP_ENABLE=0,
	LOOP_DISABLE=0x55,
};

//#endif

typedef struct {
    u32    validflag;						  /* 队列有效标记*/
		u32    EepAddrOffset;					/* 铁电基地址 */
		u8			DevAddr;								//芯片地址

    u32     Out;                   /* 指向数据输出位置         */
    u32     In;                    /* 指向数据输入位置         */
    u32     End;                   /* 指向Buf的结束位置        */
    u16    NData;                  /* 队列中数据个数           */
    u16    MaxData;                /* 队列中允许存储的数据个数 */
		u16	  UpMaxData;			  			//数据循环标志
    u16	  DataSize;			      		//处理队列元素大小
    u8     (* ReadEmpty)();        /* 读空处理函数             */
    u8     (* WriteFull)();        /* 写满处理函数             */
    u32     Buf;                 /* 存储数据的空间           */
} EDataQueue;



#ifndef IN_QUEUE



u8 EQueueCreate(				u8 DevAddr,
													u32 addr,
													void *Buf,
                          u32 SizeOfBuf,
						  						u16 dataSize,
                          u8 (* ReadEmpty)(),
                          u8 (* WriteFull)()
                          );
/*********************************************************************************************************
** 函数名称: QueueCreate
** 功能描述: 初始化数据队列
** 输　入: Buf      ：为队列分配的存储空间地址
**         SizeOfBuf：为队列分配的存储空间大小（字节）
**         ReadEmpty：为队列读空时处理程序
**         WriteFull：为队列写满时处理程序
** 输　出: NOT_OK  :参数错误
**         QUEUE_OK:成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern u8 EQueueRead(u8 *Ret, void *Buf);
/*********************************************************************************************************
** 函数名称: QueueRead
** 功能描述: 获取队列中的数据
** 输　入: Ret:存储返回的消息的地址
**         Buf:指向队列的指针
** 输　出: NOT_OK     ：参数错误
**         QUEUE_OK   ：收到消息
**         QUEUE_EMPTY：队列空
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern u8 EQueueWrite(void *Buf, u8* Data);
/*********************************************************************************************************
** 函数名称: QueueWrite
** 功能描述: FIFO方式发送数据
** 输　入: Buf :指向队列的指针
**         Data:发送的数据
** 输　出: NOT_OK   ：参数错误
**         QUEUE_FULL:队列满
**         QUEUE_OK  :发送成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern u8 EQueueWriteFront(void *Buf, u8* Data);
/*********************************************************************************************************
** 函数名称: QueueWrite
** 功能描述: LIFO方式发送数据
** 输　入: Buf:指向队列的指针
**         Data:消息数据
** 输　出: QUEUE_FULL:队列满
**         QUEUE_OK:发送成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern u16 EQueueNData(void *Buf);
/*********************************************************************************************************
** 函数名称: QueueNData
** 功能描述: 取得队列中数据数
** 输　入: Buf:指向队列的指针
** 输　出: 消息数
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern u16 EQueueSize(void *Buf);
extern u16 EQueueLoop(void *Buf);
/*********************************************************************************************************
** 函数名称: QueueSize
** 功能描述: 取得队列总容量
** 输　入: Buf:指向队列的指针
** 输　出: 队列总容量
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/

extern void EQueueFlush(void *Buf);
/*********************************************************************************************************
** 函数名称: OSQFlush
** 功能描述: 清空队列
** 输　入: Buf:指向队列的指针
** 输　出: 无
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
********************************************************************************************************/
extern u8 WriteFull(void *Buf, u8 *Data);

//读取出队数据，不改变出对位置
extern u8 EQueueReadNoOut(u8 *Ret, void *Buf);
extern u8 EQueueReadByIndex(u32 index,u8 *Ret, void *Buf);
extern uint32_t GetAddrByIndex(u32 index, void *Buf);//0918
extern uint32_t GetAddrByIndexEx(u32 index, void *Buf);//lynn20160419
extern u8 EQueueReadByQueueIn(u8 *Ret, void *Buf);
extern u8 EQueueReadByQueueOut(u8 *Ret, void *Buf);   //lynn20180613

//仅改变出对位置
extern u8 ChangeQueueOutPos(void *Buf);
extern u8 ChangeQueueOutPosEx(void *Buf);
//extern u8 ChangeQueueOutPostoH(void *Buf);

extern u32 EQueueInIndex(void *Buf);
extern u32 EQueueOutIndex(void *Buf);
extern u8 EQueueWriteByIndex(u32 index,void *Buf,u8* Data);
extern u8 EQueueWriteByIndexEx(u32 index,void *Buf,u8* Data);

// add start
//中断中写操作
extern u8 EQueueWriteInInt(void *Buf, u8* Data);


//中断中读操作
extern u8 EQueueReadInInt(u8 *Ret, void *Buf);
// add end

#endif



#define EN_QUEUE_WRITE            1     /* 禁止(0)或允许(1)FIFO发送数据       */
//#define EN_QUEUE_WRITE_FRONT      0     /* 禁止(0)或允许(1)LIFO发送数据       */
#define EN_QUEUE_NDATA            1     /* 禁止(0)或允许(1)取得队列数据数目   */
#define EN_QUEUE_SIZE             1     /* 禁止(0)或允许(1)取得队列数据总容量 */
//#define EN_QUEUE_FLUSH            0     /* 禁止(0)或允许(1)清空队列           */

#ifdef __cplusplus
}
#endif	

#endif /*end _QUEUE_H*/

/*********************************************************************************************************
**                            End Of File
********************************************************************************************************/
