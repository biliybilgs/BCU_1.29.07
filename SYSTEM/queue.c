/****************************************Copyright (c)**************************************************

********************************************************************************************************/

//#define IN_QUEUE
////#include "config.h"
#include "queue.h"
#include <string.h>

/*********************************************************************************************************
** 函数名称: QueueCreate
** 功能描述: 初始化数据队列
** 输　入: Buf      ：为队列分配的存储空间地址
**         SizeOfBuf：为队列分配的存储空间大小（字节）
**			dataSize: 队列每次处理数据大小 ADD
**         ReadEmpty：为队列读空时处理程序
**         WriteFull：为队列写满时处理程序
** 输　出: NOT_OK:参数错误
**         QUEUE_OK:成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
u8 QueueCreate(void *Buf,
                          u32 SizeOfBuf,
						  u16 dataSize,
                          u8 (* ReadEmpty)(),
                          u8 (* WriteFull)()
                          )
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    DataQueue *Queue;
    
    if (Buf != NULL && SizeOfBuf >= (sizeof(DataQueue)))        /* 判断参数是否有效 */
    {
        Queue = (DataQueue *)Buf;
#ifdef OS_MODE
        OS_ENTER_CRITICAL();
#endif
        Queue->DataSize = dataSize;                            /* 初始化结构体数据 */
        Queue->MaxData = (SizeOfBuf - (u32)(((DataQueue *)0)->Buf)) / 
                         Queue->DataSize;               /* 计算队列可以存储的数据数目 */
        Queue->End = Queue->Buf + Queue->MaxData*Queue->DataSize;       /* 计算数据缓冲的结束地址 */
        Queue->Out = Queue->Buf;
        Queue->In = Queue->Buf;
        Queue->NData = 0;
        Queue->ReadEmpty = ReadEmpty;	
        Queue->WriteFull = WriteFull;

#ifdef OS_MODE
        OS_EXIT_CRITICAL();
#endif
        return QUEUE_OK;
    }
    else
    {
        return NOT_OK;
    }
}


/*********************************************************************************************************
** 函数名称: QueueRead
** 功能描述: 获取队列中的数据
** 输　入: Ret:存储返回的消息的地址
**         Buf:指向队列的指针
** 输　出: NOT_OK     ：参数错误
**         QUEUE_OK   ：收到消息
**         QUEUE_EMPTY：无消息
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
u8 QueueRead(u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err;
    DataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (DataQueue *)Buf;
        
#ifdef OS_MODE
        OS_ENTER_CRITICAL();	
#endif
        if (Queue->NData > 0)                                   /* 队列是否为空 */
        {       
                                                /* 不空         */
            memcpy(Ret,Queue->Out,Queue->DataSize);				/* 数据出队     */
			//*Ret = Queue->Out[0];                               /* 数据出队     */
            Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
            if (Queue->Out >= Queue->End)
            {
                Queue->Out = Queue->Buf;
            }
            Queue->NData--;                                     /* 数据减少      */
            err = QUEUE_OK;
        }
        else
        {                                                       /* 空              */
            err = QUEUE_EMPTY;
            if (Queue->ReadEmpty != NULL)                       /* 调用用户处理函数 */
            {
                err = Queue->ReadEmpty(Ret, Queue);
            }
        }

#ifdef OS_MODE
 	    OS_EXIT_CRITICAL();
#endif
    }
    return err;
}

