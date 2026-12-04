#ifndef __TIMER_H
#define __TIMER_H
#include "sys.h"

/* MACROS  ------------------------------------------------------------------ */
#define DEVICE_32BIT

extern u32 g_u32HalfMsCnt;//0.5∫¡√Î∆Ê ˝∆˜

void TIM2_Int_Init(u16 arr,u16 psc);
void TIM3_Int_Init(u16 arr,u16 psc);
 
uint32_t Timer_GetHalfMs(void);
uint32_t Timer_GetHalfMsDif(uint32_t bTime, uint32_t eTime);

uint32_t Timer_GetMs(void);
uint32_t Timer_GetSec(void);
uint32_t Timer_GetMsDif(uint32_t bTime, uint32_t eTime);
uint32_t Timer_GetSecDif(uint32_t bTime, uint32_t eTime);
void Timer_DelayMs(uint16_t ntime);


#endif
