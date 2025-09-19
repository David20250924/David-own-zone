#include "drv_key.h"

/* 参数 */
static struct drv_key_t sg_drvkey_t[DRVKEY_NUM_MAX] = {0};

/************************************************************
* Function name	: drv_key_get_pinstatus_function
* Description	: 获取按键状态
* Parameter		: 
*   @key        : 按键值
* Return		: 
************************************************************/
int8_t drv_key_get_pinstatus_function(uint8_t key)
{
	int8_t ret = 0;
	
	switch(key)
	{
		case DRVKEY_POWER_BUTTON:
			ret = KEY_POWER_IN;
		break;
		default:
		break;
	}
	return ret;
}

/************************************************************
* Function name	: drv_key_update_status_function
* Description	: 更新按键状态
* Parameter		: 
*   @index      :
* Return		: 
************************************************************/
static void drv_key_update_status_function(uint8_t index)
{
	struct drv_key_t *key_t = &sg_drvkey_t[index];
	uint8_t key = 0;
	
	key = drv_key_get_pinstatus_function(index);
	key_t->key_state = (key == KEY_PRESS_LEVEL) ? 1 : 0;
	if(key_t->key_state == 1)
	{
		/* 按键按下 */
		key_t->key_count++;
	}
	else
	{
		key_t->key_count = 0;
	}
}

/************************************************************
* Function name	: drv_key_timer_function
* Description	: 10Hz
* Parameter		: 
* Return		: 
************************************************************/
void drv_key_timer_function(void)
{
	uint8_t index = 0;

	for(index = 0; index < DRVKEY_NUM_MAX; index++)
	{
		drv_key_update_status_function(index);
	}
}

/************************************************************
* Function name	: drv_key_get_event_function
* Description	: 获取按键状态
* Parameter		: 
* Return		: 
************************************************************/
int8_t drv_key_get_event_function(uint8_t key)
{
	struct drv_key_t *key_t = &sg_drvkey_t[key];

	switch(key)
	{
		case DRVKEY_POWER_BUTTON:
			/* 检测是否按下了强制关机按键 */
			if(key_t->key_state == 1 && key_t->key_count >= KEY_LONG_FORCE_CLOSE)
				return POWER_OFF;
			/* 检测是否按下了开机按键 */
			if(key_t->key_state == 1 && key_t->key_count >= KEY_LONG_START_TIME)
				return POWER_ON;
			return 0;
		default:
			return 0;
	}
}
