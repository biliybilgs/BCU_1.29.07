
#include "BattCalc.h"
#include "Global.h"
#include "DataSave.h"
#include "timer.h"
#include "main.h"
#include "Third.h"
#include "Alarm.h"
#include <math.h>
#include "rtc.h"

#ifdef CAL_SOC_TEST  //测试用
u8 g_i = 1;///static for test????
u8 g_j = 1;;////for test
u8 g_k = 1;;////for test
#endif

u16 g_ratio = 0;
u16 g_CalSoc = 0;
u32 m_ChargeCapacity = 0, m_DisChgeCapacity = 0;	//电量积分时间计算为WH(0.01WH)
u32 m_SohCapacity = 0;	//计算Soh时，初始能量值(0.01WH)
u8  m_SohStartSoc = 0;	//计算Soh时，初始soc
//u8  m_SohEndSoc = 0;	//计算Soh时，结束soc
u16 m_Chg100Cnt = 0;
u16 m_DisChg100Cnt = 0;
u16 m_Chg10Cnt1 = 0;
u16 m_Chg10Cnt2 = 0;
u32 m_CurrTime;
u32 m_AdSocDays; //

//不同温度、soc值、C倍率下，上电SOC计算   SOC-OCV(open circuit voltage)
const u16 PowerOnOCV[7][12][4] = 
{//0%	5%   10%	20%		30%		40%		50%		60%		70%		80%		90%		100%
{{2800,2800,2800,2800},{3190,3190,3190,3190},{3200,3200,3200,3200},{3238,3238,3238,3238},
 {3273,3273,3273,3273},{3280,3280,3280,3280},{3283,3283,3283,3283},{3294,3294,3294,3294},
 {3323,3323,3323,3323},{3324,3324,3324,3324},{3325,3325,3325,3325},{3329,3329,3329,3329}},//0 -20℃ 
{{2919},{2591},{2622},{2659},{2663},{2645},{2616},{2555},{2447},{2232},{2063},{1800}},//1 -10℃ 
{{3234},{3061},{3063},{3060},{3048},{3027},{2985},{2901},{2762},{2526},{2063},{2000}},//2 0℃ 
{{3270},{3150},{3143},{3134},{3122},{3105},{3082},{3043},{2963},{2775},{2063},{2000}},//3 10℃ 

{{2800,2800,2800,2800},{3190,3190,3190,3190},{3210,3210,3210,3210},{3248,3248,3248,3248},
 {3280,3280,3280,3280},{3290,3290,3290,3290},{3298,3298,3298,3298},{3308,3308,3308,3308},
 {3323,3323,3323,3323},{3325,3325,3325,3325},{3327,3327,3327,3327},{3333,3333,3333,3333}},//4 25℃

{{3315},{3272},{3265},{3252},{3242},{3235},{3224},{3205},{3175},{3133},{2063},{2664}},//5 45℃
{{3314},{3281},{3274},{3262},{3251},{3244},{3234},{3215},{3185},{3144},{2063},{2815}}//6 55℃
};

////陕煤50Ah电芯表
//不同温度、soc值、C倍率下，放电静态SOC计算   SOC-OCV(open circuit voltage)
const u16 DisStaticOCV[7][12][4] = 
{//0%	5%   10%	20%		30%		40%		50%		60%		70%		80%		90%		100%
{{2868,2868,2868,2868},{3171,3171,3171,3171},{3202,3202,3202,3202},{3242,3242,3242,3242},
 {3273,3273,3273,3273},{3278,3278,3278,3278},{3281,3281,3281,3281},{3287,3287,3287,3287},
 {3314,3314,3314,3314},{3321,3321,3321,3321},{3323,3323,3323,3323},{3323,3323,3323,3323}},//0 -20℃ （用的10度的表）

{{2868,2868,2868,2868},{3171,3171,3171,3171},{3202,3202,3202,3202},{3242,3242,3242,3242},
 {3273,3273,3273,3273},{3278,3278,3278,3278},{3281,3281,3281,3281},{3287,3287,3287,3287},
 {3314,3314,3314,3314},{3321,3321,3321,3321},{3323,3323,3323,3323},{3323,3323,3323,3323}},//1 -10℃（用的10度的表）

{{2868,2868,2868,2868},{3171,3171,3171,3171},{3202,3202,3202,3202},{3242,3242,3242,3242},
 {3273,3273,3273,3273},{3278,3278,3278,3278},{3281,3281,3281,3281},{3287,3287,3287,3287},
 {3314,3314,3314,3314},{3321,3321,3321,3321},{3323,3323,3323,3323},{3323,3323,3323,3323}},//2 0℃ （用的10度的表）
 
{{2868,2868,2868,2868},{3171,3171,3171,3171},{3202,3202,3202,3202},{3242,3242,3242,3242},
 {3273,3273,3273,3273},{3278,3278,3278,3278},{3281,3281,3281,3281},{3287,3287,3287,3287},
 {3314,3314,3314,3314},{3321,3321,3321,3321},{3323,3323,3323,3323},{3323,3323,3323,3323}},//3 10℃ 

{{2800,2800,2800,2800},{3131,3131,3131,3131},{3202,3202,3202,3202},{3240,3240,3240,3240},
 {3274,3274,3274,3274},{3286,3286,3286,3286},{3288,3288,3288,3288},{3293,3293,3293,3293},
 {3325,3325,3325,3325},{3327,3327,3327,3327},{3328,3328,3328,3328},{3328,3328,3328,3328}},//4 25℃

{{2800,2800,2800,2800},{3185,3185,3185,3185},{3204,3204,3204,3204},{3246,3246,3246,3246},
 {3278,3278,3278,3278},{3291,3291,3291,3291},{3292,3292,3292,3292},{3297,3297,3297,3297},
 {3328,3328,3328,3328},{3329,3329,3329,3329},{3330,3330,3330,3330},{3330,3330,3330,3330}},//5 35℃

{{2800,2800,2800,2800},{3098,3098,3098,3098},{3203,3203,3203,3203},{3237,3237,3237,3237},
 {3270,3270,3270,3270},{3293,3293,3293,3293},{3295,3295,3295,3295},{3299,3299,3299,3299},
 {3329,3329,3329,3329},{3330,3330,3330,3330},{3331,3331,3331,3331},{3331,3331,3331,3331}},//6 45℃
};

