#ifndef __UART_H
#define __UART_H

#include "stdio.h"	
#include "sys.h" 


#define COM1        USART1
#define COM2        USART2
#define COM3        USART3
#define COM4        UART4
#define COM5        UART5														  

#define COM_HOST   		COM2 		 // 上位机通信 485
#define COM_AIR   		COM3 		 // 空调
#define COM_TOUCH   	COM4		 // 触摸屏通讯


#define UART_RX_LEN 100  //接收缓存长度

typedef struct
{
	uint8_t queue[UART_RX_LEN];
	uint16_t head;
	uint16_t tail;
}UartQueueR_t;//队列
extern UartQueueR_t g_Uart4RcvQueue;//接收队列


void UART1_Init(u32 bound);
void UART2_Init(u32 bound);
void UART3_Init(u32 bound);
void UART4_Init(u32 bound);
void UART5_Init(u32 bound);

void USART_SendDat(USART_TypeDef *USARTX, char data);
uint8_t USART_SendDataStu(USART_TypeDef *USARTX);
void USART2_Init(uint8_t BaudRateIndex, uint8_t CheckDigitIndex, uint8_t StopBitsIndex);
#endif


