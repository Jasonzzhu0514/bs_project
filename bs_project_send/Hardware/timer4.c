#include "timer4.h"

/***********************
函数名：
函数功能：定时器3初始化
形参：
返回值：
函数说明：
************************/
void tim4_init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4,ENABLE);//打开TIM时钟
	
	//配置TIM4时基单元
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct={0};
	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;//向上计数
	TIM_TimeBaseInitStruct.TIM_Period = 10000;//重装载值
	TIM_TimeBaseInitStruct.TIM_Prescaler = 7200 - 1;//预分频数
	TIM_TimeBaseInit(TIM4,&TIM_TimeBaseInitStruct);
 
	TIM_ITConfig(TIM4,TIM_IT_Update, ENABLE);//使能更新中断
	
	//TIM4中优先限配置
	NVIC_InitTypeDef NVIC_InitStruct;
	NVIC_InitStruct.NVIC_IRQChannel=TIM4_IRQn;//配置TIM4中断源
	NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;//中断使能
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=0;//抢断优先级
	NVIC_InitStruct.NVIC_IRQChannelSubPriority=2;	//子优先级
	NVIC_Init(&NVIC_InitStruct);//初始化配置NVIC（中断向量控制寄存器）
	
	TIM_Cmd(TIM4, ENABLE);//使能定时器
}
 
u16 time[5]={0};

void TIM4_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM4,TIM_IT_Update) != RESET)
	{
		TIM_ClearITPendingBit(TIM4,TIM_IT_Update);
		time[0]++;
		if(time[0] == 1){
			time[0] = 0;
			Delay_ms (1);//延时1ms
			Send_Byte( 0x01);
			Send_Byte( 0x03);
			Send_Byte( 0x00);
			Send_Byte( 0x00);
			Send_Byte( 0x00);
			Send_Byte( 0x04);
			Send_Byte( 0x44);
			Send_Byte( 0x09);
		}
 
	}
}
 


