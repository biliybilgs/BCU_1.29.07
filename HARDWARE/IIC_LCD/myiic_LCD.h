#ifndef __MYIIC_H
#define __MYIIC_H
#include "sys.h"

//IO操作函数	 
#define IIC_LCD_SCL    PDout(12) //SCL
#define IIC_LCD_SDA    PDout(11) //SDA	 
#define READ_LCD_SDA   PDin(11)  //输入SDA 

//IIC所有操作函数
void IIC_LCD_Init(void);                //初始化IIC的IO口				 
void IIC_LCD_Start(void);				//发送IIC开始信号
void IIC_LCD_Stop(void);	  			//发送IIC停止信号
void IIC_LCD_Send_Byte(u8 txd);			//IIC发送一个字节
u8 IIC_LCD_Read_Byte(unsigned char ack);//IIC读取一个字节
u8 IIC_LCD_Wait_Ack(void); 				//IIC等待ACK信号
void IIC_LCD_Ack(void);					//IIC发送ACK信号
void IIC_LCD_NAck(void);				//IIC不发送ACK信号

void IIC_LCD_Write_One_Byte(u8 daddr,u8 addr,u8 data);
u8 IIC_LCD_Read_One_Byte(u8 daddr,u8 addr);	  
#endif
















