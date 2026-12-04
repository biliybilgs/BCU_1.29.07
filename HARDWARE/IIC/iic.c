//模拟IIC
#include "iic.h"
#include "delay.h"

//模拟IIC
#include "IIC.h"
#include "delay.h"

//初始化IIC
void IIC_Init(void)
{					     			
	GPIO_InitTypeDef GPIO_InitStructure;
	
	//FM_SDA->PB10
	//FM_SCL->PB11
//	//FM_WP1->PA15
//	//FM_WP2->PB14	
//	//FM_WP3->PB15

//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);		
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		
//	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);	
	   
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;   //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_SetBits(GPIOB, GPIO_Pin_10 | GPIO_Pin_11); 	//PB10,PB11 输出高	都为高则为总线空闲状态

	
//	//FM_WP1
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;   //推挽输出
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//	GPIO_Init(GPIOA, &GPIO_InitStructure);
//	GPIO_SetBits(GPIOA,GPIO_Pin_15);		//写禁止

//	//FM_WP2 & FM_WP3
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14 | GPIO_Pin_15;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;   //推挽输出
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//	GPIO_Init(GPIOB, &GPIO_InitStructure);
//	GPIO_SetBits(GPIOB,GPIO_Pin_14 | GPIO_Pin_15);		//写禁止

//	//FM_SDA & FM_SCL
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
//	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;   //推挽输出
//	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
//	GPIO_Init(GPIOD, &GPIO_InitStructure);
//	GPIO_SetBits(GPIOD,GPIO_Pin_10 | GPIO_Pin_11); 	//都为高则为总线空闲状态
	
}

//数据方向
void SDA_OUT(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;	          //初始化SDA
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	  //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure); 
}
//数据方向
void SDA_IN(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;	          //初始化SDA
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	  //浮空输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure); 
}

//产生IIC起始信号
void IIC_Start(u8 DevAddr)   	//SCL为高电平时SDA为下降沿
{
////	if((DevAddr == DEV_ADDR_0) || (DevAddr == (DEV_ADDR_0 |0x02)))
////	{
////		IIC_WP_01 = 0;
////	}else if((DevAddr == DEV_ADDR_1) || (DevAddr == (DEV_ADDR_1 |0x02)))
////	{
////		IIC_WP_02 = 0;
////	}else if((DevAddr == DEV_ADDR_2) || (DevAddr == (DEV_ADDR_2 |0x02)))
////	{
////		IIC_WP_03 = 0;
////	}
	
	SDA_OUT();     		//SDA设为输出
	IIC_SDA=1;	  	  
	IIC_SCL=1;
	delay_us(4);
 	IIC_SDA=0;			//START:when CLK is high,DATA change form high to low 
	delay_us(4);
	IIC_SCL=0;			//钳住I2C总线，准备发送或接收数据 
}	  
//产生IIC停止信号
void IIC_Stop(u8 DevAddr)		//SCL为高电平时SDA为上升沿
{
	SDA_OUT();			//SDA设为输出
	IIC_SCL=0;
	IIC_SDA=0;			//STOP:when CLK is high DATA change form low to high
 	delay_us(4);
	IIC_SCL=1; 
	delay_us(4);
	IIC_SDA=1;			//发送I2C总线结束信号	

////	if((DevAddr == DEV_ADDR_0) || (DevAddr == (DEV_ADDR_0 |0x02)))
////	{
////		IIC_WP_01 = 1;
////	}else if((DevAddr == DEV_ADDR_1) || (DevAddr == (DEV_ADDR_1 |0x02)))
////	{
////		IIC_WP_02 = 1;
////	}else if((DevAddr == DEV_ADDR_2) || (DevAddr == (DEV_ADDR_2 |0x02)))
////	{
////		IIC_WP_03 = 1;
////	}
}
//IIC发送一个字节
//返回从机有无应答
//1，有应答
//0，无应答			  
void IIC_Send_Byte(u8 txd)
{                        
    u8 t;   
	SDA_OUT(); 	    
    IIC_SCL=0;				//拉低时钟开始数据传输
    for(t=0;t<8;t++)
    {              
		if((txd&0x80)>>7)
		{
			IIC_SDA=1;		
		}else
		{
			IIC_SDA=0;		
		}

		txd <<= 1; 	  
		delay_us(2);   //对TEA5767这三个延时都是必须的
		IIC_SCL=1;
		delay_us(2); 
		IIC_SCL=0;	
		delay_us(2);
    }	 
} 

