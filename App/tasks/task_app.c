#include "task_app.h"
#include "conf.h"
#include "iocontrol.h"
#include "drv_iic.h"
#include "fusb302.h"
#include "bq25703.h"
#include "max17049.h"
#include "drv_key.h"
#include "usart.h"
#include "delay.h"
#include "users.h"
#include "string.h"
#include "stdio.h"
#include "stdlib.h"
#include "ch224.h"
#include "drv_adc.h"

#ifdef FUSB302_CCHANDSHAKE_ENABLE
#include "fusb302_cchandshake.h"
#endif
#ifdef FUSB302_CORE_ENABLE
#include "fusb302_core.h"
#endif
#ifdef FUSB302_TEST_ENABLE
#include "fusb302_test.h"
#endif

app_ctrl_param_t app_ctrl_param = {0};//控制参数
uint16_t led_time_table[LED_ON100_OFF100][2] = {{100,400},{400,100},{100,100}};//闪烁频率表

uint8_t main_run_flag = 0;
extern uint32_t main_run_tick;

/************************************************************
* Function name	: task_app_init_function
* Description	: 所有初始化
* Parameter		:
* Return		:
************************************************************/
void task_app_init_function(void)
{
	delay_init(32000000);
    #if (HANDWARE_CH224 == 1)
    ch224_init_func();
    drv_adc_init_func();
    #endif
	IIC_Bus_Init();        // iic初始化
	BQ25703_Init();        // 充电管理
    #if (HANDWARE_CH224 == 0)
	Fusb302_Init();        // PD
    #endif
	Voltameter_Port_Init();// 电能计
}

/************************************************************
* Function name	: task_app_watchdog
* Description	: 喂狗
* Parameter		:
* Return		:
************************************************************/
void task_app_watchdog(void)
{
    #if (WATCH_EANBLE == 1)
	LL_IWDG_ReloadCounter(IWDG);
    #endif
}

/************************************************************
* Function name	: typec_core_function
* Description	: PD控制
* Parameter		:
* Return		:
************************************************************/
static void typec_core_function(void)
{
    /* PD */
    #ifdef FUSB302_CORE_ENABLE
    usb302_control_core_function();
    #endif
    #ifdef FUSB302_CCHANDSHAKE_ENABLE
    #if (HANDWARE_CH224 == 0)
    CCHandshake_core();//PD
    #endif
    #endif
    #ifdef FUSB302_TEST_ENABLE
    fusb302_core_function();
    #endif
}

