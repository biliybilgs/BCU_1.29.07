#ifndef _KEY_H
#define _KEY_H

#include "stm32f10x.h"

#define KEY1			PBin(5)
#define KEY2			PAin(12)
#define KEY3			PBin(1)

void CheckInContact_Key1(void);
void CheckInContact_Key2(void);
void CheckInContact_Key3(void);

void KEY_Init(void);



//button
#define		KEY1_STA_Press		0x01
#define		KEY1_STA_LongPress		0x02 

#define		KEY2_STA_Press		0x01
#define		KEY2_STA_LongPress		0x02 

#define		KEY3_STA_Press		0x01
#define		KEY3_STA_LongPress		0x02 

//±êÖ¾Î»
typedef struct
{	
	unsigned KEY1OnOff				:1;	
	unsigned KEY1OnOff_Long   :1;
	unsigned KEY2OnOff				:1;	
	unsigned KEY2OnOff_Long   :1;
	unsigned KEY3OnOff				:1;	
	unsigned KEY3OnOff_Long   :1;
	
	unsigned KEY2Lock				:1;	
	unsigned KEY2UnLock				:1;	
	
	unsigned KEY3Lock   		:1;
	
	unsigned SwitchDisplay		:1;	
	unsigned KEY1OnEn			:1;		
	unsigned KEY2OnEn			:1;		
	unsigned KEY3OnEn			:1;		

	
	unsigned LcdCtrl_Alert						:1;
	unsigned LcdCtrl_BatteryBack			:1;
	unsigned LcdCtrl_RoundBall				:1;
	unsigned LcdCtrl_HalfBall			   	:1;
	
	unsigned BATT_Dynamic_En							:1;
		
}TFLAGS;
extern TFLAGS  Flags;		//Flags.ChgAble2Chg

	
typedef struct{	
	u8 Key1;
	u8 Key1His;
	u8 Key2;
	u8 Key2His;
	u8 Key3;
	u8 Key3His;
}INRELAY_DAT;
extern INRELAY_DAT InRelayDat;



#endif

