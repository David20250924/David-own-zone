#ifndef __DRV_KEY_H
#define __DRV_KEY_H
#include "main.h"
#include "task_app.h"

/* 电源按键 100ms运行频率 */
/* 功能描述:
 *  1.长按(2)s开机
 *  2.长按(6)s强制关机
 */
#define KEY_LONG_START_TIME  (2 * 1000) / KEY_SCAN_CYCLE// 开机长按
#define KEY_LONG_FORCE_CLOSE (6 * 1000) / KEY_SCAN_CYCLE// 强制关机

#define KEY_PRESS_LEVEL 0// 按下电平
#define KEY_POWER_IN LL_GPIO_IsInputPinSet(POWER_IN_GPIO_Port, POWER_IN_Pin)

enum power_button_e {
	POWER_ON  = 1, // 开机
	POWER_OFF = 2, // 关机
};

struct drv_key_t {
    uint16_t key_count;		// 按键时间 - 按下寄时
    uint16_t key_last_count;// 按键时间-距离上次按下
    uint8_t  key_state;		// 按键状态
};

enum drv_key_num_e {
    DRVKEY_POWER_BUTTON,	// 电源按键
    DRVKEY_NUM_MAX,			// 按键总数
};

int8_t drv_key_get_pinstatus_function(uint8_t key);
void drv_key_timer_function(void);
int8_t drv_key_get_event_function(uint8_t key);// 按键状态获取

#endif