/************************************************************
* Function name	: arm_power_scan
* Description	: ARM开关机控制
* Parameter		:
* Return		:
************************************************************/
static void arm_power_scan(void)
{
	static uint32_t last_scan_tick = 0;
	static uint8_t step = 0;
	static uint32_t last_time_tick = 0;
    static uint32_t last_button_shielding_time = 0;
	uint8_t send_buff[16] = {0};
	uint8_t size = 0;
	
    /* 屏蔽按钮检测功能,等待BUTTON_SHILEDING_TIME时间后关闭该功能 */
    if(app_ctrl_param.button_shielding) {
        if(get_past_tick(last_button_shielding_time) > BUTTON_SHILEDING_TIME) {
            arm_off(); 
            app_ctrl_param.button_shielding = 0;
        }
    }
    
    
	if(get_past_tick(last_scan_tick) > ARM_POWER_SCAN_CYCLE)//周期读取
	{
		last_scan_tick = get_systick();//更新时间
		
		//开机
//		if(app_ctrl_param.arm_sta != ARM_STA_ON)
		if(app_ctrl_param.arm_power_act == ARM_POWER_ON)
		{
			switch(step)
			{
				case 0:
					mcu_on();//开机
					last_time_tick = get_systick();
					step = 1;
				break;
				case 1:
					if(get_past_tick(last_time_tick) > 1000)
					{
						arm_on();
						last_time_tick = get_systick();
						step = 2;
					}
				break;
				case 2:
					if(get_past_tick(last_time_tick) > 1000)
					{
						app_ctrl_param.arm_sta = ARM_STA_ON;
						app_ctrl_param.arm_power_act = ARM_POWER_NONE;
						arm_off();
						step = 0;
					}
				break;
				default:
				break;
			}
		}
		else if(app_ctrl_param.arm_power_act == ARM_POWER_OFF)
		{
			switch(step)
			{
				case 0:
					//发送关机指令
					size = make_cmd(SET_POWER_CMD, send_buff);
					uart2_send_str(send_buff, size);
					last_time_tick = get_systick();
					step = 1;
				break;
				case 1:
					if(get_past_tick(last_time_tick) > 1000)
					{
						#if (LED_5V == 0)//使用外部5v的灯 防止关机充电复位
						if(app_ctrl_param.charge_sta == NO_CHARGE)
						{
							mcu_off();//关机
						}
						#else	//不使用外部5v的灯
						mcu_off();//关机
                        /* 关机：开启屏蔽按钮检测功能一定时间 */
                        app_ctrl_param.button_shielding = 1;
                        if(app_ctrl_param.button_shielding) {
                            arm_on(); 
                            last_button_shielding_time = get_systick();
                        }
						#endif
						app_ctrl_param.arm_sta = ARM_STA_OFF;
						app_ctrl_param.arm_power_act = ARM_POWER_NONE;
						step = 0;
					}
				break;
				default:
				break;
			}
		}
		
		#if (LED_5V == 0)//如果使用外部5v的灯 防止关机充电复位
		//关机下充电要打开led电源
		if(app_ctrl_param.led_sta == LED_ON400_OFF100 || app_ctrl_param.led_sta == LED_ON100_OFF400)
		{
			mcu_on();//开机
		}
		else if(app_ctrl_param.led_sta == LED_OFF && app_ctrl_param.arm_power_act == ARM_POWER_NONE && app_ctrl_param.arm_sta == ARM_STA_OFF)
		{
			if(main_run_flag == 1)
			{
				mcu_off();//关机
				LL_GPIO_SetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//放电,防止倒灌
				delay_ms(100);
				LL_GPIO_ResetOutputPin(VCONN_GPIO_Port, VCONN_Pin);
			}
		}
		if(main_run_flag == 0)//开机延时2s
		{
			if(get_past_tick(main_run_tick) > 2000)
			{
				main_run_flag = 1;
			}
		}
		#else //不使用外部5v的灯
		if(app_ctrl_param.led_sta == LED_OFF && app_ctrl_param.arm_power_act == ARM_POWER_NONE && app_ctrl_param.arm_sta == ARM_STA_OFF)
		{
//			mcu_off();//关机 可能导致开不了机
			LL_GPIO_SetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//放电,防止倒灌
		}
		else
		{
			LL_GPIO_ResetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//正常情况下不放电
		}
		#endif
	}
}

/************************************************************
* Function name	: key_scan
* Description	: 按键检测
* Parameter		:
* Return		:
************************************************************/
static void key_scan(void)
{
	static uint32_t last_scan_tick = 0;
	static uint8_t power_key_press_flag = 0;//等待松开标志
    
    /* 监测当前是否屏蔽按钮功能，如果是则直接退出 */
    if(app_ctrl_param.button_shielding) {
        return;
    }
	
	if(get_past_tick(last_scan_tick) > KEY_SCAN_CYCLE)//周期读取
	{
		last_scan_tick = get_systick();//更新时间
		
		drv_key_timer_function();//循环更新按键状态
		if(power_key_press_flag)//等待按键松开
		{
			if(drv_key_get_pinstatus_function(DRVKEY_POWER_BUTTON) != KEY_PRESS_LEVEL)
				power_key_press_flag = 0;
		}
		else
		{
			if(app_ctrl_param.arm_sta == ARM_STA_OFF)
			{
				if(drv_key_get_event_function(DRVKEY_POWER_BUTTON) == POWER_ON)
				{
					if(app_ctrl_param.arm_power_act == ARM_POWER_NONE)
					{
						app_ctrl_param.arm_power_act = ARM_POWER_ON;
					}
					power_key_press_flag = 1;
				}
			}
			else
			{
				if(drv_key_get_event_function(DRVKEY_POWER_BUTTON) == POWER_OFF)
				{
					if(app_ctrl_param.arm_power_act == ARM_POWER_NONE)
					{
						app_ctrl_param.arm_power_act = ARM_POWER_OFF;
					}
					power_key_press_flag = 1;
				}
			}
		}
	}
}

