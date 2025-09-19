#include "delay.h"

uint32_t fac_us = 0;//us延时倍乘数

//SYSTICK_CLK_FRE:滴答时钟频率Hz
void delay_init(uint32_t SYSTICK_CLK_FRE)
{
	fac_us = SYSTICK_CLK_FRE / 1000000;//1us需要的时钟数
}

void delay_ms(uint16_t nms)
{
	LL_mDelay(nms);
}

void delay_us(uint8_t nus)
{
	uint32_t ticks = 0;
	uint32_t told = 0;
	uint32_t tnow = 0;
	uint32_t tcnt = 0;
	uint32_t reload = SysTick->LOAD;//LOAD的值

	ticks = nus * fac_us;	//需要的节拍数
	told = SysTick->VAL;	//刚进入时的计数器值
	while(1)
	{
		tnow = SysTick->VAL;
		if(tnow != told)
		{
			if(tnow < told)
				tcnt += (told - tnow);	//这里注意一下SYSTICK是一个递减的计数器就可以了
			else
				tcnt += (reload - tnow + told);
			told = tnow;
			if(tcnt >= ticks)
				break;	//时间超过/等于要延迟的时间,则退出
		}
	}
}
