#include "myiic_LCD.h"
#include "delay.h"
#include "usart.h"

//数据方向
void SDA_LCD_OUT(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;	          //初始化SDA
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	  //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOD, &GPIO_InitStructure); 
}
//数据方向
void SDA_LCD_IN(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;	          //初始化SDA
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	  //浮空输入
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOD, &GPIO_InitStructure); 
}

//初始化IIC
void IIC_LCD_Init(void)
{					     
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(	RCC_APB2Periph_GPIOD, ENABLE );	//使能GPIOB时钟
	   
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11|GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP ;   //推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	GPIO_SetBits(GPIOD,GPIO_Pin_11|GPIO_Pin_12); 	//PB6,PB7 输出高
}
//产生IIC起始信号
void IIC_LCD_Start(void)
{
	SDA_LCD_OUT();     //sda线输出
	IIC_LCD_SDA=1;	  	  
	IIC_LCD_SCL=1;
	delay_us(4);
 	IIC_LCD_SDA=0;//START:when CLK is high,DATA change form high to low 
	delay_us(4);
	IIC_LCD_SCL=0;//钳住I2C总线，准备发送或接收数据 
}	  
//产生IIC停止信号
void IIC_LCD_Stop(void)
{
	SDA_LCD_OUT();//sda线输出
	IIC_LCD_SCL=0;
	IIC_LCD_SDA=0;//STOP:when CLK is high DATA change form low to high
 	delay_us(4);
	IIC_LCD_SCL=1; 
	IIC_LCD_SDA=1;//发送I2C总线结束信号
	delay_us(4);							   	
}
//等待应答信号到来
//返回值：1，接收应答失败
//        0，接收应答成功
u8 IIC_LCD_Wait_Ack(void)
{
	u8 ucErrTime=0;
	SDA_LCD_IN();      //SDA设置为输入  
	IIC_LCD_SDA=1;delay_us(1);	   
	IIC_LCD_SCL=1;delay_us(1);	 
	while(READ_LCD_SDA)
	{
		ucErrTime++;
		if(ucErrTime>250)
		{
			IIC_LCD_Stop();
			return 1;
		}
	}
	IIC_LCD_SCL=0;//时钟输出0 	   
	return 0;  
} 
//产生ACK应答
void IIC_LCD_Ack(void)
{
	IIC_LCD_SCL=0;
	SDA_LCD_OUT();
	IIC_LCD_SDA=0;
	delay_us(2);
	IIC_LCD_SCL=1;
	delay_us(2);
	IIC_LCD_SCL=0;
}
//不产生ACK应答		    
void IIC_LCD_NAck(void)
{
	IIC_LCD_SCL=0;
	SDA_LCD_OUT();
	IIC_LCD_SDA=1;
	delay_us(2);
	IIC_LCD_SCL=1;
	delay_us(2);
	IIC_LCD_SCL=0;
}					 				     
//IIC发送一个字节
//返回从机有无应答
//1，有应答
//0，无应答			  
void IIC_LCD_Send_Byte(u8 txd)
{                        
    u8 t;   
	SDA_LCD_OUT(); 	    
    IIC_LCD_SCL=0;//拉低时钟开始数据传输
    for(t=0;t<8;t++)
    {              
        //IIC_SDA=(txd&0x80)>>7;
		if((txd&0x80)>>7)
			IIC_LCD_SDA=1;
		else
			IIC_LCD_SDA=0;
		txd<<=1; 	  
		delay_us(2);   //对TEA5767这三个延时都是必须的
		IIC_LCD_SCL=1;
		delay_us(2); 
		IIC_LCD_SCL=0;	
		delay_us(2);
    }	 
} 	    
//读1个字节，ack=1时，发送ACK，ack=0，发送nACK   
u8 IIC_LCD_Read_Byte(unsigned char ack)
{
	unsigned char i,receive=0;
	SDA_LCD_IN();//SDA设置为输入
    for(i=0;i<8;i++ )
	{
        IIC_LCD_SCL=0; 
        delay_us(2);
				IIC_LCD_SCL=1;
        receive<<=1;
        if(READ_LCD_SDA)receive++;   
		delay_us(1); 
    }					 
    if (!ack)
        IIC_LCD_NAck();//发送nACK
    else
        IIC_LCD_Ack(); //发送ACK   
    return receive;
}



























