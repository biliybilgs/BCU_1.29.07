#ifndef __SPI_H
#define __SPI_H
#include "sys.h"
				  	    													  
void SPI2_Init(void);			 //初始化SPI口
void SPI2_SetSpeed(u8 SpeedSet); //设置SPI速度   
u8 SPI2_ReadWriteByte(u16 TxData);//SPI总线读写一个字节

#define	SPI_CS			PBout(12)

#endif
