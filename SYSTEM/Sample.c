#include <string.h>
#include "Sample.h"
#include "main.h"
#include "adc.h"
#include "DataSave.h"
#include "timer.h"
#include "Pack.h"

ADCSAMPLE_CTX	g_AdcSampleCtx;             	// ±í¼Æ²É¼¯ÉÏÏÂÎÄ 
u8 m_CurrHighTH = 20; 
u8 m_CurrLowTH = 15;

void SAMP_Init(void)
{	
	Adc_Init();
	memset(&g_AdcSampleCtx, 0, sizeof(g_AdcSampleCtx));
}

void SAMP_Process(void)
{		 	
	u32 tmp = 0;
	if(g_AdcSampleCtx.SampEndFlg)
	{
		g_AdcSampleCtx.SampEndFlg = 0;
		
		g_Data.Sys.VoltPos = (g_AdcSampleCtx.DcVPosSum * (1060 - g_Para.adj.VOLT_POS)) >> 14;
		g_Data.Sys.VoltNeg = (g_AdcSampleCtx.DcVNegSum * (1060 - g_Para.adj.VOLT_NEG)) >> 14;

		if(g_Para.basic.CanHallEn == 1)
		{
			if((CanHall.CommFlg == 1)&&(CanHall.DataValid == 1))
			{
				if(g_Data.Sys.gCurrentValueData >= 0)
				{
					g_Data.Sys.f_DisChgCurrPos = g_Data.Sys.gCurrentValueData;			
					g_Data.Sys.DisChgCurrPos = g_Data.Sys.f_DisChgCurrPos/10;
					g_Data.Sys.DisAndChgCurrPos = g_Data.Sys.DisChgCurrPos;				
					
					g_Data.Sys.ChgCurrPos = 0;
					m_CurrHighTH = 2; 
					m_CurrLowTH = 2;				
				}else{
					g_Data.Sys.f_ChgCurrPos = Abs(g_Data.Sys.gCurrentValueData);		
					g_Data.Sys.ChgCurrPos = g_Data.Sys.f_ChgCurrPos/10;			
					g_Data.Sys.DisAndChgCurrPos = -g_Data.Sys.ChgCurrPos;
					
					g_Data.Sys.DisChgCurrPos = 0;
					m_CurrHighTH = 2; 
					m_CurrLowTH = 2;				
				}
			}else{
				g_Data.Sys.f_DisChgCurrPos = 0;
				g_Data.Sys.f_ChgCurrPos = 0;
				g_Data.Sys.DisChgCurrPos = 0;
				g_Data.Sys.ChgCurrPos = 0;
				g_Data.Sys.DisAndChgCurrPos = 0;
			}
		}else{
			m_CurrHighTH = 20; 
			m_CurrLowTH = 15;				

			//Õý±ßµçÁ÷  25ms
			if(g_AdcSampleCtx.IPosSum > (g_Data.Sys.CurrZeroPos * SAMP_MAX_CNT))
			{
				tmp = g_AdcSampleCtx.IPosSum - (g_Data.Sys.CurrZeroPos * SAMP_MAX_CNT);
								
				if(g_Para.basic.Hall == 50)
				{
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (110 - g_Para.adj.DISCHGCURR_POS)) >> 13;
				}else if(g_Para.basic.Hall == 100){
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (170 - g_Para.adj.DISCHGCURR_POS)) >> 13;//100A»ô¶û
				}else if(g_Para.basic.Hall == 200){		
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (280 - g_Para.adj.DISCHGCURR_POS)) >> 13;//200A»ô¶û
				}else if(g_Para.basic.Hall == 300){				
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (400 - g_Para.adj.DISCHGCURR_POS)) >> 13;//300A»ô¶û				
				}else if(g_Para.basic.Hall == 400){				
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (520 - g_Para.adj.DISCHGCURR_POS)) >> 13;//400A»ô¶û
				}else if(g_Para.basic.Hall == 500){
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (640 - g_Para.adj.DISCHGCURR_POS)) >> 13;//500A????				
				}else if(g_Para.basic.Hall == 600){
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (755 - g_Para.adj.DISCHGCURR_POS)) >> 13;	//600A»ô¶û				
				}else{
					g_Data.Sys.f_DisChgCurrPos = (tmp * 10 * (280 - g_Para.adj.DISCHGCURR_POS)) >> 13;//200A»ô¶û
				}
				
				g_Data.Sys.DisChgCurrPos = g_Data.Sys.f_DisChgCurrPos/10;
				g_Data.Sys.DisAndChgCurrPos = g_Data.Sys.DisChgCurrPos;
				
				g_Data.Sys.ChgCurrPos = 0;			
			}else
			{
				tmp = (g_Data.Sys.CurrZeroPos * SAMP_MAX_CNT) - g_AdcSampleCtx.IPosSum;
				
				if(g_Para.basic.Hall == 50)
				{
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (110 - g_Para.adj.CHGCURR_POS)) >> 13;
				}else if(g_Para.basic.Hall == 100){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (170 - g_Para.adj.CHGCURR_POS)) >> 13;//100A»ô¶û
				}else if(g_Para.basic.Hall == 200){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (280 - g_Para.adj.CHGCURR_POS)) >> 13;
				}else if(g_Para.basic.Hall == 300){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (400 - g_Para.adj.CHGCURR_POS)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 400){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (520 - g_Para.adj.CHGCURR_POS)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 500){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (640 - g_Para.adj.CHGCURR_POS)) >> 13;  //
				}else if(g_Para.basic.Hall == 600){
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (755 - g_Para.adj.CHGCURR_POS)) >> 13;  // 1528
				}else{
					g_Data.Sys.f_ChgCurrPos = (tmp * 10 * (280 - g_Para.adj.CHGCURR_POS)) >> 13; //200A»ô¶û
				}				
				g_Data.Sys.ChgCurrPos = g_Data.Sys.f_ChgCurrPos/10;			
				g_Data.Sys.DisAndChgCurrPos = -g_Data.Sys.ChgCurrPos;
				
				g_Data.Sys.DisChgCurrPos = 0;
			}
					
		}
		
		//¸º±ßµçÁ÷		
		if(g_Para.basic.CenterLine)
		{
			if(g_AdcSampleCtx.INegSum > (g_Data.Sys.CurrZeroNeg * SAMP_MAX_CNT))
			{
				tmp = g_AdcSampleCtx.INegSum - (g_Data.Sys.CurrZeroNeg * SAMP_MAX_CNT);
				
				if(g_Para.basic.Hall == 50)
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (110 - g_Para.adj.DISCHGCURR_NEG)) >> 13;
				}else if(g_Para.basic.Hall == 100)//100A»ô¶û
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (170 - g_Para.adj.DISCHGCURR_NEG)) >> 13;
				}else if(g_Para.basic.Hall == 200)
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (280 - g_Para.adj.DISCHGCURR_NEG)) >> 13;
				}else if(g_Para.basic.Hall == 300)
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (400 - g_Para.adj.DISCHGCURR_NEG)) >> 13;
				}else if(g_Para.basic.Hall == 400)
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (520 - g_Para.adj.DISCHGCURR_NEG)) >> 13;  // 1630
				}else if(g_Para.basic.Hall == 500){
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (640 - g_Para.adj.DISCHGCURR_NEG)) >> 13;  // 1630
				}else if(g_Para.basic.Hall == 600)
				{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (755 - g_Para.adj.DISCHGCURR_NEG)) >> 13;  // 1630
				}else{
					g_Data.Sys.f_DisChgCurrNeg = (tmp * 10 * (280 - g_Para.adj.DISCHGCURR_NEG)) >> 13;
				}
				
				g_Data.Sys.DisChgCurrNeg = g_Data.Sys.f_DisChgCurrNeg/10;
				g_Data.Sys.ChgCurrNeg = 0;

				g_Data.Sys.DisAndChgCurrNeg = g_Data.Sys.DisChgCurrNeg;
			}else
			{
				tmp = (g_Data.Sys.CurrZeroNeg * SAMP_MAX_CNT) - g_AdcSampleCtx.INegSum;

				if(g_Para.basic.Hall == 50)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (110 - g_Para.adj.CHGCURR_NEG)) >> 13;
				}else if(g_Para.basic.Hall == 100)//100A»ô¶û
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (170 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 200)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (280 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 300)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (400 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 400)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (520 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 500)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (640 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else if(g_Para.basic.Hall == 600)
				{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (755 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}else{
					g_Data.Sys.f_ChgCurrNeg = (tmp * 10 * (280 - g_Para.adj.CHGCURR_NEG)) >> 13;  // 1528
				}
				
				g_Data.Sys.ChgCurrNeg = g_Data.Sys.f_ChgCurrNeg/10;
				g_Data.Sys.DisChgCurrNeg = 0;
				g_Data.Sys.DisAndChgCurrNeg = -g_Data.Sys.ChgCurrNeg;
			}
		}
		g_Data.Flags.SocCalcEn = 1;
	}
}




