#include "stm32f10x.h"
#include "key.h"
#include "sys.h" 
#include "timer.h"
#include "delay.h"
#include "HT16C21.h"
#include <stdbool.h>
#include <stdio.h>

u16 InRelayStaChk_KEY1[2] = {0};
u16 InRelayStaChk_KEY2[2] = {0};
u16 InRelayStaChk_KEY3[2] = {0};
INRELAY_DAT InRelayDat;
int keyNum_Waring=0,keyNum_main=0,key2Long=0;

void KEY_Init(void) 
{ 
 	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);//使能PORTA,PORTE时钟
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD; //PB0设置成输入，默认下拉	
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;//50M翻转速度
	GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.0
}

void CheckInContact_Key1(void)
{
	if(!Flags.KEY1OnEn)	return;	//100ms
	Flags.KEY1OnEn = 0;	
	
	//按键动作检测
	if(!KEY1)
	{
		if(InRelayStaChk_KEY1[1] < 12)	//1.2s
		{
			InRelayStaChk_KEY1[1] ++;
			
			if(InRelayStaChk_KEY1[1] > 2)	//0.2s
			{
				InRelayDat.Key1 |= KEY1_STA_Press;
			}
		}else
		{
			InRelayDat.Key1 |= KEY1_STA_LongPress;
		}
	}else
	{
		Flags.KEY1OnOff = 0;
		Flags.KEY1OnOff_Long = 0;
		
		InRelayStaChk_KEY1[1] = 0;
		InRelayDat.Key1 &= ~KEY1_STA_Press;
		InRelayDat.Key1 &= ~KEY1_STA_LongPress;
		
		InRelayDat.Key1His &= ~KEY1_STA_Press;
		InRelayDat.Key1His &= ~KEY1_STA_LongPress;
	}
	//按键按下0.2s后
	if((InRelayDat.Key1& KEY1_STA_Press) ^ (InRelayDat.Key1His & KEY1_STA_Press))	//按键松开之前只执行一次
	{		
		InRelayDat.Key1His|= KEY1_STA_Press;
		BATT_DynamicDisplay(0);
		Flags.KEY1OnOff = 1;
	}
	//按键连续按下1.2S
	if((InRelayDat.Key1 & KEY1_STA_LongPress) ^ (InRelayDat.Key1His & KEY1_STA_LongPress))	//按键松开之前只执行一次
	{
		InRelayDat.Key1His |= KEY1_STA_LongPress;
		Flags.KEY1OnOff_Long = 1;
	}
}

void CheckInContact_Key2(void)
{
	if(!Flags.KEY2OnEn)	return;	//100ms
	Flags.KEY2OnEn = 0;	
	//按键动作检测
	if(KEY2)
	{
		if(Flags.KEY2Lock)
			Flags.KEY2UnLock=1;	//不自锁
		else
			Flags.KEY2UnLock=0;//自锁
		
		if(InRelayStaChk_KEY2[1] < 12)	//1.2s
		{
			InRelayStaChk_KEY2[1] ++;
			
			if(InRelayStaChk_KEY2[1] > 2)	//0.2s
			{
				InRelayDat.Key2 |= KEY2_STA_Press;
			}
		}else
		{
			InRelayDat.Key2 |= KEY2_STA_LongPress;
		}
	}else
	{
		Flags.KEY2UnLock=1;	//不自锁
		Flags.KEY3Lock=1;//key3解锁
		
		Flags.KEY2OnOff = 0;
		Flags.KEY2OnOff_Long = 0;
		
		InRelayStaChk_KEY2[1] = 0;
		InRelayDat.Key2 &= ~KEY2_STA_Press;
		InRelayDat.Key2 &= ~KEY2_STA_LongPress;
		InRelayDat.Key2His &= ~KEY2_STA_Press;
		InRelayDat.Key2His &= ~KEY2_STA_LongPress;
	}
	//按键按下0.2s后
	if((InRelayDat.Key2& KEY2_STA_Press) ^ (InRelayDat.Key2His & KEY2_STA_Press))	//按键松开之前只执行一次
	{
		if(Flags.KEY2UnLock)//在key2按下之前key3没有按下
		{
			if(!Flags.SwitchDisplay) 
			{
				Flags.SwitchDisplay=1;
			}
	
			if(key2Long%2==1)//报错信息界面中的切页
			{
				keyNum_Waring--;
				keyNum_main=0;
			}
			else if(key2Long%2==0)//主界面中切页
			{
				keyNum_main--;
				keyNum_Waring=0;
			}	
			
			printf("%d",keyNum_Waring);
			InRelayDat.Key2His|= KEY2_STA_Press;
			Flags.KEY2OnOff = 1;
		}
	}
	//按键连续按下1.2S
	if((InRelayDat.Key2 & KEY2_STA_LongPress) ^ (InRelayDat.Key2His & KEY2_STA_LongPress))	//按键松开之前只执行一次
	{
		if(Flags.KEY2UnLock)//在key2按下之前key3没有按下
		{
			Flags.SwitchDisplay=0;		
			InRelayDat.Key2His |= KEY2_STA_LongPress;
			Flags.KEY2OnOff_Long = 1;
		}
	}
	
}

void CheckInContact_Key3(void)
{
	if(!Flags.KEY3OnEn)	return;	//100ms
	Flags.KEY3OnEn = 0;	
	//按键动作检测
	if(KEY3)
	{
		Flags.KEY2Lock=0;//key2上锁
		
		if(InRelayStaChk_KEY3[1] < 12)	//1.2s
		{
			InRelayStaChk_KEY3[1] ++;
			
			if(InRelayStaChk_KEY3[1] > 2)	//0.2s
			{
				InRelayDat.Key3 |= KEY3_STA_Press;
			}
		}else
		{
			InRelayDat.Key3 |= KEY3_STA_LongPress;
		}
	}else
	{
		Flags.KEY2Lock=1;//key2解锁
		
		Flags.KEY3OnOff = 0;
		Flags.KEY3OnOff_Long = 0;
		
		InRelayStaChk_KEY3[1] = 0;
		InRelayDat.Key3 &= ~KEY3_STA_Press;
		InRelayDat.Key3 &= ~KEY3_STA_LongPress;
		
		InRelayDat.Key3His &= ~KEY3_STA_Press;
		InRelayDat.Key3His &= ~KEY3_STA_LongPress;
	}
	//按键按下0.2s后
	if((InRelayDat.Key3& KEY3_STA_Press) ^ (InRelayDat.Key3His & KEY3_STA_Press))	//按键松开之前只执行一次
	{
			if(Flags.KEY2OnOff_Long)
			{
				Flags.SwitchDisplay=1;
				Flags.KEY2OnOff_Long=0;
				key2Long++;
			}
			else
			{
				if(!Flags.SwitchDisplay)
				{
					Flags.SwitchDisplay=1;
				}
				if(key2Long%2==1)//报错信息界面中切页
				{
					keyNum_Waring++;
					keyNum_main=0;
				}
				else if(key2Long%2==0)//主界面中切页
				{
					keyNum_main++;
					keyNum_Waring=0;
				}
			}
			printf("%d",keyNum_Waring);
			InRelayDat.Key3His|= KEY3_STA_Press;
			Flags.KEY3OnOff = 1;
	}
	//按键连续按下1.2S
	if((InRelayDat.Key3 & KEY3_STA_LongPress) ^ (InRelayDat.Key3His & KEY3_STA_LongPress))	//按键松开之前只执行一次
	{
		InRelayDat.Key3His |= KEY3_STA_LongPress;
		Flags.KEY3OnOff_Long = 1;
	}
}



