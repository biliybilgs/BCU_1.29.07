#include "timer.h"
#include "gpio.h"
#include "Pack.h"
#include "Sample.h"

u32 g_u32HalfMsCnt = 0;//0.5毫秒奇数器
extern uint16_t ADC_ConvertedValue[4];

void TIM2_Int_Init(u16 arr,u16 psc)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE); //时钟使能
	
	//定时器TIM3初始化
	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx的时间基数单位
 
	TIM_ITConfig(TIM2,TIM_IT_Update,ENABLE ); //使能指定的TIM3中断,允许更新中断

	//中断优先级NVIC设置
	NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;  //TIM3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  //先占优先级0级		越小优先级越高
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;  //从优先级1级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);  //初始化NVIC寄存器

	TIM_Cmd(TIM2, ENABLE);  //使能TIMx					 
}

s16 DMAStatus(void)
{
	u16 timeout = 0;
	while(DMA_GetFlagStatus(DMA1_FLAG_TC1) == RESET)
	{
		timeout++;
		if(timeout > 200)
		{
			return -1;
		}
	};
	DMA_ClearFlag(DMA1_FLAG_TC1);//清除标志位
	return timeout;
}

void TIM2_IRQHandler(void)   //TIM3中断
{
	static u16 s_FirstGetCurrZero = 1;
	
	if(TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)  //检查TIM3更新中断发生与否
	{
//		//使能DMA1的通道
//		DMA_Cmd(DMA1_Channel1, DISABLE);
//		//给传输计数器赋值
//		DMA_SetCurrDataCounter(DMA1_Channel1, 4);
//		DMA_Cmd(DMA1_Channel1, ENABLE);
		
		ADC_SoftwareStartConvCmd(ADC1, ENABLE);
		
		if(DMAStatus() >= 0)
		{		
			g_AdcSampleCtx.IPosAdcSum += ADC_ConvertedValue[0];
			g_AdcSampleCtx.INegAdcSum += ADC_ConvertedValue[1];
			g_AdcSampleCtx.DcVPosAdcSum += ADC_ConvertedValue[2];
			g_AdcSampleCtx.DcVNegAdcSum += ADC_ConvertedValue[3];
			g_AdcSampleCtx.SampCnt++;
			if(g_AdcSampleCtx.SampCnt >= SAMP_MAX_CNT)
			{		
				g_AdcSampleCtx.IPosSum = g_AdcSampleCtx.IPosAdcSum;
				g_AdcSampleCtx.INegSum = g_AdcSampleCtx.INegAdcSum;
				g_AdcSampleCtx.DcVPosSum = g_AdcSampleCtx.DcVPosAdcSum;
				g_AdcSampleCtx.DcVNegSum = g_AdcSampleCtx.DcVNegAdcSum;				
				g_AdcSampleCtx.IPosAdcSum = 0;
				g_AdcSampleCtx.INegAdcSum = 0;
				g_AdcSampleCtx.DcVPosAdcSum = 0;
				g_AdcSampleCtx.DcVNegAdcSum = 0;
				g_AdcSampleCtx.SampCnt = 0;
				g_AdcSampleCtx.SampEndFlg = 1;
				if(s_FirstGetCurrZero == 1)
				{
					s_FirstGetCurrZero = 0;
					g_Data.Sys.CurrZeroPos = ADC_ConvertedValue[0];
					g_Data.Sys.CurrZeroNeg = ADC_ConvertedValue[1];
				}
			}		
		}
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update);  //清除TIMx更新中断标志 
	}
}

//通用定时器3中断初始化
//这里时钟选择为APB1的2倍，而APB1为36M
//arr：自动重装值。
//psc：时钟预分频数
//这里使用的是定时器3!
void TIM3_Int_Init(u16 arr,u16 psc)
{
    TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE); //时钟使能
	
	//定时器TIM3初始化
	TIM_TimeBaseStructure.TIM_Period = arr; //设置在下一个更新事件装入活动的自动重装载寄存器周期的值	
	TIM_TimeBaseStructure.TIM_Prescaler =psc; //设置用来作为TIMx时钟频率除数的预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx的时间基数单位
 
	TIM_ITConfig(TIM3,TIM_IT_Update,ENABLE ); //使能指定的TIM3中断,允许更新中断

	//中断优先级NVIC设置
	NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;  //TIM3中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;  //先占优先级0级		越小优先级越高
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;  //从优先级1级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);  //初始化NVIC寄存器


	TIM_Cmd(TIM3, ENABLE);  //使能TIMx					 
}

