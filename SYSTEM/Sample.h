#ifndef _TASK_ADCSAMPLE_H
#define _TASK_ADCSAMPLE_H

#ifdef  __cplusplus
extern  "C" {
#endif

#include "stm32f10x.h"
	
#define	  POS_I					    0  //+充电/放电电流
#define	  NEG_I				        1  //-充电/放电电流
#define	  DC_POS_V					2  //正边电压
#define	  DC_NEG_V					3  //负边电压
	
#define  MAX_NUM			21
#define	 MAX_CNT			20

#define  SAMP_MAX_CNT           40 // 
#define ADC_CENTER   (2048 * SAMP_MAX_CNT)

typedef struct 
{
	u16 		TEMP2[MAX_NUM]; 
	u16 		TEMP1[MAX_NUM];
			
	u16     SampCnt;
	s32     IPosAdcSum;
	s32     INegAdcSum;
	s32     DcVPosAdcSum;
	s32     DcVNegAdcSum;
	
	s32     IPosSum;
	s32     INegSum;
	s32     DcVPosSum;
	s32     DcVNegSum;
	
	u8      SampEndFlg;		
}ADCSAMPLE_CTX;

extern ADCSAMPLE_CTX	g_AdcSampleCtx;                // 表计采集上下文

void SAMP_Init(void);
void SAMP_Process(void);

#ifdef  __cplusplus
}
#endif
#endif