//等待应答信号到来
//返回值：1，接收应答失败	0，接收应答成功
u8 IIC_Wait_Ack(void)
{
	u8 ucErrTime=0; 

	SDA_IN();      		//SDA设置为输入 
	IIC_SDA=1;
	delay_us(1);	   
	IIC_SCL=1;
	delay_us(1);	 
	while(READ_SDA)
	{
		ucErrTime++;
		if(ucErrTime>250)
		{
			return 1;
		}
	}
	IIC_SCL=0;//时钟输出0 	   
	return 0;  
} 
//产生ACK应答
void IIC_Ack(void)
{
	IIC_SCL=0;
	SDA_OUT();
	IIC_SDA=0;
	delay_us(2);
	IIC_SCL=1;
	delay_us(2);
	IIC_SCL=0;
}
//不产生ACK应答		    
void IIC_NAck(void)
{
	IIC_SCL=0;
	SDA_OUT();
	IIC_SDA=1;
	delay_us(2);
	IIC_SCL=1;
	delay_us(2);
	IIC_SCL=0;
}					 				     
	    
//读1个字节，ack=1时，发送ACK，ack=0，发送nACK   
u8 IIC_Read_Byte(u8 ack)
{
	u8 byI,receive=0;
	
	SDA_IN();//SDA设置为输入
	IIC_SDA=1;
    for(byI=0;byI<8;byI++ )
	{
        IIC_SCL=0; 
        delay_us(2);
		IIC_SCL=1;
        receive<<=1;
        if(READ_SDA)
		{
		 	receive++; 
		}  
		delay_us(1); 
    }	
	
    if(!ack)
	{
        IIC_NAck();//发送nACK	
	}else
	{
        IIC_Ack(); //发送ACK  	
	}
	
    return receive;
}

/****************************************************************************
I2C写数据
uchar DevAddr：	 器件地址
uchar mem_addr： 器件内部存储器地址
uchar *buf：     写入数据保存的缓冲区地址
uchar count：    写入数据长度
****************************************************************************/
u8 I2CWriteByte(u8 DevAddr, u8 PageNum, u16 mem_addr, u8 *DDATAp, u16 count)
{ 
	u16 byI;	
	
	if(PageNum == 1)
	{
		DevAddr = DevAddr | 0x02;
	}
	
	//IIC启动
	IIC_Start(DevAddr);		
	//发送器件地址
	IIC_Send_Byte(DevAddr & 0xFE);	//写操作最低为置0
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}
	//发送寄存器地址
	IIC_Send_Byte(mem_addr >> 8);	//高字节
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}
	//发送寄存器地址
	IIC_Send_Byte(mem_addr);		//低字节
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}	
	//发送数据
	for(byI=0; byI<count; byI++)
	{    
		//发送字节数据
		IIC_Send_Byte(*DDATAp);
		//等待ACK应答
		if(IIC_Wait_Ack())
		{	
			IIC_Stop(DevAddr);	//IIC停止	
			return 1; 
		}
		
		DDATAp ++;
	}
	//IIC停止
	IIC_Stop(DevAddr);	
	
	return 0;
}

/*********************************************
I2C读数据
uchar chip_addr：器件地址
uchar mem_addr： 器件内部存储器地址
uchar *buf：     读出数据保存的缓冲区地址
uchar count：    读出数据长度
*********************************************/
u8 I2CReadByte(u8 DevAddr, u8 PageNum, u16 mem_addr, u8 *DATAp, u16 count)
{ 
	u16 byI;	
	
	if(PageNum == 1)
	{
		DevAddr = DevAddr | 0x02;
	}
	
	//IIC启动
	IIC_Start(DevAddr);	
	//发送设备地址
	IIC_Send_Byte(DevAddr);
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}
	//发送寄存器高字节	
	IIC_Send_Byte(mem_addr >> 8);
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}
	//发送寄存器低字节	
	IIC_Send_Byte(mem_addr);
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	} 
	
	//IIC启动
	IIC_Start(DevAddr);	
	//发送设备地址
	IIC_Send_Byte(DevAddr | 0x01);	
	//等待ACK应答
	if(IIC_Wait_Ack())
	{	
		IIC_Stop(DevAddr);	//IIC停止	
		return 1; 
	}
	
	for(byI=0;byI<count-1;)
	{ 		
		*DATAp= IIC_Read_Byte(1);  // read IIC datawhile       	
		DATAp++;
		byI++;
	}
	
	*DATAp= IIC_Read_Byte(0);  //最后一个不需要ACK应答

	IIC_Stop(DevAddr);// STOP bit;//发送停止信号	

	return 0;	
}