/*************************************************
QueueReadInInt -中断中调用读队列.

modify:

RETURN:		NOT_OK     ：参数错误
**         QUEUE_OK   ：收到消息
**         QUEUE_EMPTY：无消息
*************************************************/
u8 QueueReadInInt(u8 *Ret, void *Buf)
{
    u8 err;
    DataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (DataQueue *)Buf;
         
        if (Queue->NData > 0)                                   /* 队列是否为空 */
        {   
                                                    /* 不空         */
             memcpy(Ret,Queue->Out,Queue->DataSize);				/* 数据出队     */
			//*Ret = Queue->Out[0];                               /* 数据出队     */
            Queue->Out = Queue->Out+Queue->DataSize;             /* 调整出队指针 */
            if (Queue->Out >= Queue->End)
            {
                Queue->Out = Queue->Buf;
            }
            Queue->NData--;                                     /* 数据减少      */
            err = QUEUE_OK;
        }
        else
        {                                                       /* 空              */
            err = QUEUE_EMPTY;
            if (Queue->ReadEmpty != NULL)                       /* 调用用户处理函数 */
            {
                err = Queue->ReadEmpty(Ret, Queue);
            }
        }

    }
    return err;
}
/*********************************************************************************************************
** 函数名称: QueueWrite
** 功能描述: FIFO方式发送数据
** 输　入: Buf :指向队列的指针
**         Data:消息数据
** 输　出: NOT_OK   :参数错误
**         QUEUE_FULL:队列满
**         QUEUE_OK  :发送成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef EN_QUEUE_WRITE
#define EN_QUEUE_WRITE      0
#endif

#if EN_QUEUE_WRITE > 0

u8 QueueWrite(void *Buf,u8* Data)
{
	
#ifdef OS_MODE
	#if OS_CRITICAL_METHOD == 3
		OS_CPU_SR  cpu_sr;
	#endif  
#endif
    u8 err;
    DataQueue *Queue;
	
	u8 *yyy1;
	u8 *yyy2;

    err = NOT_OK;
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (DataQueue *)Buf;
  
#ifdef OS_MODE      
        OS_ENTER_CRITICAL();
#endif
        if (Queue->NData < Queue->MaxData)                              /* 队列是否满  */
        {                                                               /* 不满        */
            memcpy(Queue->In,Data,Queue->DataSize);	/* 数据入队    */
			//Queue->In[0] = Data;                                        /* 数据入队    */
            Queue->In =Queue->In+Queue->DataSize;                        /* 调整入队指针*/
			
			yyy1 = Queue->In;
			yyy2 = Queue->End;
			if(yyy1 >= yyy2)
            //if ( ((u32)Queue->In) >= ((u32)Queue->End))
            {
                Queue->In = Queue->Buf;
            }
            Queue->NData++;                                             /* 数据增加    */
            err = QUEUE_OK;
        }
        else
        {                                                               /* 满           */
            err = QUEUE_FULL;
            if (Queue->WriteFull != NULL)                               /* 调用用户处理函数 */
            {
                err = Queue->WriteFull(Queue, Data, Q_WRITE_MODE);
            }
        }

#ifdef OS_MODE
	    OS_EXIT_CRITICAL();
#endif
    }
    return err;
}
#endif

/*************************************************
QueueWriteInInt -中断中调用写队列.

modify:

RETURN:		NOT_OK     ：参数错误
**         QUEUE_OK   ：收到消息
**         QUEUE_EMPTY：无消息
*************************************************/
u8 QueueWriteInInt(void *Buf, u8* Data)
{
    u8 err;
    DataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (DataQueue *)Buf;
        
        if (Queue->NData < Queue->MaxData)                              /* 队列是否满  */
        {                                                               /* 不满        */
            memcpy(Queue->In, Data, Queue->DataSize);	/* 数据入队    */
			//Queue->In[0] = Data;                                        /* 数据入队    */
            //Queue->In++;                                                /* 调整入队指针*/
            Queue->In = Queue->In + Queue->DataSize;                        /* 调整入队指针*/
			if (Queue->In >= Queue->End)
            {
                Queue->In = Queue->Buf;
            }
            Queue->NData++;                                             /* 数据增加    */
            err = QUEUE_OK;
        }
        else
        {                                                               /* 满           */
            err = QUEUE_FULL;
            if (Queue->WriteFull != NULL)                               /* 调用用户处理函数 */
            {
                err = Queue->WriteFull(Queue, Data, Q_WRITE_MODE);
            }
        }

    }
    return err;
}