/*****************************************************************************
 * 函数名称: 	TIM3_IRQHandler
 *
 * 功能描述: 
 *
 * 调用条件限定:	None
 *						
 * 输入参数: 
 *
 * 返回结果: None
 *
 * 附属影响: None
 * 
 * 其他: 		定时器3中断服务程序
 *					 
 *****************************************************************************/
void TIM3_IRQHandler(void)   //TIM3中断
{
	if(TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET)  //检查TIM3更新中断发生与否
	{
		g_u32HalfMsCnt++;//0.5毫秒奇数器
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除TIMx更新中断标志 
	}
}

/**
 * @brief  Get 0.5 Ms time.
 * @param  None
 * @retval current Ms time.
 */
uint32_t Timer_GetHalfMs(void)
{
	uint32_t tmpTime;

	// 获取当前毫秒计数
	tmpTime = g_u32HalfMsCnt;//g_TimerSec.ms;

#ifdef DEVICE_32BIT
#else
	// 这里是为了处理非32位处理器，在上一步赋值
	// 过程中被中断导致返回毫秒数错误的情况
	// 对32位CPU不需以下代码
	while ( tmpTime != g_u32HalfMsCnt)
	{
		tmpTime = g_u32HalfMsCnt;
	}
#endif

//	tmpTime = (tmpTime>>1);//因为是500usTimer中断，所以获取1ms,需要除2
	
	return tmpTime;
}

/**
 * @brief  Get 0.5 Ms interval, uint ms.
 * @param[in]   bTime:begin time
 * @param[in]   eTime:end time
 * @retval      Ms interval.
 */
uint32_t Timer_GetHalfMsDif(uint32_t bTime, uint32_t eTime)
{
	if ( eTime >= bTime )
		return (eTime - bTime);
	else
		return ((0xFFFFFFFF - bTime) + eTime);
}

/**
 * @brief  Get Ms time.
 * @param  None
 * @retval current Ms time.
 */
uint32_t Timer_GetMs(void)
{
	uint32_t tmpTime;

	// 获取当前毫秒计数
	tmpTime = g_u32HalfMsCnt;//g_TimerSec.ms;

#ifdef DEVICE_32BIT
#else
	// 这里是为了处理非32位处理器，在上一步赋值
	// 过程中被中断导致返回毫秒数错误的情况
	// 对32位CPU不需以下代码
	while ( tmpTime != g_u32HalfMsCnt)
	{
		tmpTime = g_u32HalfMsCnt;
	}
#endif

	tmpTime = (tmpTime>>1);//因为是500usTimer中断，所以获取1ms,需要除2
	
	return tmpTime;
}

/**
 * @brief  Get second time.
 * @param  None
 * @retval current second time.
 */
uint32_t Timer_GetSec(void)
{
	uint32_t tmpTime;

	tmpTime = Timer_GetMs();// 取得当前毫秒数

	return (tmpTime/1000);
}


/**
 * @brief  Get Ms interval, uint ms.
 * @param[in]   bTime:begin time
 * @param[in]   eTime:end time
 * @retval      Ms interval.
 */
uint32_t Timer_GetMsDif(uint32_t bTime, uint32_t eTime)
{
	if ( eTime >= bTime )
		return (eTime - bTime);
	else
		return ((0xFFFFFFFF - bTime) + eTime);
}

/**
 * @brief  Get second interval, uint s.
 * @param[in]   bTime:begin time
 * @param[in]   eTime:end time
 * @retval      second interval.
 */
uint32_t Timer_GetSecDif(uint32_t bTime, uint32_t eTime)
{
	if ( eTime >= bTime )
		return (eTime - bTime);
	else
		return ((0xFFFFFFFF - bTime) + eTime);
}


/**
 * @brief  delay function, uint ms.
 * @param[in]   ntime: delay time value
 * @retval  None
 */
void Timer_DelayMs(uint16_t ntime)
{
	uint32_t cur_time = 0;

	cur_time = Timer_GetMs();

	do {
	#ifdef WDT_EN
		WDT_Feed();
	#endif
	} while ( Timer_GetMsDif(cur_time, Timer_GetMs()) < ntime);
}










