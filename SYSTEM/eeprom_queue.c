/****************************************Copyright (c)**************************************************

********************************************************************************************************/

//#define IN_QUEUE
//#include "config.h"
#include    <string.h>
#include "eeprom_queue.h"
////#include "i2c.h"
#include "CommonDefine.h"
#include "DataSave.h"
#include "spi_gpio.h"

#define P40KW_VALID 0xAA55AA6	//00xAA55AA7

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

u8 EQueueCreate( u8 DevAddr,
				 u32 addr,
				 void *Buf,
				 u32 SizeOfBuf,
				 u16 dataSize,
				 u8 (* ReadEmpty)(),
				 u8 (* WriteFull)()
				)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    EDataQueue *Queue;
	u8 ret = NOT_OK;
	EDataQueue tmpData;
    
    if (Buf != NULL && SizeOfBuf >= (sizeof(EDataQueue)))        /* 判断参数是否有效 */
    {
        Queue = (EDataQueue *)Buf;

////        OS_ENTER_CRITICAL();
#ifdef DATA_SAVE_DEVICE_SPI
		ExternFlashHighSpeedRead(addr, (u8*)Queue, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		if(Eeprom_Read((u8*)Queue, DevAddr, addr, sizeof(EDataQueue)) == TRUE)
#endif
		{
				if(Queue->validflag == P40KW_VALID)
				{							
					Queue->WriteFull = WriteFull;
////							OS_EXIT_CRITICAL();
					return QUEUE_OK;
				}
		}

		Queue->validflag = P40KW_VALID;
		Queue->EepAddrOffset = addr;
		Queue->DevAddr = DevAddr;
				
        Queue->DataSize = dataSize;                            /* 初始化结构体数据 */
        Queue->MaxData = (SizeOfBuf - sizeof(EDataQueue))/Queue->DataSize;    /* 计算队列可以存储的数据数目 */
		
      	Queue->Buf = addr+sizeof(EDataQueue);
		Queue->End = Queue->Buf + Queue->MaxData*Queue->DataSize;       /* 计算数据缓冲的结束地址 */
        Queue->Out = Queue->Buf;
        Queue->In = Queue->Buf;
        Queue->NData = 0;
				Queue->UpMaxData = 0;
        Queue->ReadEmpty = ReadEmpty;
        Queue->WriteFull = WriteFull;	 
		
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(addr, (u8*)Queue, sizeof(EDataQueue));
		{
			ExternFlashHighSpeedRead(addr, (u8*)&tmpData, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		if(Eeprom_Write((u8*)Queue, Queue->DevAddr, addr, sizeof(EDataQueue)) == TRUE)
		{
			if(Eeprom_Read((u8*)&tmpData, Queue->DevAddr, addr, sizeof(EDataQueue)) == TRUE)
#endif
			{
			   if(memcmp(&tmpData, Queue, sizeof(EDataQueue)) == 0)
			   {
					 ret = QUEUE_OK;
			   }	
			}
		}	

////        OS_EXIT_CRITICAL();

        return ret;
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
u8 EQueueRead(u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err;
    EDataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
        
////        OSSchedLock();	
        
        if (Queue->NData > 0)                                   /* 队列是否为空 */
        {                                                       /* 不空         */
            //memcpy(Ret,Queue->Out,Queue->DataSize);				/* 数据出队     */
			
////			OSSchedUnlock();  //Eeprom_Read 有信号量，关闭调度后无法获得信号量，所以要unlock
			{
#ifdef DATA_SAVE_DEVICE_SPI
			ExternFlashHighSpeedRead(Queue->Out, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
			Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);
#endif
			}
////			OSSchedLock();
			{

				//*Ret = Queue->Out[0];                               /* 数据出队     */
				Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
				if (Queue->Out >= Queue->End)
				{
					Queue->Out = Queue->Buf;
				}
				Queue->NData--;                                     /* 数据减少      */
				err = QUEUE_OK;
			}
        }
        else
        {                                                       /* 空              */
            err = QUEUE_EMPTY;
            if (Queue->ReadEmpty != NULL)                       /* 调用用户处理函数 */
            {
                err = Queue->ReadEmpty(Ret, Queue);
            }
        }
		
////		OSSchedUnlock();	
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue));
#endif
    }
    return err;
}


//读取出队数据，不改变出对位置
u8 EQueueReadNoOut(u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
    EDataQueue *Queue;
	
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;	
		
////        OSSchedLock();
//		if (Queue->NData > 0)
//		{
//			if(Queue->UpMaxData < Queue->MaxData)//队列未循环过
//			{
//				if(Queue->Out < Queue->In)
//				{
//					OSSchedUnlock();
//					{
//						Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);
//						err = QUEUE_OK;
//					}
//					OSSchedLock();
//				}else
//				{
//					ChangeQueueOutPostoH(Queue); 
//					OSSchedUnlock();
//					{
//						Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);
//						err = QUEUE_OK;
//					}
//					OSSchedLock();
//				}	
//			}else 
//			{
//				OSSchedUnlock();
//				{
//					Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);
//					err = QUEUE_OK;
//				}
//				OSSchedLock();
//			
//			}
//		}
//		else
//		{
//			err = QUEUE_EMPTY;
//            if (Queue->ReadEmpty != NULL)                       /* 调用用户处理函数 */
//            {
//                err = Queue->ReadEmpty(Ret, Queue);
//            }
//		}
		
        if (Queue->NData > 0)                                   /* 队列是否为空 */
        { 
////			OSSchedUnlock();
			{
#ifdef DATA_SAVE_DEVICE_SPI
			ExternFlashHighSpeedRead(Queue->Out, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
				Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);
#endif
				err = QUEUE_OK;
			}
////			OSSchedLock();
        }
        else
        {                                                       /* 空              */
            err = QUEUE_EMPTY;
            if (Queue->ReadEmpty != NULL)                       /* 调用用户处理函数 */
            {
                err = Queue->ReadEmpty(Ret, Queue);
            }
        }
		
////		OSSchedUnlock();
    }
    return err;
}

