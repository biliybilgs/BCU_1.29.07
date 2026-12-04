/**
  ******************************************************************************
  *               Copyright(C) 2020-2030 ECUBE All Rights Reserved
  *
  * @file     spi_gpio.c
  * @author   scf
  * @version  V1.00
  * @date     2021-08-12
  * @brief    Use Gpio to simulate spi sequence.
  ******************************************************************************
  * @history
  */

/* INCLUDES ----------------------------------------------------------------- */
#include "spi_gpio.h"
#include "delay.h"

/** 
 * @defgroup spi_gpio
 * @brief Use Gpio to simulate spi sequence.
 * @{
 */

/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */

/* GLOBAL FUNCTIONS --------------------------------------------------------- */

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */


#ifdef DATA_SAVE_DEVICE_SPI

//引脚状态初始化
void InitSST25VF_GPIO(void)
{
	SST25_CE = 1;	//片选禁止使能,低电平有效
	SST25_SCK = 0;	//SCK空闲时为低，SPI为MODE0
	SST25_MISO = 1;
	SST25_MOSI = 1;
	
	EWSR();					//写使能寄存器
	WRSR(0x00);				//写状态寄存器，BPL=0;BP0~3=0000,NO Protect
}

//发送一个字节
void SendByte(u8 out)
{
	u8 i;
	for(i=0;i<8;i++)
	{
		if((out & (0x80>>i)) == (0x80>>i))
		{
			SST25_MOSI = 1;
		}else
		{
			SST25_MOSI = 0;
		}
		delay_us(1);
		SST25_SCK = 1;
		delay_us(1);
		SST25_SCK = 0; 
	}
}

//接收一个字节
u8 GetByte()
{
	u8 i = 0, in = 0, temp = 0;
	for (i = 0; i < 8; i++)
	{
		in = (in << 1);			
		temp = SST25_MISO;
		
		SST25_SCK = 1;
		delay_us(1);
		if(temp == 1)
		{
			in = in | 0x01;
		}
		SST25_SCK = 0;
	}
	return in;
}

//读取寄存器状态
u8 ReadStatusRegister()
{
	u8 byte = 0;
	
	SST25_CE = 0;		//Enable Device
	
	SendByte(SST25_RDSR);
	byte = GetByte();
	
	SST25_CE = 1;		//Disable device
	delay_us(1);
	
	return byte;
}

//使能写状态寄存器
void EWSR()
{
	SST25_CE = 0;
	SendByte(SST25_EWSR);
	SST25_CE = 1;
	delay_us(1);
}

//写状态寄存器
void WRSR(u8 byte)
{
	SST25_CE = 0;
	SendByte(SST25_WRSR);
	SendByte(byte);	//only bits 2,3,4,5,7 can be written
	SST25_CE = 1;	
	delay_us(1);
}

//写使能
void WREN()
{
	SST25_CE = 0;
	SendByte(SST25_WREN);
	SST25_CE = 1;	
	delay_us(1);
	
}

//写禁止
void WRDI()
{
	SST25_CE = 0;
	SendByte(SST25_WRDI);
	SST25_CE = 1;
	delay_us(1);
	
	WaitBusy();
	
	//Any program operation in progress may continue up to TBP(10us)
	//after executing the WRDI instruction
	delay_us(30);
}

//读器件地址
u32 ReadChipId(u8 ID_addr)
{
	u32 byte=0;
	SST25_CE = 0;
	SendByte(SST25_READ_ID);	//send
	SendByte(0x00);				//send address
	SendByte(0x00);				//send address
	SendByte(ID_addr);			//信息存放于 000000H or 000001H
	byte = (byte | GetByte()) << 8;
	byte = (byte | GetByte());
	SST25_CE = 1;	
	
	delay_us(1);
	
	return byte;
}

//JEDEC_ID
u32 JedecIDRead()
{
	u32 temp=0;	
	SST25_CE = 0;
	SendByte(SST25_RAED_JEDEC_ID);
	temp = (temp | GetByte()) << 8;
	temp = (temp | GetByte()) << 8;
	temp = (temp | GetByte());
	SST25_CE = 1;

	delay_us(1);
	
	return temp;
}

//读数据
u8 Read(u32 Dst)
{
	u8 byte=0;
	
	SST25_CE = 0;
	SendByte(SST25_READ);
	SendByte(((Dst & 0xFFFFFF) >> 16));	//send 3 address bytes
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));
	byte = GetByte();
	SST25_CE = 1;	
	
	delay_us(1);
	
	return byte;
}

//等待忙标志结束
void WaitBusy()
{
//	u8 temp=1,i;
//	
//	SST25_CE = 0;
//	SendByte(SST25_RDSR);
//	while(temp == 1)
//	{
//		for (i = 0; i < 8; i++)
//		{
//			SST25_SCK = 1;
//			SST25_SCK = 0;
//		}
//		temp = SST25_MISO;	//忙标志
//	}
//	SST25_CE = 1;
	
	while((ReadStatusRegister() & SST25_BUSY) == SST25_BUSY);
}

