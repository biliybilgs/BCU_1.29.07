#ifndef __ADC_H
#define __ADC_H	
#include "sys.h"

//采样AD通道
#define	CHAN_POS_I		ADC_Channel_7
#define	CHAN_NEG_I		ADC_Channel_6
#define	CHAN_DC_POS_V	ADC_Channel_5
#define	CHAN_DC_NEG_V	ADC_Channel_4

void Adc_Init(void);
u16  Get_Adc(u8 ch); 
u16 Get_Adc_Average(u8 ch,u8 times); 

#endif 