/************************************************************
* Function name	: battery_scan
* Description	: 电池检测
* Parameter		:
* Return		:
************************************************************/
static void battery_scan(void)
{
	static uint32_t last_scan_tick = 0;
	static uint8_t last_charge_sta = NO_CHARGE;
	
	if(get_past_tick(last_scan_tick) > BATTERY_SCAN_CYCLE)//周期读取
	{
		last_scan_tick = get_systick();//更新时间
		
		app_ctrl_param.bat_soc = Voltameter_Port_Get_Battery_Electric_Quantity();//电池电量
		//检测充电状态
        #if (HANDWARE_CH224 == 0)
		if(ConnectedCC == CCHandshake_CC_None)
        #else
        if(get_adc_data() < 0.6)
        #endif
		{
			app_ctrl_param.charge_sta = NO_CHARGE;//未充电
			app_ctrl_param.charge_over = NOT_CHARGE_OVER;
		}
		else
		{
            //需要定时写入,不然无法充电*****************************
            if(get_adc_data() > 1.5) {
                charger_set_current(CURRENT_MAX);
                //charger_set_input_current(CURRENT_MAX);
            } else {
                charger_set_current(200);
                //charger_set_input_current(500);//需要定时写入,不然无法充电*****************************
            }
                                             
			app_ctrl_param.charge_sta = CHARGE_ON;//正在充电
			//充满判断
			if(app_ctrl_param.bat_soc >= 95)
				app_ctrl_param.charge_over = CHARGE_OVER;
			else
				app_ctrl_param.charge_over = NOT_CHARGE_OVER;
		}
		//结束充电需要放电
		if(last_charge_sta != app_ctrl_param.charge_sta)
		{
			if(last_charge_sta == CHARGE_ON)//从充电到不充电需要泄放一次
			{
				LL_GPIO_SetOutputPin(VCONN_GPIO_Port, VCONN_Pin);//放电,防止倒灌
				delay_ms(100);
				LL_GPIO_ResetOutputPin(VCONN_GPIO_Port, VCONN_Pin);
			}
			last_charge_sta = app_ctrl_param.charge_sta;
		}
	}
}

/************************************************************
* Function name	: uart_com
* Description	: 串口通信
* Parameter		:
* Return		:
************************************************************/
static void uart_com(void)
{
	static uint32_t last_scan_tick = 0;
	uint8_t rec_buff[16] = {0};
	uint8_t send_buff[16] = {0};
	uint8_t cmd = 0;
	uint8_t size = 0;
	
	if(get_past_tick(last_scan_tick) > UART_COM_SCAN_CYCLE)//周期读取
	{
		last_scan_tick = get_systick();//更新时间
		
		cmd = rb_buf_find_cmd(rec_buff, 15);
		if(cmd == 0)
		{
			return;
		}
		switch(cmd)
		{
			case GET_BATSOC_CMD:
				size = make_cmd(GET_BATSOC_CMD, send_buff);
				uart2_send_str(send_buff, size);
			break;
			case SET_POWER_CMD:
//				size = make_cmd(SET_POWER_CMD, send_buff);
//				uart2_send_str(send_buff, size);
				app_ctrl_param.arm_power_act = ARM_POWER_OFF;
			break;
			default:
			break;
		}
	}
}

/************************************************************
* Function name	: led_scan
* Description	: led
* Parameter		:
* Return		:
************************************************************/
static void led_scan(void)
{
	static uint32_t last_scan_tick = 0;
	
	if(get_past_tick(last_scan_tick) > LED_SCAN_CYCLE)//周期读取
	{
		last_scan_tick = get_systick();//更新时间
		
		if(app_ctrl_param.arm_sta == ARM_STA_ON && (app_ctrl_param.charge_sta == NO_CHARGE || app_ctrl_param.charge_over == CHARGE_OVER))
		{//开机没充电/开机充满
			app_ctrl_param.led_sta = LED_ON;
		}
		else if(app_ctrl_param.arm_sta == ARM_STA_ON && app_ctrl_param.charge_sta == CHARGE_ON)
		{//开机下充电
			app_ctrl_param.led_sta = LED_ON100_OFF100;
		}
		else if(app_ctrl_param.arm_sta == ARM_STA_OFF && app_ctrl_param.charge_over == CHARGE_OVER)
		{//关机下充满
			app_ctrl_param.led_sta = LED_ON400_OFF100;
		}
		else if(app_ctrl_param.arm_sta == ARM_STA_OFF && app_ctrl_param.charge_sta == CHARGE_ON)
		{//关机下充电
			app_ctrl_param.led_sta = LED_ON100_OFF400;
		}
		else
		{//关机
			app_ctrl_param.led_sta = LED_OFF;
		}
		
		if(app_ctrl_param.led_sta == LED_ON)
		{
			led_on();
		}
		else if(app_ctrl_param.led_sta == LED_OFF)
		{
			led_off();
		}
		else
		{
			if(app_ctrl_param.led_sta > LED_ON100_OFF100)
			{
				led_off();
				return;
			}
			switch(app_ctrl_param.led_step)
			{
				case 0:
					led_on();
					app_ctrl_param.led_last_tick = get_systick();
					app_ctrl_param.led_step = 1;
				break;
				case 1:
					if(get_past_tick(app_ctrl_param.led_last_tick) >= led_time_table[app_ctrl_param.led_sta - 1][0])
					{
						led_off();
						app_ctrl_param.led_last_tick = get_systick();
						app_ctrl_param.led_step = 2;
					}
				break;
				case 2:
					if(get_past_tick(app_ctrl_param.led_last_tick) >= led_time_table[app_ctrl_param.led_sta - 1][1])
					{
						app_ctrl_param.led_step = 0;
					}
				break;
				default:
				break;
			}
		}
	}
}

