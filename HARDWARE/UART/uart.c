
#include <string.h>
#include "sys.h"
#include "uart.h"	  
#include "delay.h"		
#include "Modbus.h"	
#include "Ins.h"
#include "gpio.h"

UartQueueR_t g_Uart4RcvQueue;//接收队列

//UART1 initialization.
void UART1_Init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	//UART3初始化	
	//串口3时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);	//使能USART1
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//使能GPIOD时钟
	/*
	00:  没有重映像(TX/PA9, RX/PA10); 
	01:  重映像    (TX/PB6, RX/PB7); 
	10:  未用组合
	11:  未用组合
	GPIO_Remap_USART2       //USART2 Full Alternate Function mapping 串口2完全映像
	*/
	GPIO_PinRemapConfig(GPIO_Remap_USART1, DISABLE);		//UART2重映射	
	
	//GPIO端口模式设置
    //USART3_TX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; //PA9
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    //USART3_RX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; //PA10
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOA, &GPIO_InitStructure);  
  
	//初始化设置
	USART_InitStructure.USART_BaudRate = bound;// K波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART1, &USART_InitStructure); //初始化串口
	USART_ClearFlag(USART1, USART_FLAG_TC);
	
	//NVIC 配置   
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
	
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启中断
	USART_Cmd(USART1, ENABLE);                    //使能串口
}

////UART2 initialization.
//void UART2_Init(u32 bound)
//{
//	GPIO_InitTypeDef GPIO_InitStructure;
//	USART_InitTypeDef USART_InitStructure;
//	NVIC_InitTypeDef NVIC_InitStructure;
//	
//	//UART2初始化	
//	//串口2时钟使能
//	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	//使能USART2
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	//使能GPIOD时钟
//	/*
//	00:  没有重映像(TX/PA2, RX/PA3, CK/PB12, CTS/PA0, RTS/PA1); 
//	01:  重映像    (TX/PD5, RX/PD6, CK/PD7, CTS/PD3, RTS/PD4); 
//	10:  未用组合
//	11:  未用组合
//	GPIO_Remap_USART2       //USART2 Full Alternate Function mapping 串口2完全映像
//	*/
//	GPIO_PinRemapConfig(GPIO_Remap_USART2, ENABLE);		//UART2重映射开启	
//	
//	//GPIO端口模式设置
//    //USART2_TX
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5; //PD5
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
//    GPIO_Init(GPIOD, &GPIO_InitStructure);
//    //USART2_RX
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
//    GPIO_Init(GPIOD, &GPIO_InitStructure);  
//  
//   //初始化设置
//	USART_InitStructure.USART_BaudRate = bound;//250K波特率
//	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
//	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
//	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
//	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
//	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

//    USART_Init(USART2, &USART_InitStructure); //初始化串口
//	USART_ClearFlag(USART2, USART_FLAG_TC);
//	
//   //NVIC 配置   
//    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
//	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
//	
//    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//开启中断
//	USART_Cmd(USART2, ENABLE);                    //使能串口
//}

//UART2 initialization.
void UART2_Init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	//UART2初始化	
	//串口2时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);	//使能USART2
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	//使能GPIOD时钟
	/*
	00:  没有重映像(TX/PA2, RX/PA3, CK/PB12, CTS/PA0, RTS/PA1); 
	01:  重映像    (TX/PD5, RX/PD6, CK/PD7, CTS/PD3, RTS/PD4); 
	10:  未用组合
	11:  未用组合
	GPIO_Remap_USART2       //USART2 Full Alternate Function mapping 串口2完全映像
	*/
	GPIO_PinRemapConfig(GPIO_Remap_USART2, ENABLE);		//UART2重映射开启	
	
	//GPIO端口模式设置
    //USART2_TX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5; //PD5
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    //USART2_RX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOD, &GPIO_InitStructure);  
  
   //NVIC 配置   
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
	
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//开启中断
	USART_Cmd(USART2, ENABLE);                    //使能串口
}

void USART2_Init(uint8_t BaudRateIndex, uint8_t CheckDigitIndex, uint8_t StopBitsIndex)
{
	USART_InitTypeDef USART_InitStructure;
	u32 BaudRate;
	   //初始化设置
    switch(BaudRateIndex)
    {
        case 0:
            BaudRate = 4800;
        break;
        case 1:
            BaudRate = 9600;
        break;
        case 2:
            BaudRate = 14400;
        break;
        case 3:
            BaudRate = 19200;
        break;
		default:
            BaudRate = 9600;
    }
	
	USART_InitStructure.USART_BaudRate = BaudRate;//250K波特率	
	
	if(CheckDigitIndex == 0)	//无校验数据位为8位
	{	
		USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//字长为8位数据格式
		USART_InitStructure.USART_Parity = USART_Parity_No;		//无奇偶校验位
	}else if(CheckDigitIndex == 1)
	{
		USART_InitStructure.USART_WordLength = USART_WordLength_9b;	//字长为9位数据格式
		USART_InitStructure.USART_Parity = USART_Parity_Odd;	//奇校验
	}else if(CheckDigitIndex == 2)
	{
		USART_InitStructure.USART_WordLength = USART_WordLength_9b;	//字长为9位数据格式
		USART_InitStructure.USART_Parity = USART_Parity_Even;	//偶校验
	}
	
//	USART_InitStructure.USART_StopBits = USART_StopBits_1;
	
	if(StopBitsIndex == 1)
	{
		USART_InitStructure.USART_StopBits = USART_StopBits_2;//一个停止位
	}else
	{
		USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	}
	
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART2, &USART_InitStructure); //初始化串口
	USART_ClearFlag(USART2, USART_FLAG_TC);
	
}

