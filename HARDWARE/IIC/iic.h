#ifndef __MYIIC_H
#define __MYIIC_H
#include "sys.h"

#define DEV_ADDR_0	0xA0
#define DEV_ADDR_1	0xA4  //查看具体芯片资料  	Page 5
#define DEV_ADDR_2	0xA8  //查看具体芯片资料	1 0 1 0 A2 A1 A16 R/W

#define EEPROM_PAGE1	0
#define EEPROM_PAGE2	1

//IO方向设置
void SDA_OUT(void);
void SDA_IN(void);
//IO操作函数	 
#define IIC_SCL    PBout(10) //SCL
#define IIC_SDA    PBout(11) //SDA	 
#define READ_SDA   PBin(11)  //输入SDA 

////#define IIC_WP_01    PBout(15) //SCL
////#define IIC_WP_02    PBout(14) //SCL
////#define IIC_WP_03    PAout(15) //SCL

//IIC所有操作函数
void IIC_Init(void);                //初始化IIC的IO口				 
void IIC_Start(u8 DevAddr);				//发送IIC开始信号
void IIC_Stop(u8 DevAddr);	  			//发送IIC停止信号
void IIC_Send_Byte(u8 txd);			//IIC发送一个字节
u8 IIC_Read_Byte(u8 ack);			//IIC读取一个字节，ack=1时，发送ACK，ack=0，发送nACK 
u8 IIC_Wait_Ack(void); 				//IIC等待ACK信号
void IIC_Ack(void);					//IIC发送ACK信号
void IIC_NAck(void);				//IIC不发送ACK信号

void IIC_Write_One_Byte(u8 daddr,u8 addr,u8 data);
u8 IIC_Read_One_Byte(u8 daddr,u8 addr);	

u8 I2CWriteByte(u8 DevAddr, u8 PageNum, u16 mem_addr,u8 *DDATAp,u16 count);
u8 I2CReadByte(u8 DevAddr, u8 PageNum, u16 mem_addr,u8 *DATAp,u16 count);  

#endif