////海辰280Ah电芯表
//放电   静态  SOC计算   SOC-OCV(open circuit voltage)  [温度] [SOC] [充放电倍率]
const u16 DisStaticOCV280[7][12][4] = 
{//0%	5%   10%	20%		30%		40%		50%		60%		70%		80%		90%		100%
{{2800,2800,2800,2800},{3190,3190,3190,3190},{3200,3200,3200,3200},{3238,3238,3238,3238},
 {3273,3273,3273,3273},{3280,3280,3280,3280},{3283,3283,3283,3283},{3294,3294,3294,3294},
 {3323,3323,3323,3323},{3324,3324,3324,3324},{3325,3325,3325,3325},{3329,3329,3329,3329}},//0 -20℃ 
{{2919},{2591},{2622},{2659},{2663},{2645},{2616},{2555},{2447},{2232},{2063},{1800}},//1 -10℃ 
{{3234},{3061},{3063},{3060},{3048},{3027},{2985},{2901},{2762},{2526},{2063},{2000}},//2 0℃ 
{{3270},{3150},{3143},{3134},{3122},{3105},{3082},{3043},{2963},{2775},{2063},{2000}},//3 10℃ 

 {{2800,2800,2800,2800},{3131,3131,3131,3131},{3205,3205,3205,3205},{3247,3247,3247,3247},
 {3282,3282,3282,3282},{3290,3290,3290,3290},{3293,3293,3293,3293},{3308,3308,3308,3308},
 {3310,3310,3310,3310},{3320,3320,3320,3320},{3325,3325,3325,3325},{3333,3333,3333,3333}},//4 25℃
 
{{3315},{3272},{3265},{3252},{3242},{3235},{3224},{3205},{3175},{3133},{2063},{2664}},//5 45℃
{{3314},{3281},{3274},{3262},{3251},{3244},{3234},{3215},{3185},{3144},{2063},{2815}}//6 55℃
};

u16 fnFindTempIndex(void);
float fnGetCurrLevel(void);
double round(double x);
/////////////////////////////////////
float glBattChgQuantitySum, glBattDiscQuantitySum;
static const u16 ChgAvgVoltLimit = 3480;
static const u16 DischgAvgVoltLimit = 2920;
static const u16 ChgCellVoltLimit = 3560;
static const u16 DischgCellVoltLimit = 2820;
float ChgCurrBuffer[WINDOW_SIZE] = {0};
float DischgCurrBuffer[WINDOW_SIZE] = {0};
u16 ChgIndex = 0, DischgIndex = 0;
float g_BatCapBaseOnTemp = 0;
u8 s_PcsConsumption = 0;


void InitBattCalc(void)
{
	glBattChgQuantitySum = 0;
	glBattDiscQuantitySum = 0;
}

//静置状态下计算soc。
//条件：上电后通讯正常
//按当前的SOC校正表值, 判断平均电压在那个范围(10%间隔)，然后估算soc值。
void fnAloneCalSOC(void)
{
	u16 i, j, k;
	u16 u16Tmp1, u16Tmp2;
	float fTmp;
	u8  u8Soc;
	
	if((g_Para.basic.BAT_AH == 280)||(g_Para.basic.BAT_AH == 314))
	{
		i = 4;//温度
		j = 0;//0%
		k = 0;//
		
		if(g_Data.Sys.CellAvgVolt < DisStaticOCV280[i][0][k])
		{
			u8Soc = 1;
		}else if(g_Data.Sys.CellAvgVolt < DisStaticOCV280[i][4][k]){
			for(j=1; j<5; j++)
			{
				if(g_Data.Sys.CellAvgVolt < DisStaticOCV280[i][j][k])
				{
					u16Tmp1 = (DisStaticOCV280[i][j][k] - DisStaticOCV280[i][j-1][k]);
					u16Tmp2 = (g_Data.Sys.CellAvgVolt - DisStaticOCV280[i][j-1][k]);//(j-1)*10 ---- j*10
					fTmp = (float)u16Tmp2/u16Tmp1;
					if(j<=2) {
						u16Tmp1 = fTmp * 5 + 0.5;
						u8Soc = (j-1)*5 + u16Tmp1;//1: 0-5%; 2:5-10%
					} else {
						u16Tmp1 = fTmp * 10 + 0.5;
						u8Soc = (j-2)*10 + u16Tmp1;
					}
					break;
				}
			}
		}else{
			u8Soc = g_Data.Sys.SocPos;		
		}
	}else{
		i = fnFindTempIndex();//温度
		j = 0;//0%
		k = 0;//
		if(g_Data.Sys.CellAvgVolt < DisStaticOCV[i][0][k])
		{
			u8Soc = 1;
		}else if(g_Data.Sys.CellAvgVolt < DisStaticOCV[i][4][k]){
			for(j=1; j<5; j++)
			{
				if(g_Data.Sys.CellAvgVolt < DisStaticOCV[i][j][k])
				{
					u16Tmp1 = (DisStaticOCV[i][j][k] - DisStaticOCV[i][j-1][k]);
					u16Tmp2 = (g_Data.Sys.CellAvgVolt - DisStaticOCV[i][j-1][k]);//(j-1)*10 ---- j*10
					fTmp = (float)u16Tmp2/u16Tmp1;
					if(j<=2) {
						u16Tmp1 = fTmp * 5 + 0.5;
						u8Soc = (j-1)*5 + u16Tmp1;//1: 0-5%; 2:5-10%
					} else {
						u16Tmp1 = fTmp * 10 + 0.5;
						u8Soc = (j-2)*10 + u16Tmp1;
					}
					break;
				}
			}			
		}else{
			u8Soc = g_Data.Sys.SocPos;		
		}
	}
	if(u8Soc < g_Data.Sys.SocPos)	
	{
		g_Data.Sys.SocPos = u8Soc;	
	}
}

float BatChgCurrFilter(float *buffer, u16 *index, float newValue)
{
	u16 i;
    float sum = 0;
	
    buffer[(*index)++] = newValue;
    *index %= WINDOW_SIZE;
  
    for(i = 0; i < WINDOW_SIZE; i++)
    {
        sum += buffer[i];
    }
    
    return sum / WINDOW_SIZE;
}

