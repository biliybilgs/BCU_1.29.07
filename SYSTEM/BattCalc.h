#ifndef _BATT_CALC_H
#define _BATT_CALC_H 

#ifdef  __cplusplus
extern  "C" {
#endif


#include "stm32f10x.h"

//#define CAL_SOC_TEST  //测试用

#define TABLE_01	0
#define TABLE_02	1
#define TABLE_03	2

#define	TEMP_TABLE_LENGTH			7   // 温度 7个档
#define	VOLT_TABLE_LENGTH			12  // soc 12个档
#define	RATE_TABLE_LENGTH			4   // 充/放电率 4个档

#define CORE_VOLT_MIN               1200 //100V

#define AD_SOC_TIM                  120 //3s
#define ALONE_TIME_1MIN             2400//10s
#define ALONE_TIME_2H               288000//2h

#define WINDOW_SIZE 10

typedef struct
{
	uint16_t ChgVoltPre2;
	uint16_t ChgVoltPre1;	
    uint16_t ChgVolt;
    uint16_t ChgVoltPlus1;
    uint16_t ChgVoltPlus2;
    uint8_t  ChgIndex;
	
    uint16_t DischgVoltPre2;
	uint16_t DischgVoltPre1; 
	uint16_t DischgVolt; 
    uint16_t DischgVoltSub1;
    uint16_t DischgVoltSub2;
    uint8_t  DischgIndex;
}ESTIMATE_DATA_T;

void InitBattCalc(void);
void fnBattCalcProc(void);
void fnSocCalc(void);
void fnSohCalc(void);
void fnPowerCalc(void);
void fnPowerOnCalSOC(void);

void EstimateSocOnChg(uint8_t temp_index, uint8_t rate_index, uint8_t soc, ESTIMATE_DATA_T *ptr);
void EstimateSocOnDisChg(uint8_t temp_index, uint8_t rate_index, uint8_t soc, ESTIMATE_DATA_T *ptr);
//void EstimateSocOnChg(uint8_t temp_index, uint16_t cell_volt, uint8_t rate_index, ESTIMATE_DATA_T *ptr);
//void EstimateSocOnDisChg(uint8_t temp_index, uint16_t cell_volt, uint8_t rate_index, ESTIMATE_DATA_T *ptr);

#ifdef  __cplusplus
}
#endif
#endif