/*********************************************************************************************************
** 函数名称: QueueWriteFront
** 功能描述: LIFO方式发送数据
** 输　入: Buf:指向队列的指针
**         Data:消息数据
** 输　出: QUEUE_FULL:队列满
**         QUEUE_OK:发送成功
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef EN_QUEUE_WRITE_FRONT
#define EN_QUEUE_WRITE_FRONT    0
#endif

#if EN_QUEUE_WRITE_FRONT > 0

u8 QueueWriteFront(void *Buf, u8* Data)
{
    u8 err;
    DataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (DataQueue *)Buf;
        
#ifdef OS_MODE
        OS_ENTER_CRITICAL();
#endif
        if (Queue->NData < Queue->MaxData)                              /* 队列是否满  */
        {                                                               /* 不满 */
            Queue->Out=-Queue->DataSize;                                /* 调整出队指针 */
			//Queue->Out--;                                               /* 调整出队指针 */
            if (Queue->Out < Queue->Buf)
            {
                Queue->Out = Queue->End - 1;
            }
			memcpy(Queue->Out,Data,Queue->DataSize);
            //Queue->Out[0] = Data;                                       /* 数据入队     */
            Queue->NData++;                                             /* 数据数目增加 */
            err = QUEUE_OK;
        }
        else
        {                                                               /* 满           */
            err = QUEUE_FULL;
            if (Queue->WriteFull != NULL)                               /* 调用用户处理函数 */
            {
                err = Queue->WriteFull(Queue, Data, Q_WRITE_FRONT_MODE);
            }
        }

#ifdef OS_MODE		
        OS_EXIT_CRITICAL();
#endif
    }
    return err;
}

#endif

/*********************************************************************************************************
** 函数名称: QueueNData
** 功能描述: 取得队列中数据数
** 输　入: Buf:指向队列的指针
** 输　出: 消息数
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef EN_QUEUE_NDATA
#define EN_QUEUE_NDATA    0
#endif

#if EN_QUEUE_NDATA > 0

        u16 QueueNData(void *Buf)
{
#ifdef OS_MODE
	#if OS_CRITICAL_METHOD == 3
		OS_CPU_SR  cpu_sr;
	#endif  
#endif
    u16 temp;
    
    temp = 0;                                                   /* 队列无效返回0 */
    if (Buf != NULL)
    {
		
#ifdef OS_MODE
        OS_ENTER_CRITICAL();
#endif
        temp = ((DataQueue *)Buf)->NData;
#ifdef OS_MODE
        OS_EXIT_CRITICAL();
#endif
    }
    return temp;
}

#endif

/*********************************************************************************************************
** 函数名称: QueueSize
** 功能描述: 取得队列总容量
** 输　入: Buf:指向队列的指针
** 输　出: 队列总容量
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**
** 作　者: 陈明计
** 日　期: 2003年7月2日
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef EN_QUEUE_SIZE
#define EN_QUEUE_SIZE    0
#endif

#if EN_QUEUE_SIZE > 0

        u16 QueueSize(void *Buf)
{
	
#ifdef OS_MODE
	#if OS_CRITICAL_METHOD == 3
		OS_CPU_SR  cpu_sr;
	#endif
#endif
    u16 temp;
    
    temp = 0;                                                   /* 队列无效返回0 */
    if (Buf != NULL)
    {
		
#ifdef OS_MODE
        OS_ENTER_CRITICAL();
#endif
        temp = ((DataQueue *)Buf)->MaxData;
#ifdef OS_MODE
        OS_EXIT_CRITICAL();
#endif
    }
    return temp;
}

#endif

/*********************************************************************************************************
** 函数名称: OSQFlush
** 功能描述: 清空队列
** 输　入: Buf:指向队列的指针
** 输　出: 无
** 全局变量: 无
** 调用模块: OS_ENTER_CRITICAL,OS_EXIT_CRITICAL
**-------------------------------------------------------------------------------------------------------
** 修改人:
** 日　期:
**------------------------------------------------------------------------------------------------------
********************************************************************************************************/
#ifndef EN_QUEUE_FLUSH
#define EN_QUEUE_FLUSH    0
#endif

#if EN_QUEUE_FLUSH > 0

        void QueueFlush(void *Buf)
{
    DataQueue *Queue;
    
    if (Buf != NULL)                                                /* 队列是否有效 */
    {                                                               /* 有效         */
        Queue = (DataQueue *)Buf;
        OS_ENTER_CRITICAL();
        Queue->Out = Queue->Buf;
        Queue->In = Queue->Buf;
        Queue->NData = 0;                                           /* 数据数目为0 */
        OS_EXIT_CRITICAL();
    }
}

#endif



/*********************************************************************************************************
**                            End Of File
********************************************************************************************************/
