#include "users.h"

uint32_t sys_tick = 0;

/********************************************************************************
* Function name	: get_systick
* Description	: 获取系统时间(1ms)
* Parameter		:
* return : 时间
********************************************************************************/
uint32_t get_systick(void)
{
	return sys_tick;
}

/********************************************************************************
* Function name	: get_difference_tick
* Description	: 计算上次到现在过了多久
* Parameter		:
* @last_tick : 上次系统时间
* return : 时间
********************************************************************************/
uint32_t get_past_tick(uint32_t last_tick)
{
	uint32_t now_tick = 0;
	
	now_tick = get_systick();
	if(now_tick >= last_tick)
	{
		return now_tick - last_tick;
	}
	else
	{
		return (UINT32_MAX - last_tick) + now_tick;
	}
}
