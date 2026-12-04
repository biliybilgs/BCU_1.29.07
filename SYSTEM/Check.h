#ifndef _CHECK_H
#define _CHECK_H 

#ifdef  __cplusplus
extern  "C" {
#endif


#include "stm32f10x.h"
#include "CommonDefine.h"

void InitCheck(void);
void fnCheckProc(void);

typedef struct 
{
	u32 chkTim;	
	u32 glBattPackVoltSum;
	
}CHECK_CTX;

extern CHECK_CTX g_CheckCtx; //应用上下文



u8 CHECK_findBalNum(u16 balCtrl);
void CHECK_CellBalJudge(void);

#define IS_OUT_OF_RANGE(value, avg, upper, lower) ((value) > (avg) + (upper) || (value) < (avg) - (lower))

#ifdef  __cplusplus
}
#endif
#endif