//读取出队列中索引位置的数据，不改变出队位置
u8 EQueueReadByIndex(u32 index,u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
		u32 addr;
		s32 Delta=0;
    EDataQueue *Queue;

    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
		
////		OSSchedLock();		

		if(Queue->UpMaxData < Queue->MaxData)//队列未循环过
		{
			Delta = (Queue->In - ((index)*(Queue->DataSize)))-Queue->Buf;
			if(Delta >= 0)	
			{
				addr = Queue->In - index*(Queue->DataSize);
				
////		        OSSchedUnlock();
		        { 	    
#ifdef DATA_SAVE_DEVICE_SPI
					ExternFlashHighSpeedRead(addr, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
					Eeprom_Read(Ret, Queue->DevAddr, addr, Queue->DataSize);	
#endif    	
					err = QUEUE_OK;
		        }
////				OSSchedLock();			
			}
		}
		else
		{
			Delta = (Queue->In - ((index)*(Queue->DataSize)))-Queue->Buf;
			if(Delta >= 0)	
			{
				addr = Queue->In - index*(Queue->DataSize);
				
////		        OSSchedUnlock();
		        { 
#ifdef DATA_SAVE_DEVICE_SPI
					ExternFlashHighSpeedRead(addr, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
					Eeprom_Read(Ret, Queue->DevAddr, addr, Queue->DataSize);	
#endif
					err = QUEUE_OK;
		        }
////		 	    OSSchedLock();				
			}
			else
			{			
				//lynn20160216
				Delta = Queue->End + Queue->In -((index)*Queue->DataSize) - Queue->Buf;
				if(Delta >= 0)
				{
					addr = Delta;					
					if(addr >= Queue->In)
					{
////						OSSchedUnlock();	
						{ 	        	
#ifdef DATA_SAVE_DEVICE_SPI
							ExternFlashHighSpeedRead(addr, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
							Eeprom_Read(Ret, Queue->DevAddr, addr, Queue->DataSize);
#endif  
							err = QUEUE_OK;
						}
////						OSSchedLock();
					}
				}				
			}
		}
////		OSSchedUnlock();
    }
    return err;
}

//读出QueueIn指向的存储记录
u8 EQueueReadByQueueIn(u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
    EDataQueue *Queue;

    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
		
////		OSSchedLock();		
////		OSSchedUnlock();
		{ 	        	
#ifdef DATA_SAVE_DEVICE_SPI
			ExternFlashHighSpeedRead(Queue->In, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
			Eeprom_Read(Ret, Queue->DevAddr, Queue->In, Queue->DataSize);		
#endif    	
			err = QUEUE_OK;
		}
////		OSSchedLock();			
////		OSSchedUnlock();
    }
    return err;
}

//读出QueueOut指向的存储记录
u8 EQueueReadByQueueOut(u8 *Ret, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
    EDataQueue *Queue;

    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
		
//		OSSchedLock();		
//		OSSchedUnlock();
		{ 	        	
#ifdef DATA_SAVE_DEVICE_SPI
			ExternFlashHighSpeedRead(Queue->Out, Ret, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
			Eeprom_Read(Ret, Queue->DevAddr, Queue->Out, Queue->DataSize);			
#endif    	
			err = QUEUE_OK;
		}
//		OSSchedLock();			
//		OSSchedUnlock();
    }
    return err;
}

//0918
uint32_t GetAddrByIndex(u32 index, void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
	u32 addr=0xFFFFFFFF;
	s32 Delta=0;
    EDataQueue *Queue;

    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
		
////		OSSchedLock();

		if(Queue->UpMaxData < Queue->MaxData)//队列未循环过
		{
			Delta = (Queue->In - ((index)*(Queue->DataSize)))-Queue->Buf;
			if(Delta >= 0)	
			{
				addr = Queue->In - index*(Queue->DataSize);
			}
		}
		else
		{
			Delta = (Queue->In - ((index)*(Queue->DataSize)))-Queue->Buf;
			if(Delta >= 0)	
			{
				addr = Queue->In - index*(Queue->DataSize);
			}
			else
			{
//				addr = Queue->End + Queue->In -((index-1)*Queue->DataSize) - Queue->Buf;
				addr = Queue->End + Queue->In -((index)*Queue->DataSize) - Queue->Buf;
			}
		}
////		OSSchedUnlock();
    }
    return addr;	
}

//仅改变出对位置
u8 ChangeQueueOutPos(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
    EDataQueue *Queue;
	EDataQueue tmpData;  //lynn20161205
	
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
        
////        OSSchedLock();	
        
        if (Queue->NData > 0)                                   /* 队列是否为空 */
        { 
            Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
            if (Queue->Out >= Queue->End)
            {
                Queue->Out = Queue->Buf;
            }
            Queue->NData--;                                     /* 数据减少      */
			
////			OSSchedUnlock();
			
//			{
//				Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue));
//				err = QUEUE_OK;
//			}

			//lynn20161205
#ifdef DATA_SAVE_DEVICE_SPI
			MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
			{
				ExternFlashHighSpeedRead(Queue->EepAddrOffset, (u8*)&tmpData, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
			if(Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
			{
				if(Eeprom_Read((u8*)&tmpData, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
#endif    	
				{
				   if(memcmp(&tmpData, Queue, sizeof(EDataQueue)) != 0)
				   {
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue));	
#endif
						err = QUEUE_OK;
				   }else
				   {	
						err = QUEUE_OK;
				   }	
				}
			}
			
////			OSSchedLock();
        }

////		OSSchedUnlock();
	}
	return err;
}

////仅改变出对位置2
//u8 ChangeQueueOutPostoH(VOID *Buf)
//{
//#if OS_CRITICAL_METHOD == 3
//	OS_CPU_SR  cpu_sr;
//#endif  
//    u8 err = NOT_OK;
//    EDataQueue *Queue;
//	EDataQueue tmpData;  //lynn20161205
//	
//    if (Buf != NULL)                                            /* 队列是否有效 */
//    {                                                           /* 有效 */
//        Queue = (EDataQueue *)Buf;
//        
//        OSSchedLock();	
//        
//        if (Queue->NData > 0)                                   /* 队列是否为空 */
//        { 
////            Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
////            if (Queue->Out >= Queue->End)
//            {
//                Queue->Out = Queue->Buf;
//            }
//			
//			OSSchedUnlock();
//			
////			{
////				Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue));
////				err = QUEUE_OK;
////			}
//			//lynn20161205
//			if(Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
//			{
//				if(Eeprom_Read((u8*)&tmpData, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
//			 	{
//				   if(memcmp(&tmpData, Queue, sizeof(EDataQueue)) == 0)
//				   {
//						err = QUEUE_OK;
//				   }	
//				}
//			}
//			
//			OSSchedLock();
//        }
//		
//		OSSchedUnlock();
//	}
//	return err;
//}

u8 ChangeQueueOutPosEx(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err = NOT_OK;
////	u8 err2 = NOT_OK;
    EDataQueue *Queue;
	EDataQueue tmpData;  //lynn20161205
	
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
        
////        OSSchedLock();
		if (Queue->NData > 0)
		{
			if(Queue->UpMaxData < Queue->MaxData)//队列未循环过
			{
				if(Queue->Out < Queue->In)
				{
					Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
				}else 
				{
					Queue->Out = Queue->Buf;
				}
			}else
			{
				if(Queue->Out != Queue->In)
				{
					Queue->Out = Queue->Out+Queue->DataSize;
					if (Queue->Out >= Queue->End)
					{
						Queue->Out = Queue->Buf;
					}
				}else
				{
					Queue->Out = Queue->Buf;					
				}
			}
////			OSSchedUnlock();

			//lynn20161205
#ifdef DATA_SAVE_DEVICE_SPI
			MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
			{
				ExternFlashHighSpeedRead(Queue->EepAddrOffset, (u8*)&tmpData, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
			if(Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
			{
				if(Eeprom_Read((u8*)&tmpData, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
#endif    	
				{
				   if(memcmp(&tmpData, Queue, sizeof(EDataQueue)) == 0)
				   {
						err = QUEUE_OK;
				   }	
				}
			}
////			OSSchedLock();
		}
		
////		OSSchedUnlock();
	}
	
	return err;
}

u8 WriteFull(void *Buf, u8 *Data)
{
    u8 err;
    EDataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                            /* 队列是否有效 */
    {                                                           /* 有效 */
        Queue = (EDataQueue *)Buf;
        
//        Queue->Out = Queue->Out+Queue->DataSize;            /* 调整出队指针 */
//        if (Queue->Out >= Queue->End)
//        {
//            Queue->Out = Queue->Buf;
//        }
		
        Queue->NData--;                                     /* 数据减少      */

        //Queue = (EDataQueue *)Buf;
	
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(Queue->In, Data, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
		Eeprom_Write(Data, Queue->DevAddr, Queue->In, Queue->DataSize);	
#endif
		
        Queue->In =Queue->In+Queue->DataSize;                        /* 调整入队指针*/
        if (Queue->In >= Queue->End)
        {
            Queue->In = Queue->Buf;
        }
        Queue->NData++;                                             /* 数据增加    */

        err = QUEUE_OK;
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

u8 EQueueWrite(void *Buf,u8* Data)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err;
    EDataQueue *Queue;
	EDataQueue tmpData;    //lynn20161205

    err = NOT_OK;
	
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (EDataQueue *)Buf;
        
////        OSSchedLock();

        if (Queue->NData < Queue->MaxData)                              /* 队列是否满  */
        {		
                                                            /* 不满        */
            //memcpy(Queue->In,Data,Queue->DataSize);	/* 数据入队    */
			
////			OSSchedUnlock();
			
#ifdef DATA_SAVE_DEVICE_SPI
			MultiWrite(Queue->In, Data, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
			Eeprom_Write(Data, Queue->DevAddr, Queue->In, Queue->DataSize);
#endif
////			OSSchedLock();
			
			//Queue->In[0] = Data;                                        /* 数据入队    */
            Queue->In =Queue->In+Queue->DataSize;                        /* 调整入队指针*/
            if (Queue->In >= Queue->End)
            {
                Queue->In = Queue->Buf;
            }
            Queue->NData++;                                             /* 数据增加    */
			if(Queue->UpMaxData < Queue->MaxData)//当Queue->UpMaxData大于==Queue->MaxData时
				Queue->UpMaxData++;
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
		
////		OSSchedUnlock();	
		
		//lynn20161205		
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
		{
			ExternFlashHighSpeedRead(Queue->EepAddrOffset, (u8*)&tmpData, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		if(Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
		{  
			if(Eeprom_Read((u8*)&tmpData, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue)) == TRUE)
#endif    	
			{
			   if(memcmp(&tmpData, Queue, sizeof(EDataQueue)) == 0)
			   {
					err = QUEUE_OK;
			   }else
			   {

			   }
			}
		}
		
////		OSSchedLock();
////		
////		OSSchedUnlock();
    }
    return err;
}
#endif



//指定索引写数据到队列
u8 EQueueWriteByIndex(u32 index, void *Buf,u8* Data)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err;
    EDataQueue *Queue;
	
    err = NOT_OK;
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (EDataQueue *)Buf;
        
////        OSSchedLock();

        if (Queue->NData < Queue->MaxData)                              /* 队列是否满  */
        {  															    /* 不满        */
////			OSSchedUnlock();
			{
			
#ifdef DATA_SAVE_DEVICE_SPI
				MultiWrite(index, Data, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
				Eeprom_Write(Data, Queue->DevAddr, index, Queue->DataSize);
#endif
				err = QUEUE_OK;
			}			
////			OSSchedLock();
        }
        else
        {                                                               /* 满           */
            err = QUEUE_FULL;
            if (Queue->WriteFull != NULL)                               /* 调用用户处理函数 */
            {
                err = Queue->WriteFull(Queue, Data, Q_WRITE_MODE);
            }
        }
////	    OSSchedUnlock();
    }
    return err;
}
//指定索引写数据到队列
u8 EQueueWriteByIndexEx(u32 index, void *Buf,u8* Data)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u8 err;
    EDataQueue *Queue;

    err = NOT_OK;
    if (Buf != NULL)                                                    /* 队列是否有效 */
    {
        Queue = (EDataQueue *)Buf;
////		OSSchedLock();
////		
////        OSSchedUnlock();
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(index, Data, Queue->DataSize);
#elif defined DATA_SAVE_DEVICE_IIC
		Eeprom_Write(Data, Queue->DevAddr, index, Queue->DataSize);
#endif
////		OSSchedLock();
		
        err = QUEUE_OK;
////	    OSSchedUnlock();
    }
    return err;
}

//获取当前入队索引号
u32 EQueueInIndex(void *Buf)
{	 
	u32 Index;
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
   
    if (Buf != NULL)
    {
////        OSSchedLock();
        Index = ((EDataQueue *)Buf)->In;
////        OSSchedUnlock();
    }
    return Index;
}

//获取当前出队索引号
u32 EQueueOutIndex(void *Buf)
{	 
	u32 Index;
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
   
    if (Buf != NULL)
    {
 ////       OSSchedLock();
        Index = ((EDataQueue *)Buf)->Out;
 ////       OSSchedUnlock();
    }
    return Index;
}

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

u16 EQueueNData(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u16 temp;
    
    temp = 0;                                                   /* 队列无效返回0 */
    if (Buf != NULL)
    {
////        OSSchedLock();
        temp = ((EDataQueue *)Buf)->NData;
////       OSSchedUnlock();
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
#define EN_QUEUE_SIZE    1
#endif

#if EN_QUEUE_SIZE > 0

u16 EQueueSize(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u16 temp;
    
    temp = 0;                                                   /* 队列无效返回0 */
    if (Buf != NULL)
    {
////        OSSchedLock();
        temp = ((EDataQueue *)Buf)->MaxData;
////        OSSchedUnlock();
    }
    return temp;
}

u16 EQueueLoop(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif  
    u16 temp;
    
    temp = 0;                                                   /* 队列无效返回0 */
    if (Buf != NULL)
    {
////        OSSchedLock();
		temp = ((EDataQueue *)Buf)->UpMaxData;
////        OSSchedUnlock();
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
#define EN_QUEUE_FLUSH    1
#endif

#if EN_QUEUE_FLUSH > 0

void EQueueFlush(void *Buf)
{
#if OS_CRITICAL_METHOD == 3
	OS_CPU_SR  cpu_sr;
#endif
    EDataQueue *Queue;
    
    if (Buf != NULL)                                                /* 队列是否有效 */
    {                                                               /* 有效         */
        Queue = (EDataQueue *)Buf;
		
////        OSSchedLock();
		
        Queue->Out = Queue->Buf;
        Queue->In = Queue->Buf;
        Queue->NData = 0;                                           /* 数据数目为0 */
		Queue->UpMaxData=0;
		
////		OSSchedUnlock();
		{
			
#ifdef DATA_SAVE_DEVICE_SPI
		MultiWrite(Queue->EepAddrOffset, (u8*)Queue, sizeof(EDataQueue));
#elif defined DATA_SAVE_DEVICE_IIC
		Eeprom_Write((u8*)Queue, Queue->DevAddr, Queue->EepAddrOffset, sizeof(EDataQueue));
#endif
		}
////		OSSchedLock();
		
////		OSSchedUnlock(); 
    }
}

#endif



/*********************************************************************************************************
**                            End Of File
********************************************************************************************************/