//计算不同温度下的电池容量
float GetCapacityBaseOnTemp(void)
{
	float CapTmp = 0;
	if(g_Data.Sys.EnvTempAvg >= 200)
	{
		CapTmp = g_Para.basic.BAT_AH;
	}else if(g_Data.Sys.EnvTempAvg >= 100)//10℃
	{
		if(g_Para.basic.BAT_AH == 280)
		{
			CapTmp = 279;
		}else if(g_Para.basic.BAT_AH == 314){
			CapTmp = 313;
		}else{
			CapTmp = g_Para.basic.BAT_AH * 0.99;
		}
	}else if(g_Data.Sys.EnvTempAvg >= -200){ //10℃~ -20℃
		if((g_Para.basic.BAT_AH == 280)||(g_Para.basic.BAT_AH == 314))
		{
			CapTmp = g_Para.basic.BAT_AH - (7.0 * (100 - g_Data.Sys.EnvTempAvg)/100);
		}else{
			CapTmp = g_Para.basic.BAT_AH * (0.994 - (0.056 * (100 - g_Data.Sys.EnvTempAvg)/100));
		}
	}else{
		if(g_Para.basic.BAT_AH == 280)
		{
			CapTmp = 259;
		}else if(g_Para.basic.BAT_AH == 314){
			CapTmp = 290;
		}else{
			CapTmp = g_Para.basic.BAT_AH * 0.82;
		}
	}
	return CapTmp;
}
#if 0 
void fnSocCalc(void)
{
	static u32 byK=0;
	float BattQuantityOnce = 0; //单次充放电增量
//	s16 CurrMax;
	u32 u32Tmp;
	u32 u32Tmp2;
	static float ChgCurrRate = 0, DischgCurrRate = 0;  //
	static u16 s_ChgAdSocCnt = 0, s_ChgAdSocCntMax = 0;
	static u16 s_DischgAdSocCnt = 0, s_DischgAdSocCntMax = 0;
	static u8 s_ChgAdSocFlg = 0, s_DischgAdSocFlg = 0;
	static s16 s_ChgCurrTH = 0, s_DischgCurrTH = 0;	// 充， 放电电流的阈值
	static float ChgCurrAddCnt = 0; //充电电流累加器
	static float DischgCurrAddCnt = 0;//放电电流累加器
	float CurrMax;
	static u32 AloneTimeCnt = 0;
	static u32 CellUVTimeCnt = 0;
	static u32 s_u32SocTime = 0;
	static u8 s_LastNeedAdSocFlg = 0;
	static u8 s_CalibratedRecordChg = 0;
	static u8 s_CalibratedRecordDis = 0;
	static u8 s_CalibratedTo95Flg = 0; // soc=95%校准
	//双边
	if(g_Para.basic.CenterLine)
	{
		byK = 288000;
	}else{//单边
		byK = 144000;
	}	
	
	s_ChgCurrTH = ((g_Para.basic.CanHallEn == 1) ? (-2):(-20));
	s_DischgCurrTH = ((g_Para.basic.CanHallEn == 1) ? (2):(20));
	
	if(g_Data.Flags.SocCalcEn)	  //25ms
	{
		g_Data.Flags.SocCalcEn = 0;
		g_BatCapBaseOnTemp = GetCapacityBaseOnTemp();  //计算不同温度下的电芯容量
		
		if(g_Data.Sys.DisAndChgCurrPos < s_ChgCurrTH) //充电校准
		{
			s_CalibratedRecordDis = 0; //清除放电校准记录标志
			//双边
			if(g_Para.basic.CenterLine)
			{
				BattQuantityOnce = g_Data.Sys.f_ChgCurrPos + g_Data.Sys.f_ChgCurrNeg; 
				CurrMax = Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg);
			}else
			{//单边
				BattQuantityOnce = g_Data.Sys.f_ChgCurrPos;
				CurrMax = g_Data.Sys.ChgCurrPos; //获取最大的电流值
			} 
			
			//电流平均值滤波，用来计算倍率后校准soc

			ChgCurrAddCnt++;
			if(ChgCurrAddCnt >= 20) //500ms
			{
				ChgCurrAddCnt = 0;
				 // 对500ms内的20次电流采样（25ms×20）进行滤波
				ChgCurrRate = BatChgCurrFilter((float *)&ChgCurrBuffer, (u16 *)&ChgIndex, CurrMax)/g_Para.basic.BAT_AH;
			}
			//soc校准 充电校准
			if(((g_Data.Sys.CellAvgVolt > ChgAvgVoltLimit)||(g_Data.Sys.CellMax >= ChgCellVoltLimit))
				&&(g_Data.Sys.SocPos < 99)&&(!g_Data.Sys.PackCommErrAlm))
			{	
				if(s_ChgAdSocFlg == 0) //
				{
					s_ChgAdSocFlg = 1;
					/*
						根据当前SOC值，计算距离100%还有多少容量，
					然后将总校准时间AD_SOC_TIM均匀分配到剩余容量上，
					得到每增加1% SOC需要等待的时间（以25ms为单位的计数值）。
					*/
					s_ChgAdSocCntMax = AD_SOC_TIM/(100 - g_Data.Sys.SocPos);
					
					s_ChgAdSocCnt = 0;
				}				
			}else{
				BattQuantityOnce = BattQuantityOnce;
				s_ChgAdSocFlg = 0;
			}
			
			if(s_ChgAdSocFlg == 1)
			{
				g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
				if(s_CalibratedRecordChg == 0)				
				{
					s_CalibratedRecordChg = 1;
					fnWarnRecStore(SOC_CALIBRATED, 0);
				}
				s_ChgAdSocCnt ++;
				if(s_ChgAdSocCnt >= s_ChgAdSocCntMax)
				{
					s_ChgAdSocCnt = 0;
					if(ChgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos < 98)
						{
							g_Data.Sys.SocPos++;
						}				
					}else
					{
						if (g_Data.Sys.SocPos < 99)
						{
							g_Data.Sys.SocPos++;
						}				
					}
				}
			}else{// 显示soc等待触发校准
				SET_LIMIT_TO(BattQuantityOnce, 60000, 10);
				glBattChgQuantitySum += BattQuantityOnce;
				if (glBattChgQuantitySum >= (g_BatCapBaseOnTemp * byK))
				{
					//累计了1%的容量
					glBattChgQuantitySum = glBattChgQuantitySum - (g_BatCapBaseOnTemp * byK);
					if(ChgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos < 98)
						{
							g_Data.Sys.SocPos++;
						}				
					}else
					{
						if (g_Data.Sys.SocPos < 99)
						{
							g_Data.Sys.SocPos++;
						}				
					}				
				}
			}
			
			if(g_Data.Sys.SocPos >= 99)
			{
				if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg)
				{
					g_Data.Sys.SocPos = 100;
					g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
					if(s_CalibratedRecordChg == 0)				
					{
						s_CalibratedRecordChg = 1;
						fnWarnRecStore(SOC_CALIBRATED, 0);
					}

				}
			}
			AloneTimeCnt = 0;
			CellUVTimeCnt = 0;
		}else if(g_Data.Sys.DisAndChgCurrPos > s_DischgCurrTH) // 放电判断校准
		{
			s_CalibratedRecordChg = 0;
			//双边
			if(g_Para.basic.CenterLine)
			{
				BattQuantityOnce = g_Data.Sys.f_DisChgCurrPos + g_Data.Sys.f_DisChgCurrNeg;
				CurrMax = Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg);	
					
			}else
			{//单边
				BattQuantityOnce = g_Data.Sys.f_DisChgCurrPos;
				CurrMax = g_Data.Sys.DisChgCurrPos;
			}
			
			//电流平均值滤波，用来计算倍率后校准soc
			DischgCurrAddCnt++;
			if(DischgCurrAddCnt >= 20) //500ms
			{
				DischgCurrAddCnt = 0;
				DischgCurrRate = BatChgCurrFilter((float *)&DischgCurrBuffer, (u16 *)&DischgIndex, CurrMax)/g_Para.basic.BAT_AH;
			}
			
			if(((g_Data.Sys.CellAvgVolt < DischgAvgVoltLimit)||(g_Data.Sys.CellMin <= DischgCellVoltLimit))
				&&(g_Data.Sys.SocPos > 1)&&(!g_Data.Sys.PackCommErrAlm))
			{
				if(s_DischgAdSocFlg == 0)
				{
					s_DischgAdSocFlg = 1;
					s_DischgAdSocCntMax = AD_SOC_TIM/(g_Data.Sys.SocPos - 1);
					s_DischgAdSocCnt = 0;
				}
			}else{
				BattQuantityOnce = BattQuantityOnce;
				s_DischgAdSocFlg = 0;
			}
			
			if(s_DischgAdSocFlg == 1)
			{
				g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
				if(s_CalibratedRecordDis == 0)				
				{
					s_CalibratedRecordDis = 1;
					fnWarnRecStore(SOC_CALIBRATED, 0);
				}
				s_DischgAdSocCnt++;
				if(s_DischgAdSocCnt >= s_DischgAdSocCntMax)
				{
					s_DischgAdSocCnt = 0;					
					if(DischgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos > 4)
						{
							g_Data.Sys.SocPos--;
						}				
					}else if(DischgCurrRate >= 1.5) //0.15C
					{
						if (g_Data.Sys.SocPos > 3)
						{
							g_Data.Sys.SocPos--;
						}				
					}else
					{ 
						if (g_Data.Sys.SocPos > 1)
						{
							g_Data.Sys.SocPos--;
						}				
					}					
				}
			}else{
				SET_LIMIT_TO(BattQuantityOnce,120000,10);
				glBattDiscQuantitySum += BattQuantityOnce;		
				if (glBattDiscQuantitySum >= (g_BatCapBaseOnTemp * byK))
				{
					//累计了1%的容量
					glBattDiscQuantitySum = glBattDiscQuantitySum - (g_BatCapBaseOnTemp * byK);
				 
					if(DischgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos > 4)
						{
							g_Data.Sys.SocPos--;
						}				
					}else if(DischgCurrRate >= 1.5) //0.15C
					{
						if (g_Data.Sys.SocPos > 3)
						{
							g_Data.Sys.SocPos--;
						}				
					}else
					{ 
						if (g_Data.Sys.SocPos > 1)
						{
							g_Data.Sys.SocPos--;
						}				
					}																			
				}
			}

			AloneTimeCnt = 0;
			CellUVTimeCnt = 0;
		}else
		{
			s_CalibratedRecordChg = 0;
			s_CalibratedRecordDis = 0;
			if(((g_Data.Flags.PcsConcumeP_Auto)||(g_Para.basic.PcsConsumeP_Manual))
				&&(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))
			{
				s_PcsConsumption = 52; //pcs功耗52W
			}else{
				s_PcsConsumption = 0;
			}
			if(g_Para.basic.CenterLine)
			{
				if((g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg) > CORE_VOLT_MIN)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState == 1)//风机开启状态下加上风机损耗
					{
						glBattDiscQuantitySum += (((float)(30 + 11*g_Para.basic.packNum)*1000)/(g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg)) * 2; //损耗：高压箱30W，BMU板2W；
					}else{
						glBattDiscQuantitySum += (((float)(30 + 2*g_Para.basic.packNum)*1000)/(g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg)) * 2; //损耗：高压箱30W，BMU板2W；
					}
				}
			}else{
				if(g_Data.Sys.CoreVoltPos > CORE_VOLT_MIN)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState == 1)//风机开启状态下加上风机损耗
					{
						if((g_Para.basic.OUT1 == 5)&&(g_Para.basic.OUT2 == 5)) //GRES系统风机
						{
							glBattDiscQuantitySum += (((float)(150 + s_PcsConsumption + 2*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：系统风机两个120W + 高压箱30W + pcs功耗 + BMU板2W每个 × 电池包个数；
						}else{
							glBattDiscQuantitySum += (((float)(30 + s_PcsConsumption + 11*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：高压箱30W + pcs功耗 + (BMU板2W + 电池包上两个风机9W) × 电池包个数；
						}
					}else{
						glBattDiscQuantitySum += (((float)(30 + s_PcsConsumption + 2*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：高压箱30W + pcs功耗 + BMU板2W每个 × 电池包个数；
					}
				}
			}
			
			if (glBattDiscQuantitySum >= ((float)g_Para.basic.BAT_AH * byK))
			{					
				//累计了1%的容量
				glBattDiscQuantitySum = glBattDiscQuantitySum - ((float)g_Para.basic.BAT_AH * byK);
				if(g_Data.Sys.SocPos > 1)
				{
					g_Data.Sys.SocPos--;
				}
			}

			//每静置两小时按开路电压校准一次SOC
			if(!g_Data.Sys.PackCommErrAlm)
			{
				if(g_Data.Sys.CellAvgVolt < 2800){
					CellUVTimeCnt++;
					if(CellUVTimeCnt >= ALONE_TIME_1MIN)
					{
						CellUVTimeCnt = 0;
						g_Data.Sys.SocPos = 1;
						g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
						fnWarnRecStore(SOC_CALIBRATED, 0);
					}				
				}else{
					AloneTimeCnt++;
					if(AloneTimeCnt >= ALONE_TIME_2H)
					{
						AloneTimeCnt = 0;
						fnAloneCalSOC();
						g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
						fnWarnRecStore(SOC_CALIBRATED, 0);
					}
				}
			}			
		}
		
		//  soc /100 * BAT_AH / I[0.1A] = soc /10 * BAT_AH / I [h] = soc* 6 * BAT_AH / I [min]
		if(g_Para.basic.WORK_MODE == 1) //并机模式时
		{
			u32Tmp  = (u32)g_ParallelData.SysSocAvg * (u32)g_Para.basic.BAT_AH * 6 * fnParallelCanDisBatNum();
		}else {
			u32Tmp  = (u32)g_Data.Sys.SocPos * (u32)g_Para.basic.BAT_AH * 6;
		}
		u32Tmp2 = (u32)g_ParallelData.DisLimitCurrPos;//g_Data.Sys.DisLimitCurrPos;
		if(u32Tmp2 != 0)
		{
			g_Data.Sys.EstimateDisTime = u32Tmp / u32Tmp2;
		}else
		{
			g_Data.Sys.EstimateDisTime = 0;			
		}
	}
	
	if(Timer_GetMsDif(s_u32SocTime, Timer_GetMs()) > 10000) //10s
	{
		s_u32SocTime = Timer_GetMs();
		m_CurrTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
		if(m_CurrTime > g_Data.Sys.AdSocTime)
		{
			m_AdSocDays = (m_CurrTime - g_Data.Sys.AdSocTime)/86400;
		}else
		{
			m_AdSocDays = 0;
		}
							
		if((m_AdSocDays >= 7)||(g_Data.Flags.SocValid == 0)) //超过7天未做满充或满放
		{
			g_Data.Flags.NeedAdSocFlg = 1; //需要做满充或满放校准soc标志置位 
		}else
		{
			g_Data.Flags.NeedAdSocFlg = 0;
		}
		
		if(s_LastNeedAdSocFlg != g_Data.Flags.NeedAdSocFlg)
		{
//			if((s_LastNeedAdSocFlg == 1)&&(g_Data.Flags.NeedAdSocFlg == 0))
//			{
//				fnWarnRecStore(SOC_CALIBRATED, 0);
//			}
			
			if((s_LastNeedAdSocFlg == 0)&&(g_Data.Flags.NeedAdSocFlg == 1))
			{
				fnWarnRecStore(SOC_NEED_CALIBRATION, 0);
			}
			s_LastNeedAdSocFlg = g_Data.Flags.NeedAdSocFlg;
			g_Data.Flags.EnergyDataChg = 1;  //存储
		}
	}
}
#endif 


#if 1

void fnSocCalc(void)
{
	static u32 byK=0;
	float BattQuantityOnce = 0; //单次充放电增量
//	s16 CurrMax;
	u32 u32Tmp;
	u32 u32Tmp2;
	static float ChgCurrRate = 0, DischgCurrRate = 0;  //
	static u16 s_ChgAdSocCnt = 0, s_ChgAdSocCntMax = 0;
	static u16 s_DischgAdSocCnt = 0, s_DischgAdSocCntMax = 0;
	static u8 s_ChgAdSocFlg = 0, s_DischgAdSocFlg = 0;
	static s16 s_ChgCurrTH = 0, s_DischgCurrTH = 0;	// 充， 放电电流的阈值
	static float ChgCurrAddCnt = 0; //充电电流累加器
	static float DischgCurrAddCnt = 0;//放电电流累加器
	float CurrMax;
	static u32 AloneTimeCnt = 0;
	static u32 CellUVTimeCnt = 0;
	static u32 s_u32SocTime = 0;
	static u8 s_LastNeedAdSocFlg = 0;
	static u8 s_CalibratedRecordChg = 0;
	static u8 s_CalibratedRecordDis = 0;
	static u8 s_CalibratedTo99Flg = 0; // soc=99%校准
	//双边
	if(g_Para.basic.CenterLine)
	{
		byK = 288000;
	}else{//单边
		byK = 144000;
	}	
	
	s_ChgCurrTH = ((g_Para.basic.CanHallEn == 1) ? (-2):(-20));
	s_DischgCurrTH = ((g_Para.basic.CanHallEn == 1) ? (2):(20));
	
	if(g_Data.Flags.SocCalcEn)	  //25ms
	{
		g_Data.Flags.SocCalcEn = 0;
		g_BatCapBaseOnTemp = GetCapacityBaseOnTemp();  //计算不同温度下的电芯容量
		
		if(g_Data.Sys.DisAndChgCurrPos < s_ChgCurrTH) // 
		{
			s_CalibratedRecordDis = 0; //清除放电校准记录标志
			//双边
			if(g_Para.basic.CenterLine)
			{
				BattQuantityOnce = g_Data.Sys.f_ChgCurrPos + g_Data.Sys.f_ChgCurrNeg; 
				CurrMax = Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg);
			}else
			{//单边
				BattQuantityOnce = g_Data.Sys.f_ChgCurrPos;
				CurrMax = g_Data.Sys.ChgCurrPos; //获取最大的电流值
			} 
			
			//电流平均值滤波，用来计算倍率后校准soc

			ChgCurrAddCnt++;
			if(ChgCurrAddCnt >= 20) //500ms
			{
				ChgCurrAddCnt = 0;
				 // 对500ms内的20次电流采样（25ms×20）进行滤波
				ChgCurrRate = BatChgCurrFilter((float *)&ChgCurrBuffer, (u16 *)&ChgIndex, CurrMax)/g_Para.basic.BAT_AH;
			}
			//soc校准 充电校准
			if(((g_Data.Sys.CellAvgVolt > ChgAvgVoltLimit)||(g_Data.Sys.CellMax >= ChgCellVoltLimit))   // 3480   3560 
				&&(g_Data.Sys.SocPos < 99)&&(!g_Data.Sys.PackCommErrAlm))
			{	
				
				if(s_ChgAdSocFlg == 0) //
				{
					s_ChgAdSocFlg = 1;
					/*
						根据当前SOC值，计算距离100%还有多少容量，
					然后将总校准时间AD_SOC_TIM均匀分配到剩余容量上，
					得到每增加1% SOC需要等待的时间（以25ms为单位的计数值）。
					*/
					s_ChgAdSocCntMax = AD_SOC_TIM/(100 - g_Data.Sys.SocPos);
					//s_CalibratedTo99Flg = 1;
					s_ChgAdSocCnt = 0;
				}				
			}else if((g_Data.Sys.CellMax >= 3440) &&  // 95%校准    3400 3440   降额 3500 
			   (g_Data.Sys.SocPos < 95) && (!g_Data.Sys.PackCommErrAlm)){
				if(s_ChgAdSocFlg == 0) //
				{
					s_ChgAdSocFlg = 1;
					/*
					根据当前SOC值，计算距离100%还有多少容量，
					然后将总校准时间AD_SOC_TIM均匀分配到剩余容量上，
					得到每增加1% SOC需要等待的时间（以25ms为单位的计数值）。
					*/
					//s_CalibratedTo99Flg = 1;
					s_ChgAdSocCntMax =  0; // AD_SOC_TIM/(95 - g_Data.Sys.SocPos);
					s_ChgAdSocCnt = 0;
					
				}			

			}else{// 不校准默认电流积分分支
				BattQuantityOnce = BattQuantityOnce;
				s_ChgAdSocFlg = 0;
				if(g_Data.Sys.SocPos >= 95){
					s_CalibratedTo99Flg = 1; 
				}else{
					s_CalibratedTo99Flg = 0; 
				}
				
			}
			
			if(s_ChgAdSocFlg == 1)  //充电校准分支
			{
				g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
				if(s_CalibratedRecordChg == 0)				
				{
					s_CalibratedRecordChg = 1;
					fnWarnRecStore(SOC_CALIBRATED, 0);
				}
				s_ChgAdSocCnt ++;
				if(s_ChgAdSocCnt >= s_ChgAdSocCntMax)
				{
					s_ChgAdSocCnt = 0;

						if(ChgCurrRate >= 5)//0.5C
						{
							if (g_Data.Sys.SocPos < 98)
							{
								g_Data.Sys.SocPos++;
							}				
						}else
						{
							if (g_Data.Sys.SocPos < 99)
							{
								g_Data.Sys.SocPos++;
							}				
						}
				}
			}else{  //积分分支
				SET_LIMIT_TO(BattQuantityOnce, 60000, 10);
				glBattChgQuantitySum += BattQuantityOnce;
				if (glBattChgQuantitySum >= (g_BatCapBaseOnTemp * byK))
				{
					//累计了1%的容量
					glBattChgQuantitySum = glBattChgQuantitySum - (g_BatCapBaseOnTemp * byK);

		
					if(s_CalibratedTo99Flg  == 1 ){
						s_CalibratedTo99Flg = 0; 
						if(ChgCurrRate >= 5)//0.5C
						{
							if (g_Data.Sys.SocPos < 98)
							{
								g_Data.Sys.SocPos++;
							}				
						}else
						{
							if (g_Data.Sys.SocPos < 99)
							{
								g_Data.Sys.SocPos++;
							}				
						}
					}else{
							if (g_Data.Sys.SocPos < 94)
							{
								g_Data.Sys.SocPos++;
							}	
					}
					
				}
			}
			
			if(g_Data.Sys.SocPos >= 99)
			{
				if(g_Data.Sys.BattAlarmSta.VoltSta.Bit.Bat_OV_F_Chg || g_Data.Sys.BattAlarmSta.VoltSta.Bit.Cell_OV_F_Chg)
				{
					g_Data.Sys.SocPos = 100;
					g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
					if(s_CalibratedRecordChg == 0)				
					{
						s_CalibratedRecordChg = 1;
						fnWarnRecStore(SOC_CALIBRATED, 0);
					}

				}
			}
			AloneTimeCnt = 0;
			CellUVTimeCnt = 0;
		}else if(g_Data.Sys.DisAndChgCurrPos > s_DischgCurrTH) //放电分支
		{
			s_CalibratedRecordChg = 0;
			//双边
			if(g_Para.basic.CenterLine)
			{
				BattQuantityOnce = g_Data.Sys.f_DisChgCurrPos + g_Data.Sys.f_DisChgCurrNeg;
				CurrMax = Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg);	
					
			}else
			{//单边
				BattQuantityOnce = g_Data.Sys.f_DisChgCurrPos;
				CurrMax = g_Data.Sys.DisChgCurrPos;
			}
			
			//电流平均值滤波，用来计算倍率后校准soc
			DischgCurrAddCnt++;
			if(DischgCurrAddCnt >= 20) //500ms
			{
				DischgCurrAddCnt = 0;
				DischgCurrRate = BatChgCurrFilter((float *)&DischgCurrBuffer, (u16 *)&DischgIndex, CurrMax)/g_Para.basic.BAT_AH;
			}
			
			if(((g_Data.Sys.CellAvgVolt < DischgAvgVoltLimit)||(g_Data.Sys.CellMin <= DischgCellVoltLimit))
				&&(g_Data.Sys.SocPos > 1)&&(!g_Data.Sys.PackCommErrAlm))
			{
				if(s_DischgAdSocFlg == 0)
				{
					s_DischgAdSocFlg = 1;
					s_DischgAdSocCntMax = AD_SOC_TIM/(g_Data.Sys.SocPos - 1);
					s_DischgAdSocCnt = 0;
				}
			}else{
				BattQuantityOnce = BattQuantityOnce;
				s_DischgAdSocFlg = 0;
			}
			
			if(s_DischgAdSocFlg == 1)
			{
				g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
				if(s_CalibratedRecordDis == 0)				
				{
					s_CalibratedRecordDis = 1;
					fnWarnRecStore(SOC_CALIBRATED, 0);
				}
				s_DischgAdSocCnt++;
				if(s_DischgAdSocCnt >= s_DischgAdSocCntMax)
				{
					s_DischgAdSocCnt = 0;					
					if(DischgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos > 4)
						{
							g_Data.Sys.SocPos--;
						}				
					}else if(DischgCurrRate >= 1.5) //0.15C
					{
						if (g_Data.Sys.SocPos > 3)
						{
							g_Data.Sys.SocPos--;
						}				
					}else
					{ 
						if (g_Data.Sys.SocPos > 1)
						{
							g_Data.Sys.SocPos--;
						}				
					}					
				}
			}else{
				SET_LIMIT_TO(BattQuantityOnce,120000,10);
				glBattDiscQuantitySum += BattQuantityOnce;		
				if (glBattDiscQuantitySum >= (g_BatCapBaseOnTemp * byK))
				{
					//累计了1%的容量
					glBattDiscQuantitySum = glBattDiscQuantitySum - (g_BatCapBaseOnTemp * byK);
				 
					if(DischgCurrRate >= 5)//0.5C
					{
						if (g_Data.Sys.SocPos > 4)
						{
							g_Data.Sys.SocPos--;
						}				
					}else if(DischgCurrRate >= 1.5) //0.15C
					{
						if (g_Data.Sys.SocPos > 3)
						{
							g_Data.Sys.SocPos--;
						}				
					}else
					{ 
						if (g_Data.Sys.SocPos > 1)
						{
							g_Data.Sys.SocPos--;
						}				
					}																			
				}
			}

			AloneTimeCnt = 0;
			CellUVTimeCnt = 0;
		}else
		{
			s_CalibratedRecordChg = 0;
			s_CalibratedRecordDis = 0;
			if(((g_Data.Flags.PcsConcumeP_Auto)||(g_Para.basic.PcsConsumeP_Manual))
				&&(g_Data.Sys.RelaySta & BMS_BREAKER_SWITCH))
			{
				s_PcsConsumption = 52; //pcs功耗52W
			}else{
				s_PcsConsumption = 0;
			}
			if(g_Para.basic.CenterLine)
			{
				if((g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg) > CORE_VOLT_MIN)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState == 1)//风机开启状态下加上风机损耗
					{
						glBattDiscQuantitySum += (((float)(30 + 11*g_Para.basic.packNum)*1000)/(g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg)) * 2; //损耗：高压箱30W，BMU板2W；
					}else{
						glBattDiscQuantitySum += (((float)(30 + 2*g_Para.basic.packNum)*1000)/(g_Data.Sys.CoreVoltPos + g_Data.Sys.CoreVoltNeg)) * 2; //损耗：高压箱30W，BMU板2W；
					}
				}
			}else{
				if(g_Data.Sys.CoreVoltPos > CORE_VOLT_MIN)
				{
					if(g_Data.Sys.BattAlarmSta.OtherSta.Bit.SysFanState == 1)//风机开启状态下加上风机损耗
					{
						if((g_Para.basic.OUT1 == 5)&&(g_Para.basic.OUT2 == 5)) //GRES系统风机
						{
							glBattDiscQuantitySum += (((float)(150 + s_PcsConsumption + 2*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：系统风机两个120W + 高压箱30W + pcs功耗 + BMU板2W每个 × 电池包个数；
						}else{
							glBattDiscQuantitySum += (((float)(30 + s_PcsConsumption + 11*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：高压箱30W + pcs功耗 + (BMU板2W + 电池包上两个风机9W) × 电池包个数；
						}
					}else{
						glBattDiscQuantitySum += (((float)(30 + s_PcsConsumption + 2*g_Para.basic.packNum)*1000)/g_Data.Sys.CoreVoltPos);//损耗：高压箱30W + pcs功耗 + BMU板2W每个 × 电池包个数；
					}
				}
			}
			
			if (glBattDiscQuantitySum >= ((float)g_Para.basic.BAT_AH * byK))
			{					
				//累计了1%的容量
				glBattDiscQuantitySum = glBattDiscQuantitySum - ((float)g_Para.basic.BAT_AH * byK);
				if(g_Data.Sys.SocPos > 1)
				{
					g_Data.Sys.SocPos--;
				}
			}

			//每静置两小时按开路电压校准一次SOC
			if(!g_Data.Sys.PackCommErrAlm)
			{
				if(g_Data.Sys.CellAvgVolt < 2800){
					CellUVTimeCnt++;
					if(CellUVTimeCnt >= ALONE_TIME_1MIN)
					{
						CellUVTimeCnt = 0;
						g_Data.Sys.SocPos = 1;
						g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
						fnWarnRecStore(SOC_CALIBRATED, 1);  //lsy20261114
					}				
				}else{
					AloneTimeCnt++;
					if(AloneTimeCnt >= ALONE_TIME_2H)
					{
						AloneTimeCnt = 0;
						fnAloneCalSOC();
						g_Data.Sys.AdSocTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL); //校准时间重置
						fnWarnRecStore(SOC_CALIBRATED, 0);
					}
				}
			}			
		}
		
		//  soc /100 * BAT_AH / I[0.1A] = soc /10 * BAT_AH / I [h] = soc* 6 * BAT_AH / I [min]
		if(g_Para.basic.WORK_MODE == 1) //并机模式时
		{
			u32Tmp  = (u32)g_ParallelData.SysSocAvg * (u32)g_Para.basic.BAT_AH * 6 * fnParallelCanDisBatNum();
		}else {
			u32Tmp  = (u32)g_Data.Sys.SocPos * (u32)g_Para.basic.BAT_AH * 6;
		}
		u32Tmp2 = (u32)g_ParallelData.DisLimitCurrPos;//g_Data.Sys.DisLimitCurrPos;
		if(u32Tmp2 != 0)
		{
			g_Data.Sys.EstimateDisTime = u32Tmp / u32Tmp2;
		}else
		{
			g_Data.Sys.EstimateDisTime = 0;			
		}
	}
	
	if(Timer_GetMsDif(s_u32SocTime, Timer_GetMs()) > 10000) //10s
	{
		s_u32SocTime = Timer_GetMs();
		m_CurrTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
		if(m_CurrTime > g_Data.Sys.AdSocTime)
		{
			m_AdSocDays = (m_CurrTime - g_Data.Sys.AdSocTime)/86400;
		}else
		{
			m_AdSocDays = 0;
		}
							
		if((m_AdSocDays >= 7)||(g_Data.Flags.SocValid == 0)) //超过7天未做满充或满放
		{
			g_Data.Flags.NeedAdSocFlg = 1; //需要做满充或满放校准soc标志置位 
		}else
		{
			g_Data.Flags.NeedAdSocFlg = 0;
		}
		
		if(s_LastNeedAdSocFlg != g_Data.Flags.NeedAdSocFlg)
		{
//			if((s_LastNeedAdSocFlg == 1)&&(g_Data.Flags.NeedAdSocFlg == 0))
//			{
//				fnWarnRecStore(SOC_CALIBRATED, 0);
//			}
			
			if((s_LastNeedAdSocFlg == 0)&&(g_Data.Flags.NeedAdSocFlg == 1))
			{
				fnWarnRecStore(SOC_NEED_CALIBRATION, 0);
			}
			s_LastNeedAdSocFlg = g_Data.Flags.NeedAdSocFlg;
			g_Data.Flags.EnergyDataChg = 1;  //存储
		}
	}
}


#endif 










void fnPowerCalc(void)
{
	struct tm tim;
	static uint32_t CalcPowerTim = 0;	//时间基准1s
	
	uint32_t BattPowerOnce=0;	//表示充放电功率(电压*电流--0.01W)
	static uint32_t BattChgPowerSum = 0, BattDisPowerSum = 0;	//电量累加(0.01W)
	
	uint32_t ChargeCapacityKw = 0, DisChgeCapacityKw = 0;	//0.1KW

	float StartKwh, EndKwh, OnceKwh;
	
	if(g_Para.basic.BAT_AH == 280)
	{
		StartKwh = g_Para.basic.BAT_KWH;
		StartKwh = StartKwh * pow(0.7, (g_Data.Sys.ChgCntTotal/10000));
	    EndKwh = g_Para.basic.BAT_KWH;
		EndKwh = EndKwh * pow(0.7, (g_Data.Sys.ChgCntTotal/10000+1));
		OnceKwh = StartKwh - (StartKwh - EndKwh)*g_Data.Sys.ChgCntTotal/10000;
	}else if(g_Para.basic.BAT_AH == 314){
		StartKwh = g_Para.basic.BAT_KWH;
		StartKwh = StartKwh * pow(0.7, (g_Data.Sys.ChgCntTotal/11000));
	    EndKwh = g_Para.basic.BAT_KWH;
		EndKwh = EndKwh * pow(0.7, (g_Data.Sys.ChgCntTotal/11000+1));
		OnceKwh = StartKwh - (StartKwh - EndKwh)*g_Data.Sys.ChgCntTotal/11000;
	}else{
		StartKwh = g_Para.basic.BAT_KWH;
		StartKwh = StartKwh * pow(0.8, (g_Data.Sys.ChgCntTotal/4000));
	    EndKwh = g_Para.basic.BAT_KWH;		
		EndKwh = EndKwh * pow(0.8, (g_Data.Sys.ChgCntTotal/4000+1));
		OnceKwh = StartKwh - (StartKwh - EndKwh)*g_Data.Sys.ChgCntTotal/4000;
	}
	
	if(Timer_GetMsDif(CalcPowerTim, Timer_GetMs()) >= 1000)	  //1s
	{
		CalcPowerTim = Timer_GetMs();

		tim = Time_GetCalendarTime();
		//每天结束时,将当日电量清零
		if((tim.tm_hour == 23) 
		&& (tim.tm_min == 59)
		&& (tim.tm_sec > 50))
		{
			
			g_Data.Sys.ChgPowerToday = 0;//当日充电电量清零
			
			g_Data.Sys.DisPowerToday = 0;//当日放电电量清零
			
			g_Data.Sys.ChgCntToday = 0;//充放电次数清零
			g_Data.Sys.DisCntToday = 0;
		}
		
		if(g_Data.Sys.gbBattSta == CHARGE_MODE)//充电模式
		{
			//计算当前功率(0.1V * 0.1A = 0.01W)
			//双边
			if(g_Para.basic.CenterLine)
			{
  			BattPowerOnce = g_Data.Sys.CoreVoltPos * g_Data.Sys.ChgCurrPos + g_Data.Sys.CoreVoltNeg * g_Data.Sys.ChgCurrNeg;
			}else{//单边
				BattPowerOnce = g_Data.Sys.CoreVoltPos * g_Data.Sys.ChgCurrPos;
			}
			
			//剩余电量(除3600的余数+当前秒功率)
			BattChgPowerSum += BattPowerOnce;
			
			//功率积分/s
			//单次充电电量(W)
			m_ChargeCapacity += BattChgPowerSum / 3600;	//3600(s) * 100(0.1V*0.1A) = 360000
			//将除3600余数计入下一次功率计算
			BattChgPowerSum %= 3600;
			
			//换算为0.1KW单位
			ChargeCapacityKw = m_ChargeCapacity / 10000;	//0.01W换算为0.1KWH
			m_ChargeCapacity = m_ChargeCapacity % 10000;	//将除10000余数计入下一次功率计算
			
//			if(Chg100Cnt >= 1000){
//				Chg100Cnt = 0;
//        Chg100Flag = 1;				
//			}
//			Chg100Cnt += ChargeCapacityKw;
			g_Data.Sys.ChgPowerToday += ChargeCapacityKw;//日充电电量(0.1KWH)
			g_Data.Sys.ChgPowerTotal += ChargeCapacityKw;//总充电电量
			m_Chg100Cnt += ChargeCapacityKw; 
			if(m_Chg100Cnt >= OnceKwh)
			{
				m_Chg100Cnt = 0;
				g_Data.Sys.ChgCntToday ++;
				g_Data.Sys.ChgCntTotal ++;	
			}
			return;
		}	
		
		if(g_Data.Sys.gbBattSta == DISCHG_MODE)//放电模式
		{
			//计算当前功率
			//双边
			if(g_Para.basic.CenterLine)
			{
				BattPowerOnce = g_Data.Sys.CoreVoltPos * g_Data.Sys.DisChgCurrPos + g_Data.Sys.CoreVoltNeg * g_Data.Sys.DisChgCurrNeg;
			}else{//单边
				BattPowerOnce = g_Data.Sys.CoreVoltPos * g_Data.Sys.DisChgCurrPos;
			}
			
			//剩余电量(除3600的余数+当前秒功率)
			BattDisPowerSum += BattPowerOnce;
			
			//功率积分/s
			//单次放电电量
			m_DisChgeCapacity += BattDisPowerSum / 3600;
			//将除3600余数计入下一次功率计算
			BattDisPowerSum %= 3600;	
			
			DisChgeCapacityKw = m_DisChgeCapacity / 10000;	//0.01W换算为0.1KWH
			m_DisChgeCapacity %= 10000;
			
			g_Data.Sys.DisPowerToday += DisChgeCapacityKw;	//日放电电量(0.1KWH)
			g_Data.Sys.DisPowerTotal += DisChgeCapacityKw;	//总放电电量
	
			m_DisChg100Cnt += DisChgeCapacityKw; 
			if(m_DisChg100Cnt >= OnceKwh)
			{
				m_DisChg100Cnt = 0;
				g_Data.Sys.DisCntToday ++;
				g_Data.Sys.DisCntTotal ++;
				
				// 电池健康度计算
				/*
					陕煤电芯  50AH   4000次   80%  每200次 soh减一
					海晨电芯  280AH  10000次  70%  每333次 soh减一
					楚能电芯  314AH  11000次  70%  每367次 soh减一
				*/
				if(g_Para.basic.BAT_AH == 280)
				{
					g_Data.Sys.SohPos = 100 - (g_Data.Sys.DisCntTotal / 333);		
				}else if(g_Para.basic.BAT_AH == 314){
					g_Data.Sys.SohPos = 100 - (g_Data.Sys.DisCntTotal / 367);
				}else{
					g_Data.Sys.SohPos = 100 - (g_Data.Sys.DisCntTotal / 200);
				}			
				SET_LIMIT_TO(g_Data.Sys.SohPos, 100, 0);
				
			}
			return;
		}
	}
}


void fnBattCalcProc(void)
{
	fnSocCalc();
//	fnSohCalc();
	fnPowerCalc();
}

//find calibration temperature 's index
u16 fnFindTempIndex(void)
{
	u16 Index;
	
	if(g_Data.Sys.EnvTempAvg < -150) {
		Index = 0;
	} else if(g_Data.Sys.EnvTempAvg < -50) {
		Index = 1;
	} else if(g_Data.Sys.EnvTempAvg < 50) {
		Index = 2;
	} else if(g_Data.Sys.EnvTempAvg < 150) {
		Index = 3;
	} else if(g_Data.Sys.EnvTempAvg < 350) {
		Index = 4;
	} else if(g_Data.Sys.EnvTempAvg < 450) {
		Index = 5;
	} else {	//if(Sys.BatMaxTemp < ) {
		Index = 6;
	}
	
	return Index;
}

//获取电流级别
float fnGetCurrLevel(void)
{
	float  ret = 0;
	float CurrMax;
	
	if(g_Data.Sys.gbBattSta == CHARGE_MODE) {
		//双边
		if(g_Para.basic.CenterLine)
		{
			CurrMax = Max2(g_Data.Sys.ChgCurrPos, g_Data.Sys.ChgCurrNeg);	
		}else{//单边
			CurrMax = g_Data.Sys.ChgCurrPos;	
		}
	} else if(g_Data.Sys.gbBattSta == DISCHG_MODE) {
		//双边
		if(g_Para.basic.CenterLine)
		{
			CurrMax = Max2(g_Data.Sys.DisChgCurrPos, g_Data.Sys.DisChgCurrNeg);	
		}else{//单边
			CurrMax = g_Data.Sys.DisChgCurrPos;	
		}
	}else {
		CurrMax = 0;
	}
	
	ret = CurrMax/g_Para.basic.BAT_AH;
	return ret;
}

//上电估算SOC值。
//条件：上电后通讯正常
//按当前的SOC校正表值, 判断平均电压在那个范围(10%间隔)，然后估算soc值。
u8 PowerOnTableSOC(void)
{
	u16 i, j, k;
	u16 u16Tmp1, u16Tmp2;
	float fTmp;
	u8  u8Soc;

	i = 4;//温度
	j = 0;//0%
	k = 0;//
	//g_Data.Sys.CellAvgVolt
	
	if(g_Data.Sys.CellAvgVolt < PowerOnOCV[i][0][k])
	{
		u8Soc = 0;
	}else {
		for(j=1; j<12; j++)
		{
			if(g_Data.Sys.CellAvgVolt < PowerOnOCV[i][j][k])
			{
				u16Tmp1 = (PowerOnOCV[i][j][k] - PowerOnOCV[i][j-1][k]);
				u16Tmp2 = (g_Data.Sys.CellAvgVolt - PowerOnOCV[i][j-1][k]);//(j-1)*10 ---- j*10
				fTmp = (float)u16Tmp2/u16Tmp1;
				if(j<=2) {
					u16Tmp1 = fTmp * 5 + 0.5;
					u8Soc = (j-1)*5 + u16Tmp1;//1: 0-5%; 2:5-10%
				} else {
					u16Tmp1 = fTmp * 10 + 0.5;
					u8Soc = (j-2)*10 + u16Tmp1;
				}
				break;
			}
		}
		
		if((j > 11)||(u8Soc > 100))
		{
			u8Soc = 100;
		}
	}
	
	return u8Soc;
}

void fnPowerOnCalSOC(void)
{
	u16  SelfLossDays = 0;
	u32 TimeDif = 0;
	
	g_Data.Sys.PowerOnTime = (((uint32_t)RTC->CNTH << 16 ) | RTC->CNTL);
	if(g_Data.Sys.PowerOnTime > g_Data.Sys.ShutdownTime)
	{
		TimeDif = g_Data.Sys.PowerOnTime - g_Data.Sys.ShutdownTime;
	}else{
		TimeDif = 0;
	}
	
	SelfLossDays = TimeDif/86400;
	if(g_Data.Flags.SocValid)  //soc值为有效值时取上次保存值，并且考虑自损耗率。每个月3%。
	{
		g_Data.Sys.SocPos = g_Data.Sys.SocPos * pow(0.99, SelfLossDays/10);
		SET_LIMIT_TO(g_Data.Sys.SocPos, 100, 1);
	}else{
		g_Data.Sys.SocPos = PowerOnTableSOC();  //soc数据无效时根据静态表计算；
	}
	 
}