//UART3 initialization.
void UART3_Init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	//UART3初始化	
	//串口3时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);	//使能USART3
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	//使能GPIOD时钟
	/*
	00:  没有重映像(TX/PB10, RX/PB11, CK/PB12, CTS/PB13, RTS/PB14); 
	01:  部分重映像(TX/PC10, RX/PC11, CK/PC12, CTS/PB13, RTS/PB14); 
	10:  未用组合
	11:  完全映像(TX/PD8, RX/PD9, CK/PD10, CTS/PD11, RTS/PD12) 
	GPIO_PartialRemap_USART3  //USART3 artial Alternate Function mapping  串口3部分映像
	GPIO_FullRemap_USART3     //USART3 Full Alternate Function mapping	串口3完全映像
	*/
	GPIO_PinRemapConfig(GPIO_FullRemap_USART3, ENABLE);//UART3完全重映射开启	
	
	//GPIO端口模式设置
    //USART3_TX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8; //PD8
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    //USART3_RX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; //PD9
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOD, &GPIO_InitStructure);  
  
	//初始化设置
	USART_InitStructure.USART_BaudRate = bound;// K波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(USART3, &USART_InitStructure); //初始化串口
	USART_ClearFlag(USART3, USART_FLAG_TC);
	
	//NVIC 配置   
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
	
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);//开启中断
	USART_Cmd(USART3, ENABLE);                    //使能串口
}


//UART4 initialization.
void UART4_Init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	//UART4初始化	
	//串口4时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART4, ENABLE);	//使能USART4
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);	//使能GPIOC时钟
	//UART4 no remap
	
	//GPIO端口模式设置
    //UART4_TX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; //PC10
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    //UART4_RX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11; //PC11
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOC, &GPIO_InitStructure);  
  
	//初始化设置
	USART_InitStructure.USART_BaudRate 	= bound;// K波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits 	= USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity	= USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode 		= USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(UART4, &USART_InitStructure); //初始化串口
	USART_ClearFlag(UART4, USART_FLAG_TC);
	
	//NVIC 配置   
    NVIC_InitStructure.NVIC_IRQChannel = UART4_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
	
    USART_ITConfig(UART4, USART_IT_RXNE, ENABLE);//开启中断
	USART_Cmd(UART4, ENABLE);                    //使能串口
	
	g_Uart4RcvQueue.head = 0;
    g_Uart4RcvQueue.tail = 0;
    memset(g_Uart4RcvQueue.queue, 0, UART_RX_LEN);
}

//UART5 initialization.
void UART5_Init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	//UART5初始化	
	//串口5时钟使能
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_UART5, ENABLE);	//使能USART4
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE);	//使能AFIO时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);	//使能GPIOC时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	//使能GPIOD时钟
	//UART5 no remap
	
	//GPIO端口模式设置
    //UART5_TX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12; //PC12
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    //UART5_RX
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2; //PD2
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
    GPIO_Init(GPIOD, &GPIO_InitStructure);  
  
	//初始化设置
	USART_InitStructure.USART_BaudRate 	= bound;// K波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits 	= USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity	= USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode 		= USART_Mode_Rx | USART_Mode_Tx;	//收发模式

    USART_Init(UART5, &USART_InitStructure); //初始化串口
	USART_ClearFlag(UART5, USART_FLAG_TC);
	
	//NVIC 配置   
    NVIC_InitStructure.NVIC_IRQChannel = UART5_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;//抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器	
	
    USART_ITConfig(UART5, USART_IT_RXNE, ENABLE);//开启中断
	USART_Cmd(UART5, ENABLE);                    //使能串口
}


/********************************************************************************************************
**函数信息 ：void USART_SendData(char data)                      // WAN.CG // 2011.12.12 
**功能描述 ：串口单字节发送程序       
**输入参数 ：
**输出参数 ：
**调用提示 ：
********************************************************************************************************/
void USART_SendDat(USART_TypeDef *USARTX, char data)
{
    USART_SendData(USARTX, data);
	
	//去掉这个死循环,9600波特率时，发送时会在此等待1.04ms死循环,影响大循环周期
	//在主程序中,发送数据前判断
//    while(USART_GetFlagStatus(USARTX, USART_FLAG_TXE) != SET);
} 

uint8_t USART_SendDataStu(USART_TypeDef *USARTX)
{
	if(USART_GetFlagStatus(USARTX, USART_FLAG_TXE) != SET)
	{
		return 0;
	}else
	{
		return 1;
	}
}

