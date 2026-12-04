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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SPI_GPIO_H_
#define __SPI_GPIO_H_

#ifdef __cplusplus
 extern "C" {
#endif  /* __cplusplus */

/* INCLUDES ----------------------------------------------------------------- */
#include "stm32f10x.h"
#include "sys.h"

/** 
 * @addtogroup spi_gpio
 * @{
 */

/* TYPEDEFS ----------------------------------------------------------------- */

/* MACROS  ------------------------------------------------------------------ */

#define DATA_SAVE_DEVICE_SPI		//SST25VF020B

#define SST25_CE		PEout(9)
#define SST25_MISO		PEin(10)
#define SST25_MOSI		PEout(7)
#define SST25_SCK		PEout(8)
//#define SST25_WP		PCout(15)	//硬件直接拉高
//#define SST25_HOLD		PEout(4)	//硬件直接拉高

#ifdef DATA_SAVE_DEVICE_SPI
////	//数据存放的起始地址
////	#define		PAR_EEPROM_ADDR			0x002000	//系统参数(0x002000-0x002FFF)
////	#define     ADJ_EEPROM_ADDR			0x001000   	//校准参数(0x001000-0x001FFF)
////	#define     OTHER_EEPROM_ADDR		0x003000   	//其他参数(0x003000-0x003FFF)

	//SST25CMD寄存器
	#define SST25_READ					0x03	//读存储器
	#define SST25_READ_FAST				0x0B	//快速读存储器
	#define SST25_SECTOR_REASE_4K		0x20	//4K扇区擦除
	#define SST25_SECTOR_REASE_32K		0x52	//32K扇区擦除
	#define SST25_SECTOR_REASE_64K		0xD8	//64K扇区擦除
	#define SST25_CHIP_REASE			0x60	//全片擦除
	#define SST25_BYTE_PROGRAM			0x02	//字节编程
	#define SST25_AAI_PROGRAM			0xAD	//自动地址递增编程
	#define SST25_RDSR					0x05	//读状态寄存器
	#define SST25_RDSR1					0x35	//读状态寄存器1
	#define SST25_EWSR					0x50	//使能写状态寄存器/更改状态寄存器时需要使能
	#define SST25_WRSR					0x01	//写状态寄存器
	#define SST25_WREN					0x06	//写使能//每次写操作都需要使能，操作完成后自动复位
	#define SST25_WRDI					0x04	//写禁止
	#define SST25_READ_ID				0x90	//读ID
	#define SST25_RAED_JEDEC_ID			0x9F	//JEDEC ID
	
	//status
	#define SST25_BUSY	0x01//1 = Internal write operation is in progress
	#define SST25_WEL	0x02//1 = Device is memory write enabled
	#define SST25_BP0	0x04//Indicate current level of block write protection (see )
	#define SST25_BP1	0x08//Indicate current level of block write protection (see )
	#define SST25_RSVD	0x30//
	#define SST25_AAI	0x40//1 = AAI programming mode; 0 = Byte Program mode
	#define SST25_BPL	0x80//1 = BP1, BP0 are read-only bits; 0 = BP1, BP0 are read/writable
	
#elif defined DATA_SAVE_DEVICE_IIC
//数据存放的起始地址//FM24V10: 128KB(0x00000-0x1FFFF)
	#define		PAR_EEPROM_ADDR			0x02000		//系统参数(0x002000-0x002FFF)
	#define     ADJ_EEPROM_ADDR			0x01000   	//校准参数(0x001000-0x001FFF)
	#define     OTHER_EEPROM_ADDR		0x03000   	//其他参数(0x003000-0x003FFF)
#endif

/* CONSTANTS  --------------------------------------------------------------- */

/* GLOBAL VARIABLES --------------------------------------------------------- */

/* GLOBAL FUNCTIONS --------------------------------------------------------- */
#ifdef DATA_SAVE_DEVICE_SPI
	void InitSST25VF_GPIO(void);
	void SendByte(u8 out);
	u8 GetByte(void);
	u8 ReadStatusRegister(void);
	void EWSR(void);
	void WRSR(u8 byte);
	u32 ReadChipId(u8 ID_addr);
	u32 JedecIDRead(void);
	u8 Read(u32 Dst);
	void WaitBusy(void);
	void SST25_Erase_32K(u32 Dst);
	void SST25_Erase_64K(u32 Dst);
	void SST25_Erase_4K(u32 Dst);
	void SST25_EraseAll(void);
	void SST25_ReadFast(u32 Dst,u8 *psave,u32 no_bytes);
	void ExternFlashPageProgram(u32 Dst,u8 *pupper,u32 amount);

	void SST25_WriteByte(u32 Dst,u8 *pupper);
	
	void SST25_WriteAAI(u32 addr, u8 *buf, u32 len);
#endif

/* LOCAL VARIABLES ---------------------------------------------------------- */

/* LOCAL FUNCTIONS ---------------------------------------------------------- */


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* __SPI_GPIO_H_ */

/**
 * @}
 */

/***************************** END OF FILE ************************************/

