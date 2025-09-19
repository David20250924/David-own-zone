#ifndef __TASK_APP_H
#define __TASK_APP_H
#include "main.h"

#define KEY_SCAN_CYCLE 100	//扫描频率 100ms 10Hz
#define ARM_POWER_SCAN_CYCLE 100
#define BATTERY_SCAN_CYCLE 100
#define UART_COM_SCAN_CYCLE 100
#define LED_SCAN_CYCLE 100

#define BUTTON_SHILEDING_TIME (7*1000)

#define UART_CMD_HAED    0x55AA	//接收数据头
#define UART_CMD_LEN_POS 2		//命令长度所在字节
#define UART_CMD_POS     3		//命令所在字节
#define UART_DATA_POS    4		//数据所在字节
#define UART_PARAM_LEN   4		//去除数据命令的长度

#define SET_LIGHT_CMD 0x01
#define GET_BATSOC_CMD 0x02
#define SET_POWER_CMD 0x03

enum ARM_STA_e
{
	ARM_STA_OFF = 0,	//关机状态
	ARM_STA_ON  = 1,	//开机状态
};

enum ARM_POWER_ACT_e
{
	ARM_POWER_NONE = 0,
    ARM_POWER_ON = 1,	//开机动作
    ARM_POWER_OFF = 2,	//关机动作
};

enum CHARGE_STA_e
{
	NO_CHARGE  = 0,
	CHARGE_ON = 1,
};

enum CHARGE_OVER_e
{
	NOT_CHARGE_OVER  = 0,
	CHARGE_OVER = 1,
};

enum LED_STA_e
{
	LED_OFF = 0,
	LED_ON100_OFF400 = 1,
	LED_ON400_OFF100 = 2,
	LED_ON100_OFF100 = 3,
	LED_ON = 4,
};

typedef struct
{
	uint8_t arm_sta;	//上位机状态
	uint8_t arm_power_act;//需要执行的电源动作
	uint8_t charge_sta;	//0 未充电,1 正在充电
	uint8_t charge_over;//0 未充满,1 充满
	uint8_t led_sta;//0 关机(灭),1 关机下充电(亮100ms灭400ms),2 关机下充满(亮400ms灭100ms)
					//3 开机下充电(亮100ms灭100ms),4 开机没充电/开机充满(常亮)
	uint8_t led_step;
	uint32_t led_last_tick;
	uint16_t bat_soc;//电量百分比
    uint8_t button_shielding; // 1-不允许检测按钮 0-允许检测按钮 按键操作屏蔽：当关机完成后，等待设定时候之后才能再次检测按钮
} app_ctrl_param_t;
extern app_ctrl_param_t app_ctrl_param;

void task_app_init_function(void);
void task_app_system_control_function(void);
uint8_t rb_buf_find_cmd(uint8_t *msg, uint16_t size);
uint8_t make_cmd(uint8_t cmd, uint8_t *buf);

#endif