/************************************************************
* Function name	: task_app_system_control_function
* Description	: 系统控制函数
* Parameter		: 
* Return		: 
************************************************************/
void task_app_system_control_function(void)
{
	task_app_watchdog();//喂狗
	#if (DEV_MOD == 0)	//台式屏蔽充电
	typec_core_function();//充电接口任务
	#endif
	arm_power_scan();//ARM开关机控制
	key_scan();//按键扫描
	#if (DEV_MOD == 0)	//台式屏蔽充电
	battery_scan();//电量检测
	#endif
	uart_com();//串口通信
	led_scan();//led显示
}

/********************************************************************************
* Function name	: rb_buf_find_cmd
* Description	: 查找命令
* Parameter		:
* return : 命令
********************************************************************************/
uint8_t rb_buf_find_cmd(uint8_t *msg, uint16_t size)
{
	static uint16_t msg_pos = 0;
	static uint16_t msg_head = 0;
	uint8_t sum = 0;
	uint8_t msg_data = 0;
	
	while(rt_ringbuffer_data_len(&uart2_rxcb) > 0)
	{
		rt_ringbuffer_getchar(&uart2_rxcb, &msg_data);//获取一个字节
		if(msg_pos == 0)
		{
			msg_head = (msg_head<<8) | msg_data;
			if(msg_head != UART_CMD_HAED)
			{
				continue;
			}
			else
			{
				msg[msg_pos++] = (UART_CMD_HAED>>8) & 0xFF;
				msg[msg_pos++] = UART_CMD_HAED & 0xFF;
			}
		}
		else
		{
			msg[msg_pos++] = msg_data;
			if(msg_pos >= size)
			{
				msg_pos = 0;
				msg_head = 0;
				return 0;
			}
			if(msg_pos >= msg[UART_CMD_LEN_POS] + UART_PARAM_LEN)
			{
				//和校验
				for(uint16_t i = UART_CMD_LEN_POS; i < msg[UART_CMD_LEN_POS] + UART_PARAM_LEN - 1; i++)
				{
					sum += msg[i];
				}
				if(sum == msg[msg[UART_CMD_LEN_POS] + UART_PARAM_LEN - 1])
				{
					msg_pos = 0;
					msg_head = 0;
					return msg[UART_CMD_POS];//返回命令
				}
				else
				{
					msg_pos = 0;
					msg_head = 0;
					return 0;
				}
			}
		}
	}
	
	return 0;
}

/********************************************************************************
* Function name	: make_cmd
* Description	: 生成命令
* Parameter		:
* return : 生成命令长度
********************************************************************************/
uint8_t make_cmd(uint8_t cmd, uint8_t *buf)
{
	uint8_t size = 0;
	
	switch(cmd)
	{
		case GET_BATSOC_CMD:
			buf[0] = (UART_CMD_HAED>>8) & 0xFF;
			buf[1] = UART_CMD_HAED & 0xFF;
			buf[2] = 0x03;
			buf[3] = GET_BATSOC_CMD;
			buf[4] = app_ctrl_param.bat_soc & 0xFF;
			buf[5] = app_ctrl_param.charge_sta;
			buf[6] = buf[2] + buf[3] + buf[4] + buf[5];
			size = 7;
		break;
		case SET_POWER_CMD:
			buf[0] = (UART_CMD_HAED>>8) & 0xFF;
			buf[1] = UART_CMD_HAED & 0xFF;
			buf[2] = 0x01;
			buf[3] = SET_POWER_CMD;
			buf[4] = buf[2] + buf[3];
			size = 5;
		break;
		default:
		break;
	}
	
	return size;
}