//485 1接收中断
void USART2_IRQHandler(void)
{
	u8 u8Tmp;

    if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)	//接收中断
	{
		if(1 == HostComm.InitOk)
		 {
			*HostComm.pbRptr ++ = USART_ReceiveData(USART2);//读取接收到的数据
			if(HostComm.pbRptr >= HostComm.ReceBuf + RECE_BUF_LEN)
			{
				HostComm.pbRptr = HostComm.ReceBuf;		
			}
		} else {
			u8Tmp = USART_ReceiveData(USART2);//读取接收到的数据
			u8Tmp = u8Tmp;//为了去编译提示
		}
	}
	
	if(SET == USART_GetITStatus(USART2, USART_IT_TC))
	{			
		if(HostComm.SendLen)
		{		
			USART_SendData(USART2, *HostComm.pbSendPtr++);
			HostComm.SendLen--;
			
		}else
		{			
			UART2_485_SND_DIS();
			//关闭发送中断
			USART_ITConfig(USART2, USART_IT_TC, DISABLE);
		}
	}
	
	    //上溢错误
    if(USART_GetFlagStatus(USART2, USART_FLAG_ORE) != RESET) // 检查ORE标志
    {
		USART_ReceiveData(USART2);
    }

    //检测到噪声标志
    if(USART_GetFlagStatus(USART2, USART_FLAG_NE) != RESET) // 检查NE标志
    {
        USART_ReceiveData(USART2);
    }

    //帧错误
    if(USART_GetFlagStatus(USART2, USART_FLAG_FE) != RESET) // 检查FE标志
    {
		USART_ReceiveData(USART2);
    }
	
	 //校验错误
    if(USART_GetFlagStatus(USART2, USART_FLAG_PE) != RESET) // 检查FE标志
    {
		USART_ReceiveData(USART2);
    }

}

//485 2接收中断
void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)	//接收中断
	{
		*SlaveComm.RxData.pbRcvPtr ++ = USART_ReceiveData(USART3);//读取接收到的数据
		if(SlaveComm.RxData.pbRcvPtr >= SlaveComm.RxData.ReceBuf + INS_RECE_BUF_LEN)
		{
			SlaveComm.RxData.pbRcvPtr = SlaveComm.RxData.ReceBuf;		
		}
	}
	
	if(SET == USART_GetITStatus(USART3, USART_IT_TC))
	{			
		if(SlaveComm.TxData.SendLen)
		{		
			USART_SendData(USART3, *SlaveComm.TxData.pbSendPtr++);
			SlaveComm.TxData.SendLen--;
			
		}else
		{			
			UART3_485_SND_DIS();
			//关闭发送中断
			USART_ITConfig(USART3, USART_IT_TC, DISABLE);
		}
	}
	
	    //上溢错误
    if(USART_GetFlagStatus(USART3, USART_FLAG_ORE) != RESET) // 检查ORE标志
    {
		USART_ReceiveData(USART3);
    }

    //检测到噪声标志
    if(USART_GetFlagStatus(USART3, USART_FLAG_NE) != RESET) // 检查NE标志
    {
        USART_ReceiveData(USART3);
    }

    //帧错误
    if(USART_GetFlagStatus(USART3, USART_FLAG_FE) != RESET) // 检查FE标志
    {
		USART_ReceiveData(USART3);
    }
	
	 //校验错误
    if(USART_GetFlagStatus(USART3, USART_FLAG_PE) != RESET) // 检查FE标志
    {
		USART_ReceiveData(USART3);
    }
}

//接收中断-显示屏
void UART4_IRQHandler(void)
{
	u8 u8Tmp;
	uint16_t tmp_tail = 0;

    if(USART_GetITStatus(UART4, USART_IT_RXNE) != RESET)	//接收中断
	{
		if(1 == HostComm.InitOk)
		{
			tmp_tail = g_Uart4RcvQueue.tail + 1;
			if (tmp_tail >= UART_RX_LEN) {
				tmp_tail = 0;
			}

			if(tmp_tail != g_Uart4RcvQueue.head) {
				g_Uart4RcvQueue.queue[g_Uart4RcvQueue.tail] = USART_ReceiveData(UART4);//读取接收到的数据
				g_Uart4RcvQueue.tail = tmp_tail;
			}
			else {//用户这里做缓存满的处理,
				tmp_tail = tmp_tail;//clear RXRDY flag.
			}
		} else {
			u8Tmp = USART_ReceiveData(UART4);//读取接收到的数据
			u8Tmp = u8Tmp;//为了去编译提示
		}
	}
}

//接收中断
void UART5_IRQHandler(void)
{
	u8 u8Tmp;

    if(USART_GetITStatus(UART5, USART_IT_RXNE) != RESET)	//接收中断
	{
//		if(1 == HostComm.InitOk)
//		{
//			*HostComm.pbRptr ++ = USART_ReceiveData(UART5);//读取接收到的数据
//			if(HostComm.pbRptr >= HostComm.ReceBuf + RECE_BUF_LEN)
//			{
//				HostComm.pbRptr = HostComm.ReceBuf;		
//			}
//		} else {
			u8Tmp = USART_ReceiveData(UART5);//读取接收到的数据
			u8Tmp = u8Tmp;//为了去编译提示
//		}
	}
}