//擦除32K块
void SST25_Erase_32K(u32 Dst)
{
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);	
	SST25_CE = 1;
	
	delay_us(1);
	
	SST25_CE = 0;	
	SendByte(SST25_SECTOR_REASE_32K);
	SendByte(((Dst & 0xFFFFFF) >> 16));
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));		
	SST25_CE = 1;	
	
	delay_ms(25);//// wait TSE(25ms) for the completion ofthe internal self-timed Sector Erase cycle
	
	WaitBusy();		
}

//擦除64K块
void SST25_Erase_64K(u32 Dst)
{
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);	
	SST25_CE = 1;
	
	//擦除64K扇区
	SST25_CE = 0;	
	SendByte(SST25_SECTOR_REASE_64K);
	SendByte(((Dst & 0xFFFFFF) >> 16));
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));		
	SST25_CE = 1;	
	
	delay_ms(25);//// wait TSE(25ms) for the completion ofthe internal self-timed Sector Erase cycle
	
	WaitBusy();		
}

//4K扇区擦除	(实测的地址范围0x000-0xFFF->512字节->32K)
void SST25_Erase_4K(u32 Dst)
{
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);	
	SST25_CE = 1;
	
	delay_us(1);
	
	//4K扇区擦除
	SST25_CE = 0;	
	SendByte(SST25_SECTOR_REASE_4K);
	SendByte(((Dst & 0xFFFFFF) >> 16));
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));		
	SST25_CE = 1;	
	
	delay_ms(26);//// wait TSE(25ms) for the completion ofthe internal self-timed Sector Erase cycle
	
	WaitBusy();		
}

//整片擦除
void SST25_EraseAll()
{
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);	
	SST25_CE = 1;
	
	delay_us(1);
	
	//整片擦除
	SST25_CE = 0;	
	SendByte(SST25_CHIP_REASE);		
	SST25_CE = 1;	
	
	delay_ms(25);//// wait TSE(25ms) for the completion ofthe internal self-timed Sector Erase cycle
	
	WaitBusy();		
}

//快速随机读取多字节数据
//DST:地址,psave:存放地址,no_bytes:读取字节数
//从指定的单元输出数据，自动递增，SST25_CE=1截止，到达最大地址后(3FFFFH)自动归零(00000H)
void SST25_ReadFast(u32 Dst,u8 *psave,u32 no_bytes)
{
	u32 i=0;
	SST25_CE = 0;
	SendByte(SST25_READ_FAST);
	SendByte(((Dst & 0xFFFFFF) >> 16));
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));	
	SendByte(0xFF);				//空一个周期开始输出数据
	for(i=0;i<no_bytes;i++)
	{
		*psave ++ = GetByte();
	}
	SST25_CE = 1;
	
	delay_us(1);
	
}

//字节编程
void SST25_WriteByte(u32 Dst,u8 *pupper)
{
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);
	SST25_CE = 1;
	delay_us(1);
	
	SST25_CE = 0;
	SendByte(SST25_BYTE_PROGRAM);	//字节编程
	SendByte(((Dst & 0xFFFFFF) >> 16));
	SendByte(((Dst & 0xFFFF) >> 8));
	SendByte(((Dst & 0xFF)));
	SendByte(*pupper);
	SST25_CE = 1;
	delay_us(11);//Tbp = 10us. byte programm time.
	
	WaitBusy();
}


//多字节编程
//Dst:地址; 
//buf:数据缓冲区, 
//len:写入字节数, must be even.
//往指定的单元写入数据，自动递增，SST25_CE=1截止，到达最大地址后(3FFFFH)，停止。
void SST25_WriteAAI(u32 addr, u8 *buf, u32 len)
{
	u32 i;
	
	//写使能
	SST25_CE = 0;
	SendByte(SST25_WREN);
	SST25_CE = 1;
	delay_us(1);
	
	SST25_CE = 0;	
	SendByte(SST25_AAI_PROGRAM);//0xAD 自动地址递增编程
	SendByte(((addr & 0xFFFFFF) >> 16));
	SendByte(((addr & 0xFFFF) >> 8));
	SendByte(((addr & 0xFF)));
	SendByte(*buf);
	SendByte(*(buf+1));
	SST25_CE = 1;
	delay_us(1);
	
	WaitBusy();
	
	len = (len>>1);
	for(i=1; i<len; i++)//i=2; -> i=1; //20210912, scf.
	{
		SST25_CE = 0;
		SendByte(SST25_AAI_PROGRAM);//0xAD 自动地址递增编程
		SendByte(*(buf+i*2));
		SendByte(*(buf+i*2+1));
		SST25_CE = 1;
		delay_us(12);//Tbp = 10us. byte programm time.
 		
		WaitBusy();
	}
	WRDI();//SendByte(SST25_WRDI);//0x04	//写禁止	
}


#endif

/**
 * @brief
 * @param[in,out]
 * @return
 * @retval
 */


/**
 * @}
 */

